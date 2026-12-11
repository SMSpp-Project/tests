#pragma once
#include "SingleFlowDCRBlock.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

namespace DCRPrimal {
using namespace SMSpp_di_unipi_it;
struct Point {std::vector<std::vector<double>> x,r;};
inline long double up(long double x){return std::nextafter(x,INFINITY);}
inline long double delay(const SingleFlowDCRBlock &b,const std::vector<double>&x,const std::vector<double>&r){
 long double result=0,minimum=INFINITY;auto &ld=b.get_LinkDelays();auto &nd=b.get_NodeDelays();
 for(unsigned a=0;a<x.size();++a)if(x[a]==1){
  if(!(r[a]>0))return INFINITY;minimum=std::min(minimum,(long double)r[a]);
  long double term=up((long double)b.get_MTU()/b.get_U(a));
  if(!ld.empty())term=up(term+ld[a]);if(!nd.empty())term=up(term+nd[b.get_SN(a)-1]);
  term=up(term+up((long double)b.get_MTU()/r[a]));result=up(result+term);
 }
 if(!std::isfinite(minimum))return INFINITY;
 return up(result+up((long double)b.get_FlowBurst()/minimum));
}
inline bool path(const SingleFlowDCRBlock&b,const std::vector<double>&x){
 int source=-1,sink=-1;unsigned selected=0;std::vector<int> next(b.get_NNodes(),-1),in(b.get_NNodes(),0);
 for(unsigned v=0;v<b.get_NNodes();++v){if(b.get_B(v)==-1 && source<0)source=v;else if(b.get_B(v)==1 && sink<0)sink=v;else if(b.get_B(v)!=0)return false;}
 if(source<0||sink<0)return false;
 for(unsigned a=0;a<x.size();++a){if(x[a]==0)continue;if(x[a]!=1||b.is_closed(a)||b.is_deleted(a))return false;
  int u=b.get_SN(a)-1,v=b.get_EN(a)-1;if(next[u]>=0||++in[v]>1)return false;next[u]=a;++selected;
 }
 if(in[source]||next[sink]>=0)return false;
 unsigned used=0;for(int v=source;v!=sink;){if(next[v]<0||used>=selected)return false;v=b.get_EN(next[v])-1;++used;}
 return used==selected;
}
inline bool check(const std::vector<SingleFlowDCRBlock*>&flows,const std::vector<double>*capacity,const Point&p){
 if(p.x.size()!=flows.size()||p.r.size()!=flows.size())return false;
 for(unsigned k=0;k<flows.size();++k){auto b=flows[k];if(p.x[k].size()!=b->get_NArcs()||p.r[k].size()!=b->get_NArcs()||!path(*b,p.x[k]))return false;
  for(unsigned a=0;a<b->get_NArcs();++a){double r=p.r[k][a];if(!std::isfinite(r))return false;
   if(p.x[k][a]==0){if(r!=0)return false;}else if(r<b->get_rho()||r>b->get_U(a))return false;
  }
  if(delay(*b,p.x[k],p.r[k])>b->get_FlowDeadline())return false;
 }
 if(capacity)for(unsigned a=0;a<capacity->size();++a){long double total=0;
  for(auto &r:p.r)if(r[a]!=0)total=up(total+r[a]);if(total>(*capacity)[a])return false;
 }
 return true;
}
inline long double cost(const std::vector<SingleFlowDCRBlock*>&flows,const Point&p){
 long double result=0;
 for(unsigned k=0;k<flows.size();++k)for(unsigned a=0;a<flows[k]->get_NArcs();++a)if(!flows[k]->is_deleted(a))
  result=up(up(result+up(((long double)flows[k]->get_C(a))*p.r[k][a]))+up(((long double)flows[k]->get_x_obj_coeff(a))*p.x[k][a]));
 return result;
}
// Small, deterministic fixed-path feasibility polishing, common to every
// backend. It never changes routing and never invokes an optimization solver.
// Failure leaves the original point untouched and reports no strict UB.
inline bool polish(const std::vector<SingleFlowDCRBlock*>&flows,const std::vector<double>*capacity,Point&p){
 if(p.x.size()!=flows.size()||p.r.size()!=flows.size())return false;
 Point q=p;const double eps=std::numeric_limits<double>::epsilon();
 for(unsigned k=0;k<flows.size();++k){auto b=flows[k];
  if(q.x[k].size()!=b->get_NArcs()||q.r[k].size()!=b->get_NArcs())return false;
  for(unsigned a=0;a<b->get_NArcs();++a){double x=q.x[k][a],r=q.r[k][a];if(!std::isfinite(x)||!std::isfinite(r)||std::abs(x-std::round(x))>1e-8)return false;
   q.x[k][a]=std::round(x);q.r[k][a]=q.x[k][a]==0?0:std::max(b->get_rho(),std::min(b->get_U(a),r));
  }
  if(!path(*b,q.x[k]))return false;
 }
 if(check(flows,capacity,q)){p=std::move(q);return true;}
 if(capacity)for(unsigned a=0;a<capacity->size();++a){
  long double sum=0;for(auto&r:q.r)sum+=r[a];
  long double target=(*capacity)[a]-256*eps*std::max(1.,std::abs((*capacity)[a]));
  if(sum<=target)continue;
  for(unsigned k=0;k<flows.size()&&sum>target;++k)if(q.x[k][a]==1){
   long double spare=(long double)q.r[k][a]-flows[k]->get_rho();
   if(spare<=0)continue;double value=std::max(flows[k]->get_rho(),std::nextafter(double((long double)q.r[k][a]-std::min(spare,sum-target)),-INFINITY));
   sum+=(long double)value-q.r[k][a];q.r[k][a]=value;
  }
  if(sum>(*capacity)[a])return false;
 }
 for(unsigned k=0;k<flows.size();++k){auto b=flows[k];double deadline=b->get_FlowDeadline();
  if(delay(*b,q.x[k],q.r[k])<=deadline)continue;
  auto initial=q.r[k],limit=initial;
  for(unsigned a=0;a<initial.size();++a)if(q.x[k][a]==1){
   long double max_rate=b->get_U(a);
   if(capacity){long double others=0;for(unsigned h=0;h<flows.size();++h)if(h!=k)others=up(others+q.r[h][a]);
    max_rate=std::min(max_rate,(long double)(*capacity)[a]-others-256*eps*std::max(1.,std::abs((*capacity)[a])));
   }
   limit[a]=std::max(initial[a],std::nextafter(static_cast<double>(max_rate),-INFINITY));
  }
  const long double target=deadline-1024*eps*std::max(1.,std::abs(deadline));
  if(delay(*b,q.x[k],limit)>target)return false;
  double lo=0,hi=1;
  for(int iteration=0;iteration<60;++iteration){double t=(lo+hi)/2;auto trial=initial;
   for(unsigned a=0;a<trial.size();++a)trial[a]=initial[a]+t*(limit[a]-initial[a]);
   if(delay(*b,q.x[k],trial)<=target)hi=t;else lo=t;
  }
  for(unsigned a=0;a<initial.size();++a)q.r[k][a]=initial[a]+hi*(limit[a]-initial[a]);
 }
 if(!check(flows,capacity,q))return false;p=std::move(q);return true;
}
}
