#pragma once
#include "SingleFlowDCRBlock.h"
#include <gurobi_c.h>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <iostream>
#include <mutex>
#include <stdexcept>
#include <vector>
namespace DCRScaled {
using namespace SMSpp_di_unipi_it;
using Clock=std::chrono::steady_clock;
constexpr double rate_scale=10000, delay_scale=10, objective_scale=100000;
static double seconds(Clock::time_point t) {return std::chrono::duration<double>(Clock::now()-t).count();}
static void grb(int error) {if(error) throw std::runtime_error("Gurobi error "+std::to_string(error));}
static void number(double x) {
 if(std::isfinite(x)) std::cout<<x;
 else std::cout<<'"'<<(std::isnan(x)?"nan":x>0?"inf":"-inf")<<'"';
}
struct SharedEnvironment {
 GRBenv *env=nullptr;std::mutex mutex;
 SharedEnvironment(){grb(GRBloadenv(&env,nullptr));grb(GRBsetintparam(env,"OutputFlag",0));}
 ~SharedEnvironment(){if(env)GRBfreeenv(env);}
};
inline SharedEnvironment & shared_environment(){static SharedEnvironment value;return value;}
struct Gurobi {
 GRBenv *env=nullptr;GRBmodel *model=nullptr;
 Gurobi(){env=shared_environment().env;}
 ~Gurobi(){if(model)GRBfreemodel(model);}
};
static void new_model(Gurobi &g){auto &shared=shared_environment();std::lock_guard<std::mutex> hold(shared.mutex);grb(GRBnewmodel(g.env,&g.model,"DCR_scaled_SOCP",0,nullptr,nullptr,nullptr,nullptr,nullptr));}

struct Check {
 double cost=INFINITY, delay=INFINITY, integrality=INFINITY;
 double flow=INFINITY, link=INFINITY, delay_excess=INFINITY;
 bool feasible=false, rounded_feasible=false;
};
// Independently verify that all selected arcs form exactly one simple path.
static bool single_path(const SingleFlowDCRBlock &b,const std::vector<double>&x) {
 if(x.size()!=b.get_NArcs()) return false;
 int source=-1,sink=-1;
 for(unsigned v=0;v<b.get_NNodes();++v) {
  if(b.get_B(v)==-1 && source<0) source=v;
  else if(b.get_B(v)==1 && sink<0) sink=v;
  else if(b.get_B(v)!=0) return false;
 }
 if(source<0 || sink<0) return false;
 std::vector<int> next(b.get_NNodes(),-1),incoming(b.get_NNodes(),0);
 unsigned selected=0;
 for(unsigned a=0;a<x.size();++a) {
  if(!std::isfinite(x[a]) || std::abs(x[a]-std::round(x[a]))>1e-8) return false;
  if(std::round(x[a])==0) continue;
  if(std::round(x[a])!=1 || next[b.get_SN(a)-1]>=0 || ++incoming[b.get_EN(a)-1]>1) return false;
  next[b.get_SN(a)-1]=a;++selected;
 }
 if(incoming[source] || next[sink]>=0) return false;
 std::vector<bool> visited(b.get_NNodes(),false);
 unsigned used=0;int v=source;
 while(v!=sink) {
  if(visited[v] || next[v]<0) return false;
  visited[v]=true;const int a=next[v];v=b.get_EN(a)-1;++used;
 }
 return used==selected;
}
// Check both the raw and rounded routing on the ORIGINAL physical data.
// No rate clipping or feasibility repair is performed by this checker.
static Check check(const SingleFlowDCRBlock &b,const std::vector<double>&x,
                   const std::vector<double>&r,bool rounded=false) {
 Check c; if(x.size()!=b.get_NArcs() || r.size()!=x.size()) return c;
 long double cost=0,delay=0,minimum=INFINITY,link=0,integrality=0;
 std::vector<long double> balance(b.get_NNodes(),0);
 bool valid=single_path(b,x); const auto &ld=b.get_LinkDelays(); const auto &nd=b.get_NodeDelays();
 for(unsigned a=0;a<x.size();++a) {
  const long double xa=rounded?std::round(x[a]):x[a],ra=r[a],u=b.get_U(a);
  if(!std::isfinite(xa) || !std::isfinite(ra)) {valid=false;continue;}
  integrality=std::max(integrality,std::abs(xa-std::round(xa)));
  const long double violation=std::max({-xa,xa-1,-ra,ra-u*xa,
                                      (long double)b.get_rho()*xa-ra});
  link=std::max(link,violation/std::max(1.L,u));
  if((b.is_closed(a)||b.is_deleted(a)) && std::abs(xa)>1e-9) valid=false;
  balance[b.get_SN(a)-1]+=xa;balance[b.get_EN(a)-1]-=xa;
  if(!b.is_deleted(a)) cost+=b.get_C(a)*ra+b.get_x_obj_coeff(a)*xa;
  // An integral routing is interpreted exactly as its rounded binary vector
  // when evaluating the network-calculus minimum on selected arcs.
  if(std::round(xa)>0) {
   if(!(ra>0)) {valid=false;continue;}
   minimum=std::min(minimum,ra);
   delay+=xa*(b.get_MTU()/u+(ld.empty()?0:ld[a])+
     (nd.empty()?0:nd[b.get_SN(a)-1]))+b.get_MTU()*xa*xa/ra;
  }
 }
 delay+=b.get_FlowBurst()/minimum;
 long double flow=0;
 for(unsigned v=0;v<balance.size();++v) flow=std::max(flow,std::abs(balance[v]+b.get_B(v)));
 c.cost=cost;c.delay=delay;c.integrality=integrality;c.link=link;c.flow=flow;
 c.delay_excess=delay-b.get_FlowDeadline();
 c.feasible=valid && std::isfinite(cost) && std::isfinite(delay) && minimum<INFINITY &&
  integrality<=1e-9 && flow<=1e-8 && link<=1e-8 &&
  c.delay_excess<=1e-8*std::max(1.,b.get_FlowDeadline());
 return c;
}

static int append_flow(Gurobi &g,const SingleFlowDCRBlock &b,int offset) {
 const int m=b.get_NArcs(),n=b.get_NNodes(),nr=3*m,nt=3*m+1,order=3*m+2,
           effective_rate=order+n,N=effective_rate+m;
 std::vector<double> obj(N,0),lo(N,0),hi(N,GRB_INFINITY);
 std::vector<char> type(N,GRB_CONTINUOUS);
 double maximum=0;
 for(int a=0;a<m;++a) {
  const double u=b.get_U(a);
  if(!std::isfinite(u)||u<=0) throw std::invalid_argument("comparison needs finite positive capacities");
  maximum=std::max(maximum,u);
  type[a]=GRB_BINARY;hi[a]=b.is_closed(a)||b.is_deleted(a)?0:1;
  hi[m+a]=u/rate_scale;
  // q = r + U(1-x): q equals r on a selected arc and U otherwise.
  // Its cone never has the degenerate (r,theta)=(0,0) unused-arc apex.
  hi[effective_rate+a]=u/rate_scale;
  const double rate_floor=std::max(b.get_rho(),b.get_MTU()/b.get_FlowDeadline());
  lo[effective_rate+a]=std::min(u,rate_floor)/rate_scale;
  obj[a]=b.get_x_obj_coeff(a)/objective_scale;
  obj[m+a]=b.get_C(a)*rate_scale/objective_scale;
 }
 hi[nr]=maximum/rate_scale;
 lo[nr]=std::max(b.get_rho(),b.get_FlowBurst()/b.get_FlowDeadline())/rate_scale;
 for(int v=0;v<n;++v) hi[order+v]=b.get_B(v)==-1 ? 0 : n-1;
 grb(GRBaddvars(g.model,N,0,nullptr,nullptr,nullptr,obj.data(),lo.data(),hi.data(),type.data(),nullptr));
 grb(GRBupdatemodel(g.model));
 auto row=[&](std::vector<int> indices,std::vector<double> values,char sense,double rhs) {
  for(auto &index:indices)index+=offset;
  double scale=std::max(1.,std::abs(rhs));for(double v:values)scale=std::max(scale,std::abs(v));
  for(double &v:values)v/=scale;
  grb(GRBaddconstr(g.model,indices.size(),indices.data(),values.data(),sense,rhs/scale,nullptr));
 };
 for(int v=0;v<n;++v) {
  std::vector<int> idx;std::vector<double> val;
  for(int a=0;a<m;++a) {
   const double sign=(b.get_SN(a)==unsigned(v+1)?1.:0.)-(b.get_EN(a)==unsigned(v+1)?1.:0.);
   if(sign) {idx.push_back(a);val.push_back(sign);}
  }
  row(idx,val,GRB_EQUAL,-b.get_B(v));
  std::vector<int> out,in;
  for(int a=0;a<m;++a) {
   if(b.get_SN(a)==unsigned(v+1)) out.push_back(a);
   if(b.get_EN(a)==unsigned(v+1)) in.push_back(a);
  }
  row(out,std::vector<double>(out.size(),1),GRB_LESS_EQUAL,b.get_B(v)==1?0:1);
  row(in,std::vector<double>(in.size(),1),GRB_LESS_EQUAL,b.get_B(v)==-1?0:1);
 }
 std::vector<int> di{nt};std::vector<double> dv{delay_scale};
 const auto &ld=b.get_LinkDelays();const auto &nd=b.get_NodeDelays();
 for(int a=0;a<m;++a) {
  // Unit flow + degrees <= 1 leaves a path and possibly disjoint cycles.
  // Continuous topological orders eliminate every selected directed cycle.
  if(b.get_SN(a)==b.get_EN(a)) row({a},{1},GRB_EQUAL,0);
  else row({order+int(b.get_SN(a))-1,order+int(b.get_EN(a))-1,a},
           {1,-1,double(n)},GRB_LESS_EQUAL,n-1);
  row({m+a,a},{1,-b.get_U(a)/rate_scale},GRB_LESS_EQUAL,0);
  row({a,m+a},{std::max(b.get_rho(),b.get_MTU()/b.get_FlowDeadline())/rate_scale,-1},GRB_LESS_EQUAL,0);
  row({effective_rate+a,m+a,a},{1,-1,b.get_U(a)/rate_scale},GRB_EQUAL,b.get_U(a)/rate_scale);
  row({nr,m+a,a},{1,-1,maximum/rate_scale},GRB_LESS_EQUAL,maximum/rate_scale);
  di.push_back(2*m+a);dv.push_back(delay_scale);
  di.push_back(a);dv.push_back(b.get_MTU()/b.get_U(a)+(ld.empty()?0:ld[a])+
                                         (nd.empty()?0:nd[b.get_SN(a)-1]));
  int qrow[]={offset+a,offset+2*m+a},qcol[]={offset+a,offset+effective_rate+a};
  const double scale=std::max(b.get_MTU(),rate_scale*delay_scale);
  double qval[]={b.get_MTU()/scale,-rate_scale*delay_scale/scale};
  const auto name="arc_cone_"+std::to_string(offset)+"_"+std::to_string(a);
  grb(GRBaddqconstr(g.model,0,nullptr,nullptr,2,qrow,qcol,qval,GRB_LESS_EQUAL,0,name.c_str()));
 }
 row(di,dv,GRB_LESS_EQUAL,b.get_FlowDeadline());
 int qr=offset+nr,qc=offset+nt;const double scale=std::max(1.,std::max(b.get_FlowBurst(),rate_scale*delay_scale));
 double qv=-rate_scale*delay_scale/scale;
 const auto burst_name="burst_cone_"+std::to_string(offset);
 grb(GRBaddqconstr(g.model,0,nullptr,nullptr,1,&qr,&qc,&qv,GRB_LESS_EQUAL,-b.get_FlowBurst()/scale,burst_name.c_str()));
 grb(GRBupdatemodel(g.model));
 return N;
}
static void build(Gurobi &g,const SingleFlowDCRBlock &b){new_model(g);append_flow(g,b,0);}

}
