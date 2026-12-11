/*--------------------------------------------------------------------------*/
/*------------------- File SFDCRBRelaxationSolver.cpp ----------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * Implementation of the SFDCRBRelaxationSolver class, the RelaxationSolver
 * of a SingleFlowDCRBlock that solves the nodes by means of
 * SingleFlowDCRBendersSolver and branches on the arcs.
 *
 * \author Antonio Frangioni \n
 *         Dipartimento di Informatica \n
 *         Universita' di Pisa \n
 *
 * \author Filippo Magi \n
 *         Dipartimento di Informatica \n
 *         Universita' di Pisa \n
 *
 * \copyright &copy; by Antonio Frangioni, Filippo Magi
 */
/*--------------------------------------------------------------------------*/
/*---------------------------- IMPLEMENTATION ------------------------------*/
/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "SFDCRBRelaxationSolver.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <queue>

/*--------------------------------------------------------------------------*/
/*-------------------------------- USING -----------------------------------*/
/*--------------------------------------------------------------------------*/

using namespace SMSpp_di_unipi_it;

/*--------------------------------------------------------------------------*/
/*----------------------------- STATIC MEMBERS -----------------------------*/
/*--------------------------------------------------------------------------*/

// register SFDCRBRelaxationSolver to the Solver factory

SMSpp_insert_in_factory_cpp_0( SFDCRBRelaxationSolver );

/*--------------------------------------------------------------------------*/
/*--------------------------- AUXILIARY CLASSES ----------------------------*/
/*--------------------------------------------------------------------------*/

namespace {

// Solver-local x_a=1/release change. Unlike reopening an arc, this is checked
// on every primal candidate and in the fully fixed routing subproblem.
class RoutingRequirement : public Change {
public:
 RoutingRequirement( Block::Index arc, bool required ) : arc(arc), required(required) {}
 Block::Index arc;
 bool required;
 Change * apply( Block *, bool = false, ModParam = eNoBlck,
                ModParam = eNoBlck ) override {
  throw std::logic_error("RoutingRequirement needs SFDCRBRelaxationSolver");
 }
 void deserialize( const netCDF::NcGroup & ) override {
  throw std::logic_error("RoutingRequirement is an in-memory tree change");
 }
 const std::string & private_name() const override {
  static const std::string name="RoutingRequirement"; return name;
 }
};

using ProfileClock = std::chrono::steady_clock;

double profile_seconds( ProfileClock::time_point start )
{
 return( std::chrono::duration< double >( ProfileClock::now() - start ).count() );
}

}  // end( anonymous namespace )

/*--------------------------------------------------------------------------*/
/*---------------------- METHODS OF SFDCRBRelaxationSolver -----------------*/
/*--------------------------------------------------------------------------*/

void SFDCRBRelaxationSolver::set_par( idx_type par, int value )
{
 if( par >= intRefineSplits && par < intLastRABaX ) {
  if( value < 0 || (par == intRoutingFallback && value > 1) )
   throw std::invalid_argument("invalid RABaX refinement/fallback parameter");
  if( par == intRefineSplits ) f_refine_splits = value;
  if( par == intRefineStall ) f_refine_stall = value;
  if( par == intRoutingFallback ) f_routing_fallback = value;
 } else SingleFlowDCRBendersSolver::set_par(par,value);
}
int SFDCRBRelaxationSolver::get_int_par( idx_type par ) const {
 if( par == intRefineSplits ) return f_refine_splits;
 if( par == intRefineStall ) return f_refine_stall;
 if( par == intRoutingFallback ) return f_routing_fallback;
 return SingleFlowDCRBendersSolver::get_int_par(par);
}
int SFDCRBRelaxationSolver::get_dflt_int_par( idx_type par ) const {
 if( par == intRefineSplits ) return 200;
 if( par == intRefineStall ) return 16;
 if( par == intRoutingFallback ) return 1;
 return SingleFlowDCRBendersSolver::get_dflt_int_par(par);
}
Solver::idx_type SFDCRBRelaxationSolver::int_par_str2idx(const std::string & name) const {
 for( idx_type p = intRefineSplits; p < intLastRABaX; ++p )
  if( name == int_par_idx2str(p) ) return p;
 return SingleFlowDCRBendersSolver::int_par_str2idx(name);
}
const std::string & SFDCRBRelaxationSolver::int_par_idx2str(idx_type par) const {
 static const std::string names[] = {"intRefineSplits", "intRefineStall", "intRoutingFallback"};
 if( par >= intRefineSplits && par < intLastRABaX ) return names[par-intRefineSplits];
 return SingleFlowDCRBendersSolver::int_par_idx2str(par);
}

void SFDCRBRelaxationSolver::set_Block( Block * block )
{
 if( block && ( ! dynamic_cast< SingleFlowDCRBlock * >( block ) ) )
  throw( std::invalid_argument( "SFDCRBRelaxationSolver::set_Block: block "
                                "must be a SingleFlowDCRBlock" ) );

 invalidate_solution_cache();
 f_instance_fresh = false;
 v_required.clear();
 f_terminal = false;
 v_closed.clear();  // before the base loads the instance [see arc_closed()]
 f_infeasible = false;
 f_cert = - SMSpp_di_unipi_it::Inf< OFValue >();
 f_zstar = 0;
 f_za = 0;
 f_bound_only = true;
 v_branch_plus.clear();
 v_branch_minus.clear();

 SingleFlowDCRBendersSolver::set_Block( block );

 if( block ) {
  const auto n = static_cast< SingleFlowDCRBlock * >( block )->get_NArcs();
  v_closed.assign( n, false );
  v_required.assign( n, false );
 }

 }  // end( SFDCRBRelaxationSolver::set_Block )

/*--------------------------------------------------------------------------*/

