// Direct replay of an exported root-level SingleFlowDCRBlock netCDF group.
// No reference optimizer is needed: validate routing, rates, delay and cost
// independently of the solver's own feasibility and objective accessors.
#include "SingleFlowDCRBlock.h"
#include "BranchAndXSolver.h"
#include "BlockSolverConfig.h"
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
 const bool configured = argc==4 && std::string(argv[1])=="--config";
 if(argc!=4) {std::cerr<<"usage: rabax_replay input.nc4 inner-config seconds\n"
  <<"   or: rabax_replay --config input.nc4 BlockSolverConfig.txt\n";return 2;}
 try {
  SingleFlowDCRBlock block;
  netCDF::NcFile file(argv[configured?2:1],netCDF::NcFile::read);
  const auto group=file.getGroup("Block_0");
  block.deserialize(group.isNull()?netCDF::NcGroup(file):group);
  block.generate_objective();
  BranchAndXSolver solver;
  if(configured) {
   std::unique_ptr<Configuration> config(Configuration::deserialize(argv[3]));
   auto bsc=dynamic_cast<BlockSolverConfig *>(config.get());
   if(!bsc || bsc->num_ComputeConfig()!=1 || bsc->get_SolverName(0)!="BranchAndXSolver")
    throw std::invalid_argument("expected one BranchAndXSolver in BlockSolverConfig");
   solver.set_ComputeConfig(bsc->get_SolverConfig(0));
  } else {
   solver.set_par(solver.str_par_str2idx("strNameOfBlockSolverConfigurationFile"),std::string(argv[2]));
   solver.set_par(Solver::dblAbsAcc,1e-6);
   solver.set_par(Solver::dblRelAcc,1e-6);
   solver.set_par(Solver::dblMaxTime,std::stod(argv[3]));
  }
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
     // Flow balance alone permits circulations. Independently require one
     // connected simple s-t path, consistent with the corrected RaBAX domain.
     std::vector<int> next(block.get_NNodes(),-1),incoming(block.get_NNodes(),0);
     int source=-1,sink=-1;unsigned selected=0;
     for(Block::Index v=0;v<block.get_NNodes();++v) {
      if(block.get_B(v)==-1 && source<0)source=v;
      else if(block.get_B(v)==1 && sink<0)sink=v;
      else if(block.get_B(v)!=0)feasible=false;
     }
     for(Block::Index a=0;a<X.size();++a)if(X[a]>eps) {
      const auto u=block.get_SN(a)-1,v=block.get_EN(a)-1;
      if(next[u]>=0 || ++incoming[v]>1)feasible=false;
      next[u]=a;++selected;
     }
     if(source<0 || sink<0)feasible=false;
     else {
      if(incoming[source] || next[sink]>=0)feasible=false;
      std::vector<bool> visited(block.get_NNodes(),false);
      int v=source;unsigned used=0;
      while(v!=sink && next[v]>=0 && !visited[v]) {
       visited[v]=true;v=block.get_EN(next[v])-1;++used;
      }
      if(v!=sink || used!=selected)feasible=false;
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
  std::cout<<std::setprecision(17)<<"{\"routing_model\":\"single_simple_path\",\"status\":"<<status<<",\"lb\":";number(lb);
  std::cout<<",\"ub\":";number(ub);std::cout<<",\"cost\":";number(cost);
  std::cout<<",\"delay\":";number(delay);
  std::cout<<",\"feasible\":"<<(feasible?"true":"false")
   <<",\"consistent\":"<<(consistent?"true":"false")
   <<",\"nodes\":"<<solver.get_evaluated_nodes()<<",\"seconds\":"<<elapsed<<"}\n";
  block.unregister_Solver(&solver);
  return readable && consistent ? 0 : 1;
 } catch(const std::exception & e) {std::cerr<<e.what()<<'\n';return 2;}
}
