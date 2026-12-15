#include "dcr_primal_validation.h"
#include "compare/scaled_dcr_certificate.h"
#include "MultiFlowDCRBlock.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>
using namespace SMSpp_di_unipi_it;
static void require(bool value,const char *message){if(!value)throw std::runtime_error(message);}
int main(int argc,char **argv){
 try{
  require(argc==2,"expected regression input");MultiFlowDCRBlock block;
  netCDF::NcFile file(argv[1],netCDF::NcFile::read);block.deserialize(file.getGroup("Block_0"));
  block.generate_abstract_variables();block.generate_objective();
  std::vector<SingleFlowDCRBlock *> flows;DCRPrimal::Point point;
  for(auto child:block.get_nested_Blocks()){auto flow=dynamic_cast<SingleFlowDCRBlock *>(child);require(flow,"expected DCR flow");flows.push_back(flow);point.x.emplace_back(flow->get_NArcs(),0);point.r.emplace_back(flow->get_NArcs(),0);}
  require(flows.size()==2 && flows[0]->get_NArcs()>121,"unexpected regression instance");
  const std::vector<std::vector<std::pair<unsigned,double>>> saved={
   {{0,790.72700000000009},{3,1600},{88,1293.3426148573158},{104,4709.9596310969055},{121,4709.9596310969055}},
   {{0,809.2730016374951},{15,15999.999999999996},{88,14706.657385142755},{104,53559.697031140087}}};
  for(unsigned k=0;k<2;++k)for(auto [a,r]:saved[k]){point.x[k][a]=1;point.r[k][a]=r;}
  const double original_cost=double(DCRPrimal::cost(flows,point));
  auto & capacity=block.get_U();bool capacity_violation=false;
  for(unsigned a=0;a<capacity.size();++a) {
   long double total=0;for(auto & r:point.r)total+=r[a];
   if(total>capacity[a]) {capacity_violation=true;break;}
  }
  if(!capacity_violation)for(unsigned a=0;a<capacity.size();++a) {
   if(point.x[0][a]!=1 || point.x[1][a]!=1)continue;
   const long double margin=1024*std::numeric_limits<double>::epsilon()*
                            std::max(1.,std::abs(capacity[a]));
   for(unsigned k=0;k<2;++k) {
    const unsigned other=1-k;
    const long double candidate=(long double)capacity[a]-point.r[other][a]+margin;
    if(candidate>point.r[k][a] && candidate<=flows[k]->get_U(a)) {
     point.r[k][a]=double(candidate);capacity_violation=true;break;
    }
   }
   if(capacity_violation)break;
  }
  require(capacity_violation,"cannot construct capacity-violating regression point");
  const double violating_cost=double(DCRPrimal::cost(flows,point));
  require(!DCRPrimal::check(flows,&capacity,point),"capacity-violating point accepted as strict");
  require(DCRPrimal::polish(flows,&capacity,point),"cannot polish saturated-arc regression");
  require(DCRPrimal::check(flows,&capacity,point),"polished point is not strictly feasible");
  const double cost=double(DCRPrimal::cost(flows,point));
  require(cost>=original_cost-0.1 && cost<=violating_cost+0.1,
          "unexpected polished objective");
  auto b=flows[0];b->chg_cost(1000001,0);b->chg_cost(10001,88);
  DCRScaled::Gurobi native;DCRScaled::build(native,*b);DCRScaled::Certificate certificate;
  auto checked=[&]{
   long double upper=0;for(unsigned a=0;a<b->get_NArcs();++a)upper+=(long double)b->get_C(a)*point.r[0][a];
   double bound=certificate.bound(native.model,{b},{0},DCRScaled::objective_scale,2,double(upper),1e-5);
   require(std::isfinite(bound)&&bound>0&&bound<=upper,"checked bound is missing or exceeds independent feasible cost");
  };
  checked();
  // Reoptimization must refresh physical costs and retain valid cuts when
  // an unused arc is closed and then opened again.
  b->chg_cost(2000001,0);DCRScaled::grb(GRBsetdblattrelement(native.model,"Obj",b->get_NArcs(),b->get_C(0)*DCRScaled::rate_scale/DCRScaled::objective_scale));
  checked();
  b->close_arc(1);DCRScaled::grb(GRBsetdblattrelement(native.model,"UB",1,0));DCRScaled::grb(GRBsetdblattrelement(native.model,"UB",b->get_NArcs()+1,0));DCRScaled::grb(GRBupdatemodel(native.model));checked();
  b->open_arc(1);DCRScaled::grb(GRBsetdblattrelement(native.model,"UB",1,1));DCRScaled::grb(GRBsetdblattrelement(native.model,"UB",b->get_NArcs()+1,b->get_U(1)/DCRScaled::rate_scale));DCRScaled::grb(GRBupdatemodel(native.model));checked();
  std::cout<<"saturated-capacity repair and large-objective certificates passed\n";return 0;
 }catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}
}