void SFDCRBRelaxationSolver::set_par( idx_type par , double value )
{
 if( par == dblRefineTime ) {
  if( ! std::isfinite(value) || value < 0 )
   throw std::invalid_argument("dblRefineTime must be finite and nonnegative");
  f_refine_time = value;
 }
 else if( par == dblRelAcc || par == dblAbsAcc ) {
  if(std::isnan(value) || value<0 || (par==dblRelAcc && !std::isfinite(value)))
   throw std::invalid_argument("invalid RABaX gap tolerance");
  if(par==dblRelAcc) f_RelAcc=value;
  else f_AbsAcc=std::isinf(value) ? 0 : value;
 }
 else if( par == dblUpCutOff )
  f_UpCutOff = value;
 else
  SingleFlowDCRBendersSolver::set_par( par , value );

 }  // end( SFDCRBRelaxationSolver::set_par( double ) )

/*--------------------------------------------------------------------------*/

double SFDCRBRelaxationSolver::get_dbl_par( idx_type par ) const
{
 if( par == dblRefineTime ) return f_refine_time;
 if( par == dblRelAcc )
  return( f_RelAcc );
 else if (par == dblAbsAcc)
  return( f_AbsAcc );
 else if( par == dblUpCutOff )
  return( f_UpCutOff );
 return( SingleFlowDCRBendersSolver::get_dbl_par( par ) );

 }  // end( SFDCRBRelaxationSolver::get_dbl_par )

/*--------------------------------------------------------------------------*/

void SFDCRBRelaxationSolver::load_BenBound()
{
 f_terminal = false;
 invalidate_solution_cache();
 f_bound_only = true;
 f_cert=-SMSpp_di_unipi_it::Inf<OFValue>();
 if(f_Block) {
  const auto n=static_cast<SingleFlowDCRBlock *>(f_Block)->get_NArcs();
  v_closed.resize(n,false);v_required.resize(n,false);
 }
 SingleFlowDCRBendersSolver::load_BenBound();
 f_bound_dirty.store(false,std::memory_order_relaxed);
}

void SFDCRBRelaxationSolver::add_Modification( sp_Mod & mod )
{
 SingleFlowDCRBendersSolver::add_Modification( mod );
 f_bound_dirty.store(true,std::memory_order_relaxed);
 // Partition data are touched only by compute, not by notifications.
 invalidate_solution_cache();
}

SingleFlowDCRBendersSolver::SolSource
SFDCRBRelaxationSolver::pick_solution_source( double feps )
{
 if(!f_Block || v_links.size()!=static_cast<SingleFlowDCRBlock *>(f_Block)->get_NArcs())
  return SolSource::None;
 const auto revision = f_solution_revision.load( std::memory_order_relaxed );
 if( revision == f_cached_revision && feps == f_solution_feps ) {
  if( f_log )
   ++f_profile.solution_cache_hits;
  return( f_solution_source );
  }
 if( f_log )
  ++f_profile.solution_checks;
 SolSource source = SolSource::None;
 if( f_terminal ) {
  if( std::isfinite(f_terminal_cost) && solution_is_feasible(false,feps) &&
      solution_matches_node(false) ) source = SolSource::Primary;
 } else if( ! f_bound_only && BenBound::getStat() == BenBound::OK ) {
  const bool primary = solution_is_feasible(false,feps) && solution_matches_node(false);
  const bool heuristic = solution_is_feasible(true,feps) && solution_matches_node(true);
  if( primary ) source = SolSource::Primary;
  if( heuristic && (!primary || cost_of(true) < cost_of(false)) ) source = SolSource::Heuristic;
 }
 f_solution_source = source;
 f_solution_cost = source == SolSource::None ? 0 :
  cost_of( source == SolSource::Heuristic );
 f_solution_feps = feps;
 f_cached_revision = revision;
 return( source );
}

Solver::OFValue SFDCRBRelaxationSolver::get_var_value()
{
 const auto source = pick_solution_source();
 // Preserve the base accessor's raw-primary-cost behavior with no candidate.
 return( source == SolSource::None ? cost_of( false ) : f_solution_cost );
}

/*--------------------------------------------------------------------------*/

