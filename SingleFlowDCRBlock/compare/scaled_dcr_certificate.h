#pragma once
#include "scaled_dcr_model.h"
#include <numeric>
#include <queue>

namespace DCRScaled {
// Outward-rounded interval arithmetic: a numerical LP dual is only a choice
// of multipliers. Bound its stationarity residual over a finite box instead
// of trusting the optimizer's reported objective/bound.
struct Interval {
 long double lo=0,hi=0;
 Interval()=default;
 Interval(long double v):lo(v),hi(v){}
 static long double down(long double v){return std::nextafter(v,-INFINITY);}
 static long double up(long double v){return std::nextafter(v,INFINITY);}
 friend Interval operator+(Interval a,Interval b){Interval r;r.lo=down(a.lo+b.lo);r.hi=up(a.hi+b.hi);return r;}
 friend Interval operator-(Interval a,Interval b){Interval r;r.lo=down(a.lo-b.hi);r.hi=up(a.hi-b.lo);return r;}
 friend Interval operator*(Interval a,Interval b){
  long double v[]={a.lo*b.lo,a.lo*b.hi,a.hi*b.lo,a.hi*b.hi};Interval r;
  r.lo=down(*std::min_element(v,v+4));r.hi=up(*std::max_element(v,v+4));return r;
 }
};

class Certificate {
 public:
 ~Certificate(){clear();}
 void clear(){if(lp)GRBfreemodel(lp);lp=nullptr;}
 // The result bounds the continuous outer relaxation, hence also the MIP.
 // No Gurobi MIP bound is promoted into an independently checked bound.
 double bound(GRBmodel *native,const std::vector<SingleFlowDCRBlock *> &flows,
              const std::vector<int> &offsets,double divisor,double seconds_left,
              double incumbent,double accuracy,int max_nodes=128) {
  int n;grb(GRBgetintattr(native,"NumVars",&n));
  if(!lp)initialize(native,flows,offsets,n);
  std::vector<double> objective(n),lb(n),ub(n);
  grb(GRBgetdblattrarray(native,"Obj",0,n,objective.data()));
  grb(GRBgetdblattrarray(native,"LB",0,n,lb.data()));
  grb(GRBgetdblattrarray(native,"UB",0,n,ub.data()));
  // All auxiliary epigraphs have an implied finite upper bound from the
  // nonnegative delay row. Original model bounds are outward expanded.
  for(std::size_t k=0;k<flows.size();++k){auto b=flows[k];int m=b->get_NArcs(),o=offsets[k];
   double limit=b->get_FlowDeadline()/delay_scale;
   for(int a=0;a<m;++a)ub[o+2*m+a]=limit;
   ub[o+3*m+1]=limit;
  }
  for(int j=0;j<n;++j){
   if(!std::isfinite(lb[j])||!std::isfinite(ub[j])||std::abs(ub[j])>=GRB_INFINITY/2)throw std::runtime_error("certificate requires a finite variable box");
   double pad=256*std::numeric_limits<double>::epsilon()*std::max({1.,std::abs(lb[j]),std::abs(ub[j])});
   lb[j]=std::nextafter(lb[j]-pad,-INFINITY);ub[j]=std::nextafter(ub[j]+pad,INFINITY);
  }
  grb(GRBsetdblattrarray(lp,"Obj",0,n,objective.data()));
  grb(GRBsetdblattrarray(lp,"LB",0,n,lb.data()));grb(GRBsetdblattrarray(lp,"UB",0,n,ub.data()));
  std::vector<Interval> physical_objective(n);
  for(std::size_t k=0;k<flows.size();++k){auto b=flows[k];int o=offsets[k],m=b->get_NArcs();
   for(int a=0;a<m;++a)if(!b->is_deleted(a)){
    physical_objective[o+a]=Interval(b->get_x_obj_coeff(a));
    physical_objective[o+m+a]=Interval(b->get_C(a))*Interval(rate_scale);
   }
  }
  // Zero multipliers give a safe box bound even when the time budget expires.
  double best=box_bound(physical_objective,lb,ub,Interval(0));
  const auto start=Clock::now();auto env=GRBgetenv(lp);
  std::vector<double> point(n);
  int count=0;grb(GRBgetintattr(native,"SolCount",&count));
  if(count){grb(GRBgetdblattrarray(native,"X",0,n,point.data()));add_cuts(point,flows,offsets,lb,ub,true);}
  // Verify integrality too: an LP certificate alone can be much weaker than
  // the MIP optimum. Every verification leaf is bounded by an interval-
  // checked LP dual. A budget exit retains all unverified leaves explicitly.
  struct Node {double bound;std::vector<std::pair<int,int>> fixed;};
  struct Compare {bool operator()(const Node&a,const Node&b)const{return a.bound>b.bound;}};
  std::priority_queue<Node,std::vector<Node>,Compare> queue;queue.push({best,{}});
  double closed=INFINITY;
  for(int visited=0;(max_nodes==0 || visited<max_nodes) && !queue.empty() && seconds(start)<seconds_left;++visited){
   Node node=queue.top();queue.pop();auto nl=lb,nu=ub;
   for(auto [j,value]:node.fixed)nl[j]=nu[j]=value;
   grb(GRBsetdblattrarray(lp,"LB",0,n,nl.data()));grb(GRBsetdblattrarray(lp,"UB",0,n,nu.data()));
   bool done=false;
   for(int round=0;round<32 && seconds(start)<seconds_left;++round){
    grb(GRBsetdblparam(env,"TimeLimit",std::max(0.0,seconds_left-seconds(start))));
    grb(GRBoptimize(lp));int status;grb(GRBgetintattr(lp,"Status",&status));
    if(status==GRB_INFEASIBLE){
     std::vector<Interval> zero(n);
     if(dual_bound(zero,nl,nu,1,true)>0){done=true;break;}
    }
    if(status!=GRB_OPTIMAL)break;
    node.bound=std::max(node.bound,dual_bound(physical_objective,nl,nu,divisor));
    if(std::isfinite(incumbent) && incumbent-node.bound<=accuracy){closed=std::min(closed,node.bound);done=true;break;}
    grb(GRBgetdblattrarray(lp,"X",0,n,point.data()));
    int branch=-1;double fraction=0;
    for(std::size_t k=0;k<flows.size();++k)for(unsigned a=0;a<flows[k]->get_NArcs();++a){int j=offsets[k]+a;
     double f=std::min(point[j],1-point[j]);if(nl[j]<nu[j] && f>fraction){branch=j;fraction=f;}
    }
    const int cuts=add_cuts(point,flows,offsets,lb,ub);
    if(branch>=0 && fraction>1e-8 && (round>=3 || !cuts)){
     for(int value:{0,1}){Node child=node;child.fixed.push_back({branch,value});queue.push(std::move(child));}
     done=true;break;
    }
    if(cuts)continue;
    // An integral leaf may contain a better primal than the native MIP.
    // Its checked bound is still valid; preserve the gap instead of claiming
    // that the native incumbent must be optimal.
    closed=std::min(closed,node.bound);done=true;break;
   }
   if(!done){queue.push(std::move(node));break;}
  }
  return std::min(closed,queue.empty()?INFINITY:queue.top().bound);
 }
 private:
 GRBmodel *lp=nullptr;
 std::vector<double> roundoff_box;
 static double box_bound(const std::vector<Interval> &residual,const std::vector<double>&lb,
                         const std::vector<double>&ub,Interval total){
  for(std::size_t j=0;j<lb.size();++j){
   auto a=residual[j]*Interval(lb[j]),b=residual[j]*Interval(ub[j]);
   total=total+Interval(std::min(a.lo,b.lo));
  }
  return std::nextafter(static_cast<double>(total.lo),-INFINITY);
 }
 double dual_bound(std::vector<Interval> residual,const std::vector<double>&lb,
                   const std::vector<double>&ub,double divisor,bool farkas=false){
  int rows;grb(GRBgetintattr(lp,"NumConstrs",&rows));int nz=0;
  grb(GRBgetconstrs(lp,&nz,nullptr,nullptr,nullptr,0,rows));
  std::vector<int> begin(rows),indices(nz);std::vector<double> values(nz),pi(rows),rhs(rows);std::vector<char>sense(rows);
  grb(GRBgetconstrs(lp,&nz,begin.data(),indices.data(),values.data(),0,rows));
  grb(GRBgetdblattrarray(lp,farkas?"FarkasDual":"Pi",0,rows,pi.data()));grb(GRBgetdblattrarray(lp,"RHS",0,rows,rhs.data()));
  grb(GRBgetcharattrarray(lp,"Sense",0,rows,sense.data()));Interval total(0);
  for(int i=0;i<rows;++i){
   double multiplier=pi[i]*divisor*(farkas?-1:1);
   if(!std::isfinite(multiplier))return -INFINITY;
   if(sense[i]==GRB_LESS_EQUAL)multiplier=std::min(0.,multiplier);
   if(sense[i]==GRB_GREATER_EQUAL)multiplier=std::max(0.,multiplier);
   total=total+Interval(multiplier)*Interval(rhs[i]);
   for(int z=begin[i],end=i+1<rows?begin[i+1]:nz;z<end;++z)
    residual[indices[z]]=residual[indices[z]]-Interval(multiplier)*Interval(values[z]);
  }
  return box_bound(residual,lb,ub,total);
 }
 void initialize(GRBmodel*native,const std::vector<SingleFlowDCRBlock*>&flows,
                 const std::vector<int>&offsets,int n){
  // The graph/delay data must obey the same nonnegative-domain assumptions
  // as the DCR formulation and physical checker.
  for(auto b:flows){if(b->get_FlowDeadline()<=0||b->get_MTU()<0||b->get_FlowBurst()<0)throw std::invalid_argument("invalid DCR delay data");
   for(double d:b->get_LinkDelays())if(d<0)throw std::invalid_argument("negative DCR link delay");
   for(double d:b->get_NodeDelays())if(d<0)throw std::invalid_argument("negative DCR node delay");
  }
  {auto &shared=shared_environment();std::lock_guard<std::mutex> hold(shared.mutex);grb(GRBcopymodeltoenv(native,shared.env,&lp));}
  int nq;grb(GRBgetintattr(lp,"NumQConstrs",&nq));std::vector<int> q(nq);std::iota(q.begin(),q.end(),0);
  grb(GRBdelqconstrs(lp,nq,q.data()));std::vector<char> continuous(n,GRB_CONTINUOUS);
  grb(GRBsetcharattrarray(lp,"VType",0,n,continuous.data()));grb(GRBupdatemodel(lp));
  auto env=GRBgetenv(lp);grb(GRBresetparams(env));grb(GRBsetintparam(env,"OutputFlag",0));
  grb(GRBsetintparam(env,"Threads",1));grb(GRBsetintparam(env,"Method",1));
  grb(GRBsetintparam(env,"InfUnbdInfo",1));grb(GRBsetintparam(env,"DualReductions",0));
  grb(GRBsetdblparam(env,"FeasibilityTol",1e-9));grb(GRBsetdblparam(env,"OptimalityTol",1e-9));
  // Relax roundoff in the constructed linear rows. Equality rows become two
  // inequalities, so the resulting LP remains an OUTER approximation.
  int rows;grb(GRBgetintattr(lp,"NumConstrs",&rows));int nz=0;
  grb(GRBgetconstrs(lp,&nz,nullptr,nullptr,nullptr,0,rows));std::vector<int> begin(rows),idx(nz);
  std::vector<double> val(nz),rhs(rows),upper(n),lower(n);std::vector<char>sense(rows);
  grb(GRBgetconstrs(lp,&nz,begin.data(),idx.data(),val.data(),0,rows));
  grb(GRBgetdblattrarray(lp,"RHS",0,rows,rhs.data()));grb(GRBgetcharattrarray(lp,"Sense",0,rows,sense.data()));
  grb(GRBgetdblattrarray(lp,"UB",0,n,upper.data()));grb(GRBgetdblattrarray(lp,"LB",0,n,lower.data()));
  for(std::size_t k=0;k<flows.size();++k){int o=offsets[k],m=flows[k]->get_NArcs();double cap=flows[k]->get_FlowDeadline()/delay_scale;
   for(int a=0;a<m;++a){upper[o+a]=1;upper[o+m+a]=flows[k]->get_U(a)/rate_scale;}
   for(int a=0;a<m;++a)upper[o+2*m+a]=cap;upper[o+3*m+1]=cap;
  }
  roundoff_box=upper;
  for(int i=0;i<rows;++i){int first=begin[i],len=(i+1<rows?begin[i+1]:nz)-first;
   long double magnitude=1+std::abs(rhs[i]);for(int z=first;z<first+len;++z)magnitude+=std::abs(val[z])*std::max(std::abs(lower[idx[z]]),std::abs(upper[idx[z]]));
   double pad=std::nextafter(static_cast<double>(512*std::numeric_limits<double>::epsilon()*magnitude),INFINITY);
   char sign=sense[i];double relaxed=rhs[i]+(sign==GRB_GREATER_EQUAL?-pad:pad);
   if(sign==GRB_EQUAL){sign=GRB_LESS_EQUAL;grb(GRBaddconstr(lp,len,idx.data()+first,val.data()+first,GRB_GREATER_EQUAL,rhs[i]-pad,nullptr));}
   grb(GRBsetcharattrelement(lp,"Sense",i,sign));grb(GRBsetdblattrelement(lp,"RHS",i,relaxed));
  }
  grb(GRBupdatemodel(lp));
 }
 int add_cuts(const std::vector<double>&p,const std::vector<SingleFlowDCRBlock*>&flows,
              const std::vector<int>&offsets,const std::vector<double>&lb,const std::vector<double>&ub,bool force=false){
  int added=0;const long double shrink=1-1024*std::numeric_limits<double>::epsilon();
  auto cut=[&](std::vector<int> idx,std::vector<double> a,long double rhs){
   long double mag=1+std::abs(rhs),activity=0;
   for(std::size_t i=0;i<a.size();++i){mag+=std::abs(a[i])*std::max(std::abs(lb[idx[i]]),std::abs(roundoff_box[idx[i]]));activity+=a[i]*p[idx[i]];}
   double safe_rhs=std::nextafter(static_cast<double>(rhs+1024*std::numeric_limits<double>::epsilon()*mag),INFINITY);
   if(!force && activity<=safe_rhs+1e-12)return;
   grb(GRBaddconstr(lp,idx.size(),idx.data(),a.data(),GRB_LESS_EQUAL,safe_rhs,nullptr));++added;
  };
  for(std::size_t k=0;k<flows.size();++k){auto b=flows[k];int o=offsets[k],m=b->get_NArcs(),effective=3*m+2+b->get_NNodes();
   long double alpha=std::sqrt((long double)b->get_MTU()/(rate_scale*delay_scale))*shrink;
   for(int a=0;a<m;++a){int x=o+a,t=o+2*m+a,q=o+effective+a;if(force && p[x]<1e-8)continue;long double v0=2*alpha*p[x],v1=(long double)p[t]-p[q],norm=std::hypot(v0,v1);
    if(norm==0)continue;v0=v0/norm*shrink;v1=v1/norm*shrink;
    cut({x,t,q},{double(2*alpha*v0),double(v1-1),double(-v1-1)},0);
   }
   int r=o+3*m,t=r+1;alpha=std::sqrt((long double)b->get_FlowBurst()/(rate_scale*delay_scale))*shrink;
   long double v0=2*alpha,v1=(long double)p[r]-p[t],norm=std::hypot(v0,v1);
   if(norm>0){v0=v0/norm*shrink;v1=v1/norm*shrink;cut({r,t},{double(v1-1),double(-v1-1)},-2*alpha*v0);}
  }
  grb(GRBupdatemodel(lp));return added;
 }
};
}
