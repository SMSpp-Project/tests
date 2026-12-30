/*--------------------------------------------------------------------------*/
/*----------------------- File test_multiflow.cpp --------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * Tester of MultiFlowDCRBlock.
 *
 * Reads a multi-flow Delay-Constrained Routing instance out of a netCDF
 * file, i.e., a set of flows each of which is a SingleFlowDCRBlock, tied by
 * the capacity of the arcs they share, hands it to all the Solver that the
 * BlockSolverConfig registers to it and cross-checks what they answer with
 * SolveAll(). Each Solver is read as the interval [ get_lb() , get_ub() ]
 * that contains the optimum, hence the exact ones, e.g., a :MILPSolver on
 * the formulation that holds all the flows, and the relaxations, e.g., a
 * LagrangianDualSolver that relaxes the shared capacities and solves one
 * SingleFlowDCRBlock per flow, whose bound is at most the optimum, are
 * mixed freely, each being held to what it declares [see @ref solver_eps].
 *
 * The Lagrangian dual of the DCR problem is not tight in general, hence a
 * relaxation that is declared exact on an instance only is by its -E
 * tolerance of that instance; what has to hold on every instance is that the
 * bounds of two Lagrangian Solver that differ only by how they solve the
 * flows are the same, and at most the optimum.
 *
 * \author Donato Meoli \n
 *         Dipartimento di Informatica \n
 *         Universita' di Pisa \n
 *
 * \copyright &copy; by Donato Meoli
 */
/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "common_utils.h"
#include <fstream>
#include <iomanip>
#include <cmath>
#include <chrono>
#include "DCRPrimal.h"

// the SMS++ classes from the C++20 modules if SMSPP_TESTS_IMPORT is defined
// [see SMSpp_TESTS_IMPORT in CMakeLists.txt of the tests], else from the
// headers
#ifdef SMSPP_TESTS_IMPORT
import smspp;
import smspp.singleflowdcrblock;
#else
#include "MultiFlowDCRBlock.h"
#endif

/*--------------------------------------------------------------------------*/
/*-------------------------------- USING -----------------------------------*/
/*--------------------------------------------------------------------------*/

using namespace SMSpp_di_unipi_it;

using c_double = const double;

/*--------------------------------------------------------------------------*/
/*------------------------------ FUNCTIONS ---------------------------------*/
/*--------------------------------------------------------------------------*/
/// no option of its own, the instance being always read from a file

static bool process_specific_arg( int opt )
{
 return( false );
 }

/*--------------------------------------------------------------------------*/
/*-------------------------------- main() ----------------------------------*/
/*--------------------------------------------------------------------------*/