int SFDCRBRelaxationSolver::compute( bool changedvars )
{
 // Hints can make the outer search much more expensive even at the root.
 // Suspend them for this compute, restoring the configured option on every
 // return path (and on exceptions), without changing the base solver.
 struct RestoreWarmLambda {
  BenBound & solver;
  bool enabled;
  ~RestoreWarmLambda() { solver.setWarmLambda( enabled ); }
 } restore_warm{ *this , get_int_par( intWarmLambda ) != 0 };
 BenBound::setWarmLambda( false );

 const bool partition_valid = f_partition_revision ==
  f_solution_revision.load(std::memory_order_relaxed);
 invalidate_solution_cache();
 const auto start = f_log ? ProfileClock::now() : ProfileClock::time_point{};
 ++f_compute_id;
 f_profile = {};
 double setup_seconds = 0 , benbound_seconds = 0 , prepare_seconds = 0;
 OFValue lb_before = - SMSpp_di_unipi_it::Inf< OFValue >();
 OFValue ub_before = SMSpp_di_unipi_it::Inf< OFValue >();
 bool results_available = false;
 auto finish = [ & ]( int status , const char * reason ) {
  f_partition_revision = f_solution_revision.load(std::memory_order_relaxed);
  if( f_log ) {
   const double total = profile_seconds( start );
   const double prepare_other = std::max( 0.0 , prepare_seconds -
    f_profile.probe_seconds - f_profile.refine_seconds );
   f_log->precision( 12 );
   *f_log << "[node_profile] solver=" << this << " run=" << f_compute_id
    << " status=" << status << " reason=" << reason
    << " warm_lambda=0 refine_enabled=1"
    << " total_s=" << total << " setup_s=" << setup_seconds
    << " benbound_s=" << benbound_seconds
    << " probes_s=" << f_profile.probe_seconds
    << " refine_s=" << f_profile.refine_seconds
    << " prepare_other_s=" << prepare_other
    << " other_s=" << std::max( 0.0 , total - setup_seconds -
                                   benbound_seconds - prepare_seconds )
    << " probes=" << f_profile.probes
    << " cache_hits=" << f_profile.cache_hits
    << " solution_checks=" << f_profile.solution_checks
    << " solution_cache_hits=" << f_profile.solution_cache_hits
    << " refine_calls=" << f_profile.refine_calls
    << " interval_solves=" << f_profile.interval_solves
    << " refine_splits=" << f_profile.refine_splits
    << " benIt=" << ( results_available ? BenBound::getNumIterationBender() : 0 )
    << " cuts=" << ( results_available ? BenBound::getNumGeneratedCuts() : 0 )
    << " lagIt=" << ( results_available ? BenBound::getNumIterationLagr() : 0 )
    << " LB_before=" << lb_before
    << " LB=" << ( ( results_available || ! v_bound_intervals.empty() ) ? get_lb() :
       ( status == kInfeasible ? SMSpp_di_unipi_it::Inf< OFValue >() : lb_before ) )
    << " UB=" << ub_before << " cutoff=" << f_UpCutOff
    << " master_rmin=" << ( results_available ? branch_result().rmin : 0 )
    << " paths_available=" << ( results_available && branch_result().available )
    << " paths_equal=" << ( results_available && branch_result().available &&
                              branch_result().plus == branch_result().minus )
    << " dual_converged=" << ( results_available && branch_result().dual_converged )
    << " pair_ready=" << ( results_available &&
       ! v_branch_plus.empty() && ! v_branch_minus.empty() )
    << '\n';
   }
  return( status );
  };

 if( ! f_Block )
  return( finish( kError , "no_block" ) );

 f_cert = - SMSpp_di_unipi_it::Inf< OFValue >();
 f_zstar = 0;
 f_za = 0;
 f_bound_only = true;
 v_branch_plus.clear();
 v_branch_minus.clear();

 const bool owned = f_Block->is_owned_by( f_id );
 if( ( ! owned ) && ( ! f_Block->read_lock() ) )
  return( finish( kBlockLocked , "block_locked" ) );

 // a flow needs a source and a sink [see load_BenBound()]
 auto DCRB = static_cast< SingleFlowDCRBlock * >( f_Block );
 bool source = false;
 bool sink = false;
 for( Index i = 0 ; i < DCRB->get_NNodes() ; ++i ) {
  source |= ( DCRB->get_B( i ) < 0 );
  sink |= ( DCRB->get_B( i ) > 0 );
  }
 const bool routable = source && sink;

 // Reuse a load made by set_Block() or modification processing. A solved
 // instance must be loaded again; apply() also invalidates it on arc changes.
 if( routable ) {
  if( ! partition_valid ) v_bound_intervals.clear();
  process_outstanding_Modification();
  if( ! f_instance_fresh )
   load_BenBound();
  f_infeasible = ! sink_reachable();
  }

 if( ! owned )
  f_Block->read_unlock();

 if( f_log )
  setup_seconds = profile_seconds( start );

 if( ! routable )
  return( finish( kError , "no_source_or_sink" ) );

 if( f_log )
 {
   f_log->precision( 17 );
   *f_log << "[compute] solver=" << this << " run=" << f_compute_id
            << " rho=" << f_flow.rate << " burst=" << f_flow.burst
            << " deadline=" << f_flow.deadline << " infeasible="
            << f_infeasible << std::endl;
 }

 for( Index a = 0; a < v_required.size(); ++a )
  if( v_required[a] && arc_closed(a) ) f_infeasible = true;

 if( f_infeasible )    // no path left: nothing to solve
  return( finish( kInfeasible , "unreachable" ) );

 if( routing_fixed() ) {
  const int status = solve_fixed_routing();
  return finish(status, "fixed_routing_rates");
 }
 f_terminal = false;

 // Screen children against the incumbent before the full Benders solve.
 // This uses only the freshly loaded graph and independent valid bounds;
 // no primal solution or status from a previous node is consulted.
 if( std::isfinite( f_UpCutOff ) &&
     std::any_of( v_closed.begin() , v_closed.end() , []( bool x ) { return x; } ) ) {
  const auto screen_start = f_log ? ProfileClock::now() : ProfileClock::time_point{};
  refine_lb( true );
  if( f_log )
   prepare_seconds += profile_seconds( screen_start );
  if( get_lb() >= f_UpCutOff )
   return( finish( kCutOff , "cutoff_before_benbound" ) );
  }

 const auto ben_start = ProfileClock::now();
 const int rc = SingleFlowDCRBendersSolver::compute( changedvars );
 f_bound_only = false;
 // The base diagnostics can query the solution before this flag changes.
 // Discard a cached "no candidate" obtained while only bounds were exposed.
 invalidate_solution_cache();
 const double ben_elapsed = profile_seconds( ben_start );
 if( f_log )
  benbound_seconds = ben_elapsed;
 if( rc != kOK )
  return( finish( rc , "base_status" ) );

 switch( BenBound::getStat() ) {
  case( BenBound::OK ):
   break;
  case( BenBound::Infeasible ):
   return( finish( kInfeasible , "benbound_infeasible" ) );
  default:
   return( finish( kError , "benbound_error" ) );
  }

 results_available = true;
 // Initialize an independently valid covering certificate even when the
 // master claims an already closed gap. Zero splits performs one solve.
 refine_lb(true,0);
 lb_before = get_lb();
 if( f_log )
  ub_before = get_ub();

 // Loose oracle feasibility can otherwise put a candidate below a valid
 // dual bound. Restore exact rate feasibility before comparing certificates.
 polish_solution();
 ub_before=get_ub();
 const auto consistent = [&]() {
  const auto lb = get_lb(), ub = get_ub();
  if( std::isnan(lb) || std::isnan(ub) ) return false;
  const double tol = std::max(f_AbsAcc,
   f_RelAcc * std::max(OFValue(1), std::abs(ub)));
  return !std::isfinite(ub) || lb <= ub + tol;
 };
 if( ! consistent() ) return finish(kError, "contradictory_bounds");

 // Once the node cannot beat the driver's incumbent, neither a branching
 // pair nor closure against the local UB is needed. Retain the actual LB.
 if( std::isfinite( f_UpCutOff ) && ( get_lb() >= f_UpCutOff ) )
  return( finish( kCutOff , "cutoff_after_benbound" ) );

 OFValue ub = f_log ? ub_before : get_ub();
 ub_before = ub;
 OFValue tol = std::max( f_AbsAcc ,
  f_RelAcc * std::max( OFValue( 1 ) , std::abs( ub ) ) );

 // Prepare the final master pair before the driver's branching decision.
 // The master evaluation can improve the bound or verified primal cost.
 // Coincident paths alone do not close an open global gap.
 if( ! std::isfinite( ub ) || ( ub - get_lb() > tol ) ) {
  const auto prepare_start = f_log ? ProfileClock::now() : ProfileClock::time_point{};
  prepare_branch();
  if( f_log )
   prepare_seconds += profile_seconds( prepare_start );
  }

 polish_solution();
 ub = get_ub();
 ub_before = ub;
 tol = std::max( f_AbsAcc ,
  f_RelAcc * std::max( OFValue( 1 ) , std::abs( ub ) ) );

 // Keep the actual calculated lower bound, even at numerical closure.
 if( ! consistent() ) return finish(kError, "contradictory_bounds");

 if( std::isfinite( f_UpCutOff ) && ( get_lb() >= f_UpCutOff ) )
  return( finish( kCutOff , "cutoff_after_gap_check" ) );

 if( ( ! std::isfinite( ub ) || ( ub - get_lb() > tol ) ) &&
     ( v_branch_plus.empty() || v_branch_minus.empty() ) &&
     ! f_routing_fallback )
  return( finish( kStopIter , "master_unresolved_no_distinct_paths" ) );

 return( finish( kOK , std::isfinite( ub ) && ( ub - get_lb() <= tol ) ?
                 "gap_closed" : "gap_open" ) );

 }  // end( SFDCRBRelaxationSolver::compute )

