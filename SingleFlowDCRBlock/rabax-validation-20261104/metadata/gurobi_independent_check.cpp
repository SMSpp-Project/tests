// Direct replay of an exported root-level SingleFlowDCRBlock netCDF group.
// No reference optimizer is needed: validate routing, rates, delay and cost
// independently of the solver's own feasibility and objective accessors.
#include "SingleFlowDCRBlock.h"
#include "BranchAndXSolver.h"
#include <chrono>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <memory>

using namespace SMSpp_di_unipi_it;
static void number(double value) {
 if(std::isfinite(value)) std::cout<<value;
 else std::cout<<'"'<<(std::isnan(value)?"nan":value>0?"inf":"-inf")<<'"';
}
int main(int argc,char ** argv) {
 if(argc!=4) {std::cerr<<"usage: rabax_replay input.nc4 inner-config seconds\n";return 2;}
 try {
  SingleFlowDCRBlock block;
  netCDF::NcFile file(argv[1],netCDF::NcFile::read);
  block.deserialize(file);
  block.generate_objective();
  std::unique_ptr<Configuration> bc(Configuration::deserialize("DCRCfg-socp.txt"));
  dynamic_cast<BlockConfig *>(bc.get())->apply(&block);
  block.generate_abstract_constraints();
  std::unique_ptr<Solver> owner(Solver::new_Solver("GRBMILPSolver"));
  auto & solver=*owner;
  std::unique_ptr<Configuration> cc(Configuration::deserialize(argv[2]));
  solver.set_ComputeConfig(dynamic_cast<ComputeConfig *>(cc.get()));
  solver.set_par(Solver::dblAbsAcc,1e-6);
  solver.set_par(Solver::dblRelAcc,1e-6);
  solver.set_par(Solver::dblMaxTime,std::stod(argv[3]));
  block.register_Solver(&solver);
  const auto start=std::chrono::steady_clock::now();
  const int status=solver.compute();
  const double elapsed=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
  const bool readable=status==Solver::kOK || status==Solver::kStopTime ||
   status==Solver::kStopIter || status==Solver::kLowPrecision || status==Solver::kInfeasible;
  double lb=-INFINITY,ub=INFINITY,cost=INFINITY,delay=INFINITY;
  bool feasible=false,consistent=true;
  if(readable) {
   lb=solver.get_lb();ub=solver.get_ub();
   if(solver.has_var_solution()) {
    std::unique_ptr<Solution> sol(solver.get_Solution());
    auto d=dynamic_cast<DCRSolution *>(sol.get());
    if(d && d->get_x().size()==block.get_NArcs() && d->get_r().size()==block.get_NArcs()) {
     const auto & X=d->get_x();const auto & R=d->get_r();
     feasible=true;cost=0;delay=0;
     double rmin=INFINITY;
     std::vector<double> balances(block.get_NNodes(),0);
     const auto & ld=block.get_LinkDelays();const auto & nd=block.get_NodeDelays();
     constexpr double eps=1e-5;
     for(Block::Index a=0;a<block.get_NArcs();++a) {
      if(block.is_deleted(a)) continue;
      const double x=X[a],r=R[a],u=block.get_U(a);
      feasible &= std::isfinite(x) && std::isfinite(r) &&
       std::abs(x-std::round(x))<=eps && x>=-eps && x<=1+eps &&
       r>=-eps && r<=u*x+eps*std::max(1.0,u) &&
       r>=block.get_rho()*x-eps*std::max(1.0,block.get_rho());
      if(block.is_closed(a) && x>eps) feasible=false;
      balances[block.get_SN(a)-1]+=x;balances[block.get_EN(a)-1]-=x;
      cost+=block.get_C(a)*r+block.get_x_obj_coeff(a)*x;
      if(x>eps) {
       if(!(r>0)) feasible=false;
       rmin=std::min(rmin,r);
       delay+=x*(block.get_MTU()/u+(ld.empty()?0:ld[a])+
        (nd.empty()?0:nd[block.get_SN(a)-1]))+block.get_MTU()*x*x/r;
      }
     }
     delay+=block.get_FlowBurst()/rmin;
     feasible &= std::isfinite(cost) && std::isfinite(delay) &&
      delay<=block.get_FlowDeadline()+eps*std::max(1.0,block.get_FlowDeadline());
     for(Block::Index v=0;v<balances.size();++v)
      feasible &= std::abs(balances[v]+block.get_B(v))<=eps;
     consistent=feasible && std::abs(cost-ub)<=1e-6*std::max(1.0,std::abs(cost));
    }
   }
   consistent &= !std::isnan(lb) && !std::isnan(ub) &&
    (!std::isfinite(ub) || lb<=ub+1e-6*std::max(1.0,std::abs(ub)));
   if(status==Solver::kOK) consistent &= feasible &&
    ub-lb<=1e-6*std::max(1.0,std::abs(ub));
  }
  std::cout<<std::setprecision(17)<<"{\"status\":"<<status<<",\"lb\":";number(lb);
  std::cout<<",\"ub\":";number(ub);std::cout<<",\"cost\":";number(cost);
  std::cout<<",\"delay\":";number(delay);
  std::cout<<",\"feasible\":"<<(feasible?"true":"false")
   <<",\"consistent\":"<<(consistent?"true":"false")
   <<",\"nodes\":"<<0<<",\"seconds\":"<<elapsed<<"}\n";
  block.unregister_Solver(&solver);
  return readable && consistent ? 0 : 1;
 } catch(const std::exception & e) {std::cerr<<e.what()<<'\n';return 2;}
}