int main( int argc , char ** argv )
{
 std::set_terminate( smspp_terminate );

 docopt_desc = "SMS++ MultiFlowDCRBlock test.\n";

 // one BlockConfig at most, by -B: no -F
 override_short_opt( 'F' );
 process_args( argc , argv , process_specific_arg );
 require_solver_config();

 // the Block, out of the given netCDF file - - - - - - - - - - - - - - - - -

 auto block = dynamic_cast< MultiFlowDCRBlock * >(
                                        Block::deserialize( filename ) );
 if( ! block ) {
  std::cerr << "Error: " << filename
            << " does not contain a MultiFlowDCRBlock" << std::endl;
  exit( 1 );
  }

 // configure it- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

 if( ! bconf_file.empty() )
  b_config_Block( block , Configuration::deserialize( bconf_file ) ,
                  bconf_file );

 auto sconf = Configuration::deserialize( sconf_file );
 s_config_Block( block , sconf , sconf_file );

 // solve it and cross-check what the Solver say - - - - - - - - - - - - - -

 c_double tol = 1e-5;
 SolveRecord record;
 bool ok = SolveAll( block , read_bounds , RefObjective , tol , nullptr,
                     nullptr, nullptr, nullptr, nullptr, nullptr, &record );
 if(std::getenv("MFDCR_RESULT_JSON") && record.rd.size()==1) {
  const auto & result=record.rd.front();
  bool feasible=false;
  bool strictly_feasible=false,primal_polished=false;
  double validated_ub=std::numeric_limits<double>::infinity(),validation_seconds=0;
  double coupling_violation=0;
  const bool has_solution=block->get_registered_solvers().front()->has_var_solution();
  if(has_solution) {
   block->get_registered_solvers().front()->get_var_solution();
   SimpleConfiguration<double> feasibility_tolerance(1e-8);
   // Block's default check does not forward the father's tolerance to
   // children. Check coupling rows and each physical flow explicitly.
   feasible=true;
   block->for_each_constraint_group([&](const BaseGroup & group) {
    group.for_each_as<FRowConstraint>([&](FRowConstraint & row) {
     const auto status=row.compute();const double violation=row.rel_viol();
     coupling_violation=std::max(coupling_violation,violation);
     if(status<=FRowConstraint::kUnEval || status>FRowConstraint::kOK ||
        !std::isfinite(violation) || violation>1e-8) {feasible=false;std::cerr<<"coupling violation="<<violation<<"\n";}
    });
   });
   for(auto child:block->get_nested_Blocks())
    if(!child->is_feasible(false,&feasibility_tolerance)) {
     feasible=false;
     if(auto flow=dynamic_cast<SingleFlowDCRBlock *>(child)) {
      SingleFlowDCRBlock::Vec_double x(flow->get_NArcs()),r(x.size());flow->get_x(x.begin());flow->get_r(r.begin());
      long double delay=0,minimum=std::numeric_limits<long double>::infinity(),fraction=0;
      const auto & ld=flow->get_LinkDelays();const auto & nd=flow->get_NodeDelays();
      std::ofstream rates("invalid-flow-"+std::to_string(block->get_nested_Block_index(child))+".csv");
      rates<<std::setprecision(17)<<"arc,x,r\n";
      for(unsigned a=0;a<x.size();++a) {
       rates<<a<<','<<x[a]<<','<<r[a]<<'\n';fraction=std::max(fraction,std::abs((long double)x[a]-std::round(x[a])));
       if(x[a]<=1e-6)continue;
       minimum=std::min(minimum,(long double)r[a]);
       if(r[a]>0)delay+=x[a]*(flow->get_MTU()/flow->get_U(a)+(ld.empty()?0:ld[a])+(nd.empty()?0:nd[flow->get_SN(a)-1]))+flow->get_MTU()*x[a]*x[a]/r[a];
       else delay=std::numeric_limits<long double>::infinity();
      }
      if(minimum>0)delay+=flow->get_FlowBurst()/minimum;
      const auto deadline=flow->get_FlowDeadline();
      std::cerr<<std::setprecision(17)<<"flow="<<block->get_nested_Block_index(child)<<" delay="<<double(delay)<<" deadline="<<deadline
       <<" excess="<<double(delay-deadline)<<" relative="<<double((delay-deadline)/std::max(1.0,deadline))<<" integrality="<<double(fraction)<<"\n";
      std::cerr<<"flow violation: balance="<<flow->flow_feasible(1e-8)<<" bounds="<<flow->bound_feasible(1e-8)
               <<" links="<<flow->link_feasible(1e-8)<<" delay="<<flow->delay_feasible(1e-8)<<"\n";
     }
    }
   const auto validation_start=std::chrono::steady_clock::now();
   std::vector<SingleFlowDCRBlock *> flows;DCRPrimal::Point point;
   for(auto child:block->get_nested_Blocks())if(auto flow=dynamic_cast<SingleFlowDCRBlock *>(child)){
    flows.push_back(flow);point.x.emplace_back(flow->get_NArcs());point.r.emplace_back(flow->get_NArcs());
    flow->get_x(point.x.back().begin());flow->get_r(point.r.back().begin());
   }
   strictly_feasible=DCRPrimal::check(flows,&block->get_U(),point);
   if(!strictly_feasible && feasible){strictly_feasible=DCRPrimal::polish(flows,&block->get_U(),point);primal_polished=strictly_feasible;}
   if(strictly_feasible){
    validated_ub=std::nextafter(double(DCRPrimal::cost(flows,point)),INFINITY);
    std::ofstream strict("strict-solution.csv");strict<<std::setprecision(17)<<"commodity,arc,x,r\n";
    for(unsigned k=0;k<flows.size();++k)for(unsigned a=0;a<point.x[k].size();++a)if(point.x[k][a]!=0||point.r[k][a]!=0)
     strict<<k<<','<<a<<','<<point.x[k][a]<<','<<point.r[k][a]<<'\n';
   }
   validation_seconds=std::chrono::duration<double>(std::chrono::steady_clock::now()-validation_start).count();
   ok=ok && feasible;
   // Sparse physical point, including near-zero residual rates. This permits
   // auditing a small bound discrepancy against the actual capacity slack.
   std::ofstream solution("solution.csv");
   solution<<std::setprecision(17)<<"commodity,arc,x,r\n";
   for(auto child:block->get_nested_Blocks())
    if(auto flow=dynamic_cast<SingleFlowDCRBlock *>(child)) {
     SingleFlowDCRBlock::Vec_double x(flow->get_NArcs()),r(x.size());
     flow->get_x(x.begin());flow->get_r(r.begin());
     for(unsigned a=0;a<x.size();++a)if(x[a]!=0 || r[a]!=0)
      solution<<block->get_nested_Block_index(child)<<','<<a<<','<<x[a]<<','<<r[a]<<'\n';
    }
  }
  const bool closed=ok && (record.status[0]==Solver::kInfeasible ||
   (record.status[0]==Solver::kOK && strictly_feasible && std::isfinite(validated_ub) &&
    std::abs(validated_ub-result.lb)<=1e-6*std::max(1.0,std::abs(validated_ub))));
  std::ofstream out("solve-result.json");out<<std::setprecision(17);
  out<<"{\"commodities\":"<<block->get_number_nested_Blocks()<<",\"status\":"<<record.status[0]<<",\"closed\":"<<(closed?"true":"false")
     <<",\"tester_passed\":"<<(ok?"true":"false")<<",\"has_solution\":"<<(has_solution?"true":"false")
     <<",\"physical_feasible\":"<<(feasible?"true":"false")
     <<",\"strictly_feasible\":"<<(strictly_feasible?"true":"false")
     <<",\"primal_polished\":"<<(primal_polished?"true":"false")
     <<",\"validation_seconds\":"<<validation_seconds
     <<",\"coupling_violation_relative\":"<<coupling_violation
     <<",\"seconds\":"<<record.times[0]<<",\"lb\":";
  if(std::isfinite(result.lb))out<<result.lb;else out<<"null";
  out<<",\"native_ub\":";if(std::isfinite(result.ub))out<<result.ub;else out<<"null";
  out<<",\"ub\":";if(std::isfinite(validated_ub))out<<validated_ub;else out<<"null";
  out<<",\"time_limited\":"<<(record.status[0]==Solver::kStopTime?"true":"false")<<"}\n";
 }

 // clean up- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

 s_config_Block( block , sconf );  // sconf has been clear()-ed before
 delete( sconf );
 delete( block );

 return( ok ? 0 : 1 );

 }  // end( main )

/*--------------------------------------------------------------------------*/
/*--------------------- End File test_multiflow.cpp ------------------------*/
/*--------------------------------------------------------------------------*/