/*--------------------------------------------------------------------------*/

Solver::OFValue SFDCRBRelaxationSolver::get_lb( void )
{
 if(f_bound_dirty.load(std::memory_order_relaxed))
  return -SMSpp_di_unipi_it::Inf<OFValue>();
 if( f_infeasible || ( ! f_bound_only &&
                       BenBound::getStat() == BenBound::Infeasible ) )
  return( SMSpp_di_unipi_it::Inf< OFValue >() );
 if( f_terminal || f_bound_only || BenBound::getStat() != BenBound::OK )
  return( f_cert );
 // BenBound's piecewise master can overestimate on real exported inputs.
 // Publish only the independently covering interval certificate.
 return( f_cert );

 }  // end( SFDCRBRelaxationSolver::get_lb )

/*--------------------------------------------------------------------------*/

void SFDCRBRelaxationSolver::prepare_branch()
{
 prepare_branch_result();
 invalidate_solution_cache();
 const OFValue ub = get_ub();
 const OFValue tol = std::max( f_AbsAcc ,
  f_RelAcc * std::max( OFValue( 1 ) , std::abs( ub ) ) );
 if( ( std::isfinite( f_UpCutOff ) && get_lb() >= f_UpCutOff ) ||
     ( std::isfinite( ub ) && ub - get_lb() <= tol ) )
  return;

 const auto & result = branch_result();
 if( result.available ) {
  ++f_profile.cache_hits;
  const bool equal = result.plus == result.minus;
  if( f_log )
   *f_log << "[prepare_branch] solver=" << this << " run=" << f_compute_id
          << " source=benbound_master rmin=" << result.rmin
          << " value=" << result.value << " equal=" << equal
          << " local_converged=" << result.local_converged
          << " dual_converged=" << result.dual_converged << '\n';
  if( ! equal ) {
   v_branch_plus = result.plus;
   v_branch_minus = result.minus;
   return;
   }
  }

 // Refine only while no pair is ready. Each new weakest-interval endpoint
 // is checked with the original flow, and the first distinct pair stops it.
 refine_lb();
}

/*--------------------------------------------------------------------------*/

