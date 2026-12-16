// Independent processes for each solver; no incumbent or warm start is shared.
#include "SingleFlowDCRBlock.h"
#include "BranchAndXSolver.h"
#include "BlockSolverConfig.h"
#include <gurobi_c.h>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <stdexcept>

using namespace SMSpp_di_unipi_it;
using Clock=std::chrono::steady_clock;
#include "scaled_dcr_model.h"
using namespace DCRScaled;

int main(int argc,char **argv) {
 try {
  if(argc==2 && std::string(argv[1])=="--check-license") {Gurobi g;return 0;}
  if(argc!=5) throw std::invalid_argument("usage: SFDCR_compare sfdcr|gurobi input.nc4 settings seconds|unlimited");
  const std::string mode=argv[1];
  if(mode!="sfdcr" && mode!="gurobi") throw std::invalid_argument("unknown solver");
  const double budget=std::string(argv[4])=="unlimited"?INFINITY:std::stod(argv[4]);
  if(!(budget>0)) throw std::invalid_argument("seconds must be positive");
  const auto total_start=Clock::now();
  std::ofstream sfdcr_log;
  if(mode=="sfdcr") {
   sfdcr_log.open("sfdcr.log");
   if(!sfdcr_log) throw std::runtime_error("cannot open sfdcr.log");
   sfdcr_log<<std::setprecision(17)<<"[start] solver=SFDCR threads=1 "
    <<"inherit_bounds=1 seconds="<<budget<<" input="<<argv[2]<<std::endl;
  }
  SingleFlowDCRBlock b;
  netCDF::NcFile file(argv[2],netCDF::NcFile::read);const auto group=file.getGroup("Block_0");
  b.deserialize(group.isNull()?netCDF::NcGroup(file):group);b.generate_objective();
  int sources=0,sinks=0;
  for(unsigned v=0;v<b.get_NNodes();++v) {
   const auto deficit=b.get_B(v);
   if(deficit==-1) ++sources;else if(deficit==1) ++sinks;
   else if(deficit!=0) throw std::invalid_argument("simple-path comparison needs unit source/sink demands");
  }
  if(sources!=1 || sinks!=1) throw std::invalid_argument("simple-path comparison needs one source and sink");
  std::vector<double> x,r;double lb=-INFINITY,ub=INFINITY,solve=0,setup=0,nodes=0;
  int status=Solver::kError,native_status=0;bool readable=false;
  double relative_gap=1e-6,absolute_gap=1e-6;
  std::string strategy="Gurobi";
  if(mode=="sfdcr") {
   BranchAndXSolver s;
   s.set_log(&sfdcr_log);
   std::unique_ptr<Configuration> cfg(Configuration::deserialize(argv[3]));
   auto bc=dynamic_cast<BlockSolverConfig*>(cfg.get());
   if(!bc||bc->num_ComputeConfig()!=1||bc->get_SolverName(0)!="BranchAndXSolver")
    throw std::invalid_argument("expected one BranchAndXSolver");
   s.set_ComputeConfig(bc->get_SolverConfig(0));
   relative_gap=s.get_dbl_par(Solver::dblRelAcc);
   absolute_gap=s.get_dbl_par(Solver::dblAbsAcc);
   const auto method=s.get_int_par(s.intSolveMethod);
   if(s.get_int_par(Solver::intMaxThread)!=1 || s.get_int_par(s.intTreeExplorer)!=0 ||
      (method!=s.DFS && method!=s.BestFS))
    throw std::invalid_argument("SFDCR needs sequential own DFS or BestFirst");
   strategy=method==s.DFS?"DFS":"BestFirst";
   sfdcr_log<<"[strategy] tree="<<strategy<<" threads=1 routing_model=single_simple_path branching=close/close"<<std::endl;
   s.set_par(Solver::dblMaxTime,budget);b.register_Solver(&s);
   setup=seconds(total_start);
   const auto start=Clock::now();status=s.compute();solve=seconds(start);nodes=s.get_evaluated_nodes();
   readable=status==Solver::kOK||status==Solver::kStopTime||status==Solver::kStopIter||
            status==Solver::kLowPrecision||status==Solver::kInfeasible;
   if(readable) {
    lb=s.get_lb();ub=s.get_ub();
    if(s.has_var_solution()) {
     std::unique_ptr<Solution> sol(s.get_Solution());auto ds=dynamic_cast<DCRSolution*>(sol.get());
     if(ds) {x=ds->get_x();r=ds->get_r();}
    }
   }
   b.unregister_Solver(&s);
  } else {
   Gurobi g;build(g,b);auto env=GRBgetenv(g.model);
   grb(GRBreadparams(env,argv[3]));
   grb(GRBsetintparam(env,"OutputFlag",1));
   grb(GRBsetintparam(env,"LogToConsole",0));
   grb(GRBsetstrparam(env,"LogFile","gurobi.log"));
   grb(GRBgetdblparam(env,"MIPGap",&relative_gap));
   grb(GRBgetdblparam(env,"MIPGapAbs",&absolute_gap));absolute_gap*=objective_scale;
   grb(GRBsetdblparam(env,"TimeLimit",std::isfinite(budget)?budget:GRB_INFINITY));
   int threads;grb(GRBgetintparam(env,"Threads",&threads));
   if(threads!=1) throw std::invalid_argument("Gurobi needs Threads=1");
   grb(GRBwriteparams(env,"effective.prm"));grb(GRBwrite(g.model,"scaled.mps"));
   setup=seconds(total_start);
   const auto start=Clock::now();grb(GRBoptimize(g.model));solve=seconds(start);
   grb(GRBgetintattr(g.model,"Status",&native_status));
   status=native_status==GRB_OPTIMAL?int(Solver::kOK):native_status==GRB_INFEASIBLE?
    int(Solver::kInfeasible):native_status==GRB_TIME_LIMIT?int(Solver::kStopTime):int(Solver::kLowPrecision);
   // A feasible incumbent can survive a numerical/suboptimal termination,
   // but the reported dual bound is not an optimality certificate.
   readable=native_status!=GRB_NUMERIC && native_status!=GRB_INF_OR_UNBD &&
            native_status!=GRB_SUBOPTIMAL;
   int count;grb(GRBgetintattr(g.model,"SolCount",&count));
   if(count) {
    x.resize(b.get_NArcs());r.resize(x.size());
    grb(GRBgetdblattrarray(g.model,"X",0,x.size(),x.data()));
    grb(GRBgetdblattrarray(g.model,"X",x.size(),r.size(),r.data()));
    for(double &v:r)v*=rate_scale;
    grb(GRBgetdblattr(g.model,"ObjVal",&ub));ub*=objective_scale;
   }
   grb(GRBgetdblattr(g.model,"ObjBound",&lb));
   lb=std::abs(lb)>=GRB_INFINITY/2?std::copysign(INFINITY,lb):lb*objective_scale;
   grb(GRBgetdblattr(g.model,"NodeCount",&nodes));
  }
  if(mode=="sfdcr" && std::ifstream("relaxation.log").peek()==std::char_traits<char>::eof()) {
   // Some current node solvers close a node without emitting a detailed
   // stream. Record the actual solve outcome explicitly in that case.
   std::ofstream summary("relaxation.log",std::ios::app);
   summary<<std::setprecision(17)<<"[solve_summary] detailed_stream_empty=1 status="<<status
          <<" nodes="<<nodes<<" seconds="<<solve<<" LB="<<lb<<" UB="<<ub<<'\n';
  }
  Check c=check(b,x,r);if(!x.empty()) c.rounded_feasible=check(b,x,r,true).feasible;
  std::ofstream solution("solution.csv");solution<<std::setprecision(17)<<"arc,x,r\n";
  for(unsigned a=0;a<x.size();++a)solution<<a<<','<<x[a]<<','<<r[a]<<'\n';
  const double tol=std::max(absolute_gap,relative_gap*std::abs(ub));
  const double validation_tol=1e-6*std::max(1.,std::abs(ub));
  const bool has_solution=!x.empty();
  const bool consistent=readable && !std::isnan(lb) && !std::isnan(ub) &&
   (!has_solution || (c.feasible && c.rounded_feasible && std::abs(c.cost-ub)<=validation_tol && lb<=c.cost+validation_tol));
  const bool closed=consistent && status==Solver::kOK && has_solution && ub-lb<=tol;
  if(sfdcr_log.is_open()) {
   sfdcr_log<<"[finish] status="<<status<<" seconds="<<solve<<" nodes="<<nodes
    <<" LB="<<lb<<" UB="<<ub<<" cost="<<c.cost<<" feasible="<<c.feasible
    <<" rounded_feasible="<<c.rounded_feasible<<" consistent="<<consistent
    <<" closed="<<closed<<std::endl;
  }
  std::cout<<std::setprecision(17)<<"{\"solver\":\""<<mode<<"\",\"status\":"<<status
   <<",\"strategy\":\""<<strategy<<"\",\"routing_model\":\"single_simple_path\",\"native_status\":"<<native_status<<",\"threads\":1,\"lb\":";number(lb);
  std::cout<<",\"ub\":";number(ub);std::cout<<",\"seconds\":"<<solve<<",\"setup_seconds\":"<<setup<<",\"total_seconds\":"<<seconds(total_start)
   <<",\"relative_gap_tolerance\":"<<relative_gap<<",\"absolute_gap_tolerance\":"<<absolute_gap
   <<",\"nodes\":"<<nodes<<",\"cost\":";number(c.cost);std::cout<<",\"delay\":";number(c.delay);
  std::cout<<",\"integrality_violation\":";number(c.integrality);std::cout<<",\"flow_violation\":";number(c.flow);
  std::cout<<",\"link_violation_relative\":";number(c.link);std::cout<<",\"delay_excess\":";number(c.delay_excess);
  std::cout<<",\"feasible\":"<<(c.feasible?"true":"false")<<",\"rounded_feasible\":"<<(c.rounded_feasible?"true":"false")
   <<",\"bound_certified\":"<<(readable?"true":"false")
   <<",\"consistent\":"<<(consistent?"true":"false")<<",\"closed\":"<<(closed?"true":"false")<<"}\n";
  return consistent?0:1;
 } catch(const std::exception &e) {std::cerr<<e.what()<<'\n';return 2;}
}