std::vector< Change * > SFDCRBRelaxationSolver::branch( void )
{
 if( f_log ) {
  f_log->precision( 17 );
  *f_log << "[branch] solver=" << this << " run=" << f_compute_id
         << " stat=" << BenBound::getStat()
         << " r*=" << branch_result().rmin
         << " primal_rmin=" << BenBound::getr_min()
         << " za=" << f_za << " zstar=" << f_zstar
         << " LB=" << get_lb() << " UB=" << get_ub()
         << " heur=" << BenBound::getHeurVal()
         << " approx=" << BenBound::getApproxVal()
         << " objval=" << BenBound::getObjVal()
         << " benIt=" << BenBound::getNumIterationBender()
         << " narcs=" << v_links.size() << std::endl
         << "[true] has=" << has_true_var_solution()
         << " tub=" << get_true_ub() << " tlb=" << get_true_lb()
         << std::endl;
  }

 if( f_infeasible || ( BenBound::getStat() != BenBound::OK ) )
  throw( std::logic_error( "SFDCRBRelaxationSolver::branch: the node has "
                           "no relaxation" ) );

 const auto & Pp = v_branch_plus;
 const auto & Pm = v_branch_minus;
 if( Pp.empty() || Pm.empty() || ! acyclic() ||
     std::any_of(v_required.begin(),v_required.end(),[](bool x){return x;}) ) {
  if( ! f_routing_fallback )
   throw std::logic_error("routing fallback disabled");
  std::vector<Index> order;
  for(int a:Pm) if(std::find(Pp.begin(),Pp.end(),a)==Pp.end()) order.push_back(a);
  for(int a:Pp) order.push_back(a);
  SingleFlowDCRBlock::Vec_double X,R;
  if(has_var_solution()) {
   get_solution_vectors(X,R,pick_solution_source()==SolSource::Heuristic);
   for(Index a=0;a<X.size();++a) if(X[a]>0) order.push_back(a);
  }
  for(Index a=0;a<v_links.size();++a) order.push_back(a);
  for( Index a : order )
   if( ! arc_closed(a) && ! v_required[a] ) {
    if( f_log ) *f_log << "[branch] binary arc=" << a << " x=0 / x=1\n";
    return {new SingleFlowDCRBlockChange(SingleFlowDCRBlockChange::eCloseArc,a),
            new RoutingRequirement(a,true)};
   }
  throw std::logic_error("terminal routing has unresolved rate gap");
 }

 // the arcs of the two paths after their common prefix leave the same node
 std::size_t k = 0;
 while( ( k < Pp.size() ) && ( k < Pm.size() ) && ( Pp[ k ] == Pm[ k ] ) )
  ++k;
 if( ( k >= Pp.size() ) || ( k >= Pm.size() ) )
  throw( std::logic_error( "SFDCRBRelaxationSolver::branch: one path is a "
                           "prefix of the other" ) );

 if( f_log )
  *f_log << "[branch] close arc " << Pm[ k ] << " (path not meeting the "
         << "deadline) / arc " << Pp[ k ] << " (path meeting it), common "
         << "prefix " << k << " arcs" << std::endl;

 // the child that keeps the path meeting the deadline comes first
 return( std::vector< Change * >{
          new SingleFlowDCRBlockChange( SingleFlowDCRBlockChange::eCloseArc ,
                                        Index( Pm[ k ] ) ) ,
          new SingleFlowDCRBlockChange( SingleFlowDCRBlockChange::eCloseArc ,
                                        Index( Pp[ k ] ) ) } );

 }  // end( SFDCRBRelaxationSolver::branch )
/*--------------------------------------------------------------------------*/

Change * SFDCRBRelaxationSolver::apply( Change * chg , bool doUndo )
{
 if( auto req = dynamic_cast< RoutingRequirement * >(chg) ) {
  if( req->arc >= v_required.size() ) throw std::invalid_argument("invalid required arc");
  Change * undo = doUndo ? new RoutingRequirement(req->arc,v_required[req->arc]) : nullptr;
  v_required[req->arc] = req->required;
  f_terminal = false;
  f_bound_only = true;
  f_cert = - SMSpp_di_unipi_it::Inf< OFValue >();
  v_bound_intervals.clear();
  invalidate_solution_cache();
  return undo;
 }
 auto dchg = dynamic_cast< SingleFlowDCRBlockChange * >( chg );
 if( ! dchg )  // anything else is for the Block
  return( chg->apply( f_Block , doUndo ) );

 const auto a = dchg->arc();
 if( a >= v_closed.size() )
  throw( std::invalid_argument( "SFDCRBRelaxationSolver::apply: invalid "
                                "arc " + std::to_string( a ) ) );

 Change * undo = nullptr;
 if( doUndo )
  undo = new SingleFlowDCRBlockChange( v_closed[ a ] ?
                                       SingleFlowDCRBlockChange::eCloseArc :
                                       SingleFlowDCRBlockChange::eOpenArc ,
                                       a );

 v_closed[ a ] = ( dchg->type() == SingleFlowDCRBlockChange::eCloseArc );
 f_terminal = false;
 v_bound_intervals.clear();
 f_instance_fresh = false;
 f_bound_only = true;
 f_cert = - SMSpp_di_unipi_it::Inf< OFValue >();
 invalidate_solution_cache();

 return( undo );

 }  // end( SFDCRBRelaxationSolver::apply )

/*--------------------------------------------------------------------------*/

bool SFDCRBRelaxationSolver::arc_closed( Index i )
{
 if( ( i < v_closed.size() ) && v_closed[ i ] )
  return( true );
 auto DCRB = static_cast< SingleFlowDCRBlock * >( f_Block );
 return( DCRB->is_closed( i ) || DCRB->is_deleted( i ) );

 }  // end( SFDCRBRelaxationSolver::arc_closed )

/*--------------------------------------------------------------------------*/

void SFDCRBRelaxationSolver::polish_solution()
{
 const bool previous=f_terminal && std::isfinite(f_terminal_cost);
 auto old_x=f_terminal_x, old_r=f_terminal_r;
 const double old_cost=f_terminal_cost;
 f_terminal=false;
 invalidate_solution_cache();
 if(has_var_solution()) {
  SingleFlowDCRBlock::Vec_double X,R;
  get_solution_vectors(X,R,pick_solution_source()==SolSource::Heuristic);
  auto required=v_required;
  const auto global_cert=f_cert;
  const bool infeasible=f_infeasible;
  for(Index a=0;a<X.size();++a) v_required[a]=X[a]>0;
  f_cert=-SMSpp_di_unipi_it::Inf<OFValue>();
  solve_fixed_routing();
  v_required=std::move(required);
  f_cert=global_cert;
  f_infeasible=infeasible;
  if(!std::isfinite(f_terminal_cost)) f_terminal=false;
 }
 if(previous && (!f_terminal || old_cost<f_terminal_cost)) {
  f_terminal=true;f_terminal_cost=old_cost;
  f_terminal_x=std::move(old_x);f_terminal_r=std::move(old_r);
 }
 invalidate_solution_cache();
}

bool SFDCRBRelaxationSolver::solution_matches_node( bool heuristic )
{
 SingleFlowDCRBlock::Vec_double X,R;
 get_solution_vectors(X,R,heuristic);
 for( Index a=0; a<X.size(); ++a )
  if( (arc_closed(a) && X[a]!=0) || (v_required[a] && X[a]!=1) ) return false;
 return true;
}

void SFDCRBRelaxationSolver::get_solution_vectors(
 SingleFlowDCRBlock::Vec_double & X, SingleFlowDCRBlock::Vec_double & R,
 bool heuristic )
{
 if( f_terminal ) { X=f_terminal_x; R=f_terminal_r; }
 else SingleFlowDCRBendersSolver::get_solution_vectors(X,R,heuristic);
}

bool SFDCRBRelaxationSolver::routing_fixed()
{
 for( Index a=0; a<v_links.size(); ++a )
  if( !arc_closed(a) && !v_required[a] ) return false;
 return true;
}

bool SFDCRBRelaxationSolver::acyclic()
{
 std::vector<int> indegree(v_nodes.size(),0);
 for( Index a=0; a<v_links.size(); ++a )
  if( !arc_closed(a) ) ++indegree[v_links[a].endnode];
 std::queue<int> q;
 for( int v=0; v<int(indegree.size()); ++v ) if(!indegree[v]) q.push(v);
 std::size_t count=0;
 while(!q.empty()) {
  int v=q.front(); q.pop(); ++count;
  for( Index a=0; a<v_links.size(); ++a )
   if(!arc_closed(a) && v_links[a].startnode==v && !--indegree[v_links[a].endnode])
    q.push(v_links[a].endnode);
 }
 return count==v_nodes.size();
}

// Fixed binary routing leaves a convex rate problem, including any cycles:
// min sum C_i r_i + p_i, sum MTU/r_i + burst/t <= available delay,
// rho <= t <= min U_i, t <= r_i <= U_i. The scalar delay multiplier
// separates the rates; the remaining convex scalar t is solved by bisection.
// A supporting tangent bounds its minimum even before convergence, so the
// dual value is a lower bound, never the value of an approximate minimizer.
int SFDCRBRelaxationSolver::solve_fixed_routing()
{
 auto blk=static_cast<SingleFlowDCRBlock *>(f_Block);
 const double inf=SMSpp_di_unipi_it::Inf<double>();
 f_terminal=true;
 f_terminal_cost=inf;
 f_terminal_x.assign(v_links.size(),0);
 f_terminal_r.assign(v_links.size(),0);
 std::vector<Index> used;
 double fixed=0, overhead=0, U=inf;
 const double mtu=blk->get_MTU(), burst=f_flow.burst;
 for(Index a=0; a<v_links.size(); ++a) if(v_required[a]) {
  f_terminal_x[a]=1;
  used.push_back(a);
  U=std::min(U,double(v_links[a].capacity));
  overhead+=mtu/v_links[a].speed + v_links[a].delay +
            v_nodes[v_links[a].startnode].delay;
  fixed+=blk->get_x_obj_coeff(a);
 }
 if(!blk->flow_feasible(0,f_terminal_x) || used.empty()) {
  f_infeasible=true; return kInfeasible;
 }
 const double available=f_flow.deadline-overhead;
 const double L=std::max({f_flow.rate,burst/f_flow.deadline,
                          available>0 ? mtu/available : 0.0});
 if(!(L>0) || !std::isfinite(U)) return kLowPrecision;
 if(U<L || available<=0) { f_infeasible=true; return kInfeasible; }
 double fastest=burst/U;
 for(auto a:used) fastest+=mtu/v_links[a].capacity;
 if(fastest>available) { f_infeasible=true; return kInfeasible; }

 auto accept=[&](const SingleFlowDCRBlock::Vec_double & r) {
  if(!blk->bound_feasible(1e-8,f_terminal_x,r) ||
     !blk->link_feasible(1e-8,f_terminal_x,r) ||
     !blk->delay_feasible(1e-8,f_terminal_x,r)) return;
  double cost=fixed;
  for(auto a:used) cost+=v_links[a].cost*r[a];
  if(std::isfinite(cost) && cost<f_terminal_cost) {
   f_terminal_cost=cost; f_terminal_r=r;
  }
 };
 SingleFlowDCRBlock::Vec_double rates(v_links.size(),0);
 for(auto a:used) rates[a]=v_links[a].capacity;
 accept(rates);
 auto dual=[&](double lambda) {
  auto derivative=[&](double t) {
   double d=-lambda*burst/(t*t);
   for(auto a:used) {
    double c=v_links[a].cost;
    double r=c>0 ? std::sqrt(lambda*mtu/c) : v_links[a].capacity;
    if(r<=t) d+=c-lambda*mtu/(t*t);
   }
   return d;
  };
  double lo=L,hi=U;
  for(int it=0; it<100 && lo<hi; ++it) {
   double mid=lo+(hi-lo)/2;
   if(mid==lo || mid==hi) break;
   if(derivative(mid)<0) lo=mid; else hi=mid;
  }
  double t=lo+(hi-lo)/2;
  double val=fixed+lambda*(burst/t-available), delay=burst/t;
  for(auto a:used) {
   const double c=v_links[a].cost;
   const double r=std::min(double(v_links[a].capacity),
    std::max(t,c>0 ? std::sqrt(lambda*mtu/c) : double(v_links[a].capacity)));
   rates[a]=r;
   val+=c*r+lambda*mtu/r;
   delay+=mtu/r;
  }
  const double d=derivative(t);
  val+=std::min(d*(L-t),d*(U-t));
  // Reserve floating-point summation error, without changing user tolerance.
  val-=64*std::numeric_limits<double>::epsilon()*
       (used.size()+1)*std::max(1.0,std::abs(val)+std::abs(lambda*available));
  if(std::isfinite(val)) f_cert=std::max(f_cert,val);
  if(delay<=available) accept(rates);
  return delay;
 };
 double lo=0,hi=1;
 double delay=dual(0);
 if(delay>available) {
  int expansions=0;
  while(dual(hi)>available && expansions++<512) hi*=2;
  if(!std::isfinite(hi)) return kLowPrecision;
  for(int it=0; it<200; ++it) {
   const double mid=lo+(hi-lo)/2;
   if(mid==lo || mid==hi) break;
   if(dual(mid)>available) lo=mid; else hi=mid;
   const double tol=std::max(f_AbsAcc,f_RelAcc*std::max(1.0,std::abs(f_terminal_cost)));
   if(std::isfinite(f_terminal_cost) && f_terminal_cost-f_cert<=tol) break;
  }
 }
 invalidate_solution_cache();
 const double tol=std::max(f_AbsAcc,f_RelAcc*std::max(1.0,std::abs(f_terminal_cost)));
 if(std::isfinite(f_terminal_cost) && f_cert>f_terminal_cost+tol) return kError;
 return std::isfinite(f_terminal_cost) && f_terminal_cost-f_cert<=tol ? kOK : kLowPrecision;
}

bool SFDCRBRelaxationSolver::sink_reachable( void )
{
 const auto nn = v_nodes.size();
 std::vector< std::vector< Index > > adj( nn );
 for( Index i = 0 ; i < v_links.size() ; ++i )
  if( ! arc_closed( i ) )
   adj[ v_links[ i ].startnode ].push_back( v_links[ i ].endnode );

 std::vector< bool > seen( nn , false );
 std::queue< Index > q;
 q.push( f_flow.sourcenode );
 seen[ f_flow.sourcenode ] = true;
 while( ! q.empty() ) {
  const auto u = q.front();
  q.pop();
  for( auto v : adj[ u ] )
   if( ! seen[ v ] ) {
    seen[ v ] = true;
    q.push( v );
    }
  }

 return( seen[ f_flow.sinknode ] );

 }  // end( SFDCRBRelaxationSolver::sink_reachable )

/*--------------------------------------------------------------------------*/

double SFDCRBRelaxationSolver::interval_lb( double a , double b )
{
 if( f_log )
  ++f_profile.interval_solves;
 DCR::DCRFlow fl = f_flow;
 fl.burst = f_flow.burst * a / b;           // burst' / a == burst / b

 // Dualize mandatory x_a=1 with a reward no larger than the least
 // possible transformed cost on that arc. All arc costs stay nonnegative
 // for r>=a, preserving the path oracle's validity for binary flows.
 auto links=v_links;
 double mandatory_shift=0;
 for(Index i=0;i<links.size();++i) if(v_required[i]) {
  if(links[i].capacity<a) return SMSpp_di_unipi_it::Inf<OFValue>();
  const double reward=links[i].fixed+links[i].cost*a;
  links[i].fixed-=reward;
  mandatory_shift+=reward;
 }
 DCRLagrangianSolver pr;
 pr.LoadProblem( int( v_nodes.size() ) , int( v_links.size() ) , fl ,
                 links.data() , v_nodes.data() ,
                 static_cast< SingleFlowDCRBlock * >( f_Block )->get_MTU() ,
                 a );
 pr.Solve();

 if( pr.getStatus() == DCRLagrangianSolver::Infeasible )
  return( SMSpp_di_unipi_it::Inf< OFValue >() );     // no solution here
 if( pr.getStatus() != DCRLagrangianSolver::OK )
  return( - SMSpp_di_unipi_it::Inf< OFValue >() );   // claim nothing
 return( original_bound( pr.getObjVal() + mandatory_shift ) );
 }//end (SFDCRBRelaxationSolver::interval_lb )

void SFDCRBRelaxationSolver::refine_lb( bool cutoff_only , int max_splits ,
                                        double max_seconds )
{
 if( max_seconds < 0 ) max_seconds = f_refine_time;
 const auto refine_start = ( f_log || max_seconds > 0 ) ?
  ProfileClock::now() : ProfileClock::time_point{};
 const OFValue lb_before = get_lb();
 const char * reason = "iteration_limit";
 int splits = 0;
 if( f_log )
  ++f_profile.refine_calls;
 auto cmp = []( const BoundInterval & x , const BoundInterval & y ) {
  return( x.lb > y.lb );
  };
 auto & Q = v_bound_intervals;
 int interval_solves = 0;
 auto push = [ & ]( double a , double b ) {
  const double lb = interval_lb( a , b );
  ++interval_solves;
  Q.push_back( { a , b , lb } );
  std::push_heap( Q.begin() , Q.end() , cmp );
  };

 if( Q.empty() ) {
  const double L = std::max( {f_flow.rate , f_flow.burst / f_flow.deadline,
   static_cast<SingleFlowDCRBlock *>(f_Block)->get_MTU()/f_flow.deadline} );
  double U = L;
  for( const auto & l : v_links )
   U = std::max( U , double( l.capacity ) );
  push( L , U );
  }

 // A probe can improve the verified UB, so refresh the target afterwards.
 OFValue target = f_UpCutOff;
 auto update_target = [ & ]() {
  target = f_UpCutOff;
  if( ! cutoff_only ) {
   const OFValue ub = get_ub();
   if( std::isfinite( ub ) )
    target = std::min( target , ub - std::max( f_AbsAcc ,
     f_RelAcc * std::max( OFValue( 1 ) , std::abs( ub ) ) ) );
   }
  };
 double last_probe = branch_result().rmin;
 double probe_seconds = 0;
 auto probe_pair = [ & ]() {
  const double candidate = Q.front().a;
  if( candidate != last_probe ) {
   const auto probe_start = f_log ? ProfileClock::now() : ProfileClock::time_point{};
   evaluate_branch_candidate( candidate , internal_bound( get_lb() ) );
   invalidate_solution_cache();
   last_probe = candidate;
   if( f_log ) {
    ++f_profile.probes;
    const double elapsed = profile_seconds( probe_start );
    probe_seconds += elapsed;
    f_profile.probe_seconds += elapsed;
    const auto & pair = branch_result();
    *f_log << "[prepare_branch] solver=" << this << " run=" << f_compute_id
           << " source=refined_master rmin=" << pair.rmin
           << " value=" << pair.value << " available=" << pair.available
           << " equal=" << ( pair.available && pair.plus == pair.minus )
           << " found=" << ( pair.available && pair.plus != pair.minus ) << '\n';
    }
   }
  const auto & pair = branch_result();
  if( ! pair.available || pair.rmin != candidate || pair.plus == pair.minus )
   return false;
  v_branch_plus = pair.plus;
  v_branch_minus = pair.minus;
  return true;
  };
 const int remaining = f_refine_splits;
 const int requested = max_splits >= 0 ? max_splits :
                       ( cutoff_only ? 16 : remaining );
 int budget = std::min( requested , remaining );
 const int extended_budget = cutoff_only ?
  std::min( remaining , budget + 8 ) : budget;
 const double initial_lb = Q.front().lb;
 double previous_lb = initial_lb;
 int stalled = 0;
 for( int it = 0 ; ; ++it ) {
  const BoundInterval top = Q.front();
  // Publish the global certificate before evaluating a branching witness.
  // Its value is the minimum over all covering intervals, never the value
  // of the original-flow solve at this single candidate.
  f_cert = std::max( f_cert , top.lb );
  f_za = top.a;
  f_zstar = 0.5 * ( top.a + top.b );
  update_target();
  if( std::isfinite( target ) && ( get_lb() >= target ) ) {
   reason = "target_reached";
   break;
   }
  if( max_seconds > 0 && profile_seconds( refine_start ) >= max_seconds ) {
   reason = "time_budget";
   break;
   }
  if( ! cutoff_only ) {
   const bool ready = probe_pair();
   update_target();
   if( std::isfinite( target ) && get_lb() >= target ) {
    reason = "target_reached";
    break;
    }
   if( ready ) {
    reason = "branch_pair_found";
    break;
    }
   }
  if( it >= budget ) break;
  if( ! cutoff_only && f_refine_stall > 0 && stalled >= f_refine_stall ) {
   reason = "stagnation";
   break;
  }
  if( top.b - top.a <= 1e-1 * f_RelAcc * top.b ) {
   reason = "interval_narrow";
   break;
   }
  const double m = top.a + 0.5 * ( top.b - top.a );
  if( m <= top.a || m >= top.b ) {
   reason = "interval_narrow";
   break;
   }
  std::pop_heap( Q.begin() , Q.end() , cmp );
  Q.pop_back();
  push( top.a , m );
  push( m , top.b );
  ++splits;
  const double next_lb = Q.front().lb;
  stalled = next_lb > previous_lb + 1e-12 * std::max(1.0,std::abs(previous_lb)) ? 0 : stalled+1;
  previous_lb = next_lb;
  // Give a nearly successful incumbent check eight more splits, only
  // while its certificate is improving. Proximity alone never prunes.
  if( cutoff_only && ( it + 1 == budget ) && budget < extended_budget ) {
   const double lb = Q.front().lb;
   if( std::isfinite( target ) && std::isfinite( lb ) && lb > initial_lb &&
       target - lb > 0 &&
       target - lb <= 1e-4 * std::max( 1.0 , std::abs( target ) ) )
    budget = extended_budget;
   }
  }

 f_cert = std::max( f_cert , Q.front().lb );          // valid: min over leaves
 f_za = Q.front().a;
 f_zstar = 0.5 * ( Q.front().a + Q.front().b );         // where the bound is lowest
 if( f_log ) {
  const double elapsed = profile_seconds( refine_start );
  // Probe time is accounted for separately in node_profile.
  f_profile.refine_seconds += std::max( 0.0 , elapsed - probe_seconds );
  f_profile.refine_splits += splits;
  *f_log << "[refine_profile] solver=" << this << " run=" << f_compute_id
         << " elapsed_s=" << elapsed << " probes_s=" << probe_seconds
         << " splits=" << splits
         << " interval_solves=" << interval_solves << " leaves=" << Q.size()
         << " phase=" << ( cutoff_only ? "before_benbound" :
                              ( max_splits >= 0 ? "before_branch" : "fallback" ) )
         << " max_s=" << max_seconds
         << " reason=" << reason << " target=" << target
         << " LB_before=" << lb_before << " LB=" << get_lb()
         << " a=" << Q.front().a << " b=" << Q.front().b << '\n';
  }
 }//end (SFDCRBRelaxationSolver::refine_lb )

/*--------------------------------------------------------------------------*/
/*------------------- End File SFDCRBRelaxationSolver.cpp ------------------*/
/*--------------------------------------------------------------------------*/
