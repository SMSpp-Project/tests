/*--------------------------------------------------------------------------*/
/*-------------------------- File test_tudps.cpp ---------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * Main for testing ThermalUnitDPSolver.
 *
 * A ThermalUnitBlock instance is loaded from netCDF file, two or more
 * Solver are registered to the ThermalUnitBlock, the first of which is the
 * reference and the others typically dynamic programming ones, the
 * ThermalUnitBlock is solved by each Solver and the results of the others are
 * compared with those of the first. The ThermalUnitBlock is then repeatedly
 * randomly modified and re-solved several times, the results are compared.
 *
 * Given a list of BlockConfig (-F) rather than one (-B), the instance is read
 * once per element of the list, each copy is given its own BlockConfig, i.e.,
 * typically its own formulation, and the same BlockSolverConfig, each random
 * change is made to all the copies, and besides the Solver of each copy
 * the copies are compared with each other: they are the same unit, hence
 * whatever their formulation they must have the same optimum.
 *
 * Given the optimum of the instance (-r), the value of the 1st Solver of
 * each copy at the first solve, before any change, must be that optimum.
 *
 * Besides the costs, the rounds of changes (-k) may change what the Solver
 * have already seen when they were attached, each change issuing its
 * Modification: they fix (to 0, or m_t and d_t to 1) and free again the
 * Variable m_t, d_t and delta_t of the operating rules of a nuclear unit
 * (16), change its modulation ramps (32), the availability, the maximum
 * power, the initial power and the initial up/down time of the unit (64),
 * give a negative cost to its downward steps, to its deep decreases and to
 * the starts of its downward modulations through the Objective (256), and
 * change the costs of its start-up tiers, if it has them, by the setter or
 * through the Objective (512), and its start-up and shut-down costs, by the
 * setter or through the Objective (1024); with -b the Modification of
 * several rounds reach the Solver together. A change that a copy refuses,
 * as the setters that check the new data do, is undone on the copies that
 * took it, hence made to none, and counted; the run fails if a copy
 * refuses a change of the costs of the tiers or of the start-up and
 * shut-down costs, which are valid by construction.
 *
 * With -U <class>[,<k>] the unit is the k-th (0 by default) UnitBlock of
 * that class of the UCBlock in the file, read out of its group on its own,
 * and it can be any UnitBlock: the changes above are those of a
 * ThermalUnitBlock, and those of any unit are the prices of the active
 * power and of the reserves through the Objective, as a LagBFunction gives
 * them (2048), the fixing to 0 or 1 of the commitment, or to 0 of the active
 * power of a unit with no commitment, and its freeing (4096), the costs of a
 * ConversionUnitBlock (the fixed, start-up and shut-down ones) and of a
 * BatteryUnitBlock by the setter or, with 128, through the Objective (8192),
 * and the maximum power of a generator of a ConversionUnitBlock and the
 * kappa of a BatteryUnitBlock, raised by the setter (16384). With 32768 the
 * Solver after the 1st are given, at each solve, an estimate of the optimal
 * value [see ThinComputeInterface::set_value_estimate()] whose upper end is
 * the value of the 1st, right, and 10% of it (at least 1) less, wrong, at
 * alternate solves: the values must not change, and a dynamic program of
 * the unit [see ThermalUnitDPSolverBase] that the wrong estimate has
 * limited must have solved again without it. With 65536, after each
 * solve, the reduced costs of the commitment that each Solver writes in
 * the OneVarConstraint of the unit by get_var_solution() [see
 * ThermalUnitDPSolver::get_var_solution()], which the BlockConfig of -B
 * asks for, give the penalties of the single fixings, which are compared
 * with the optimum of the 1st Solver with each commitment fixed to 0 and to
 * 1 in turn: those of a ThermalUnitDPSolver or ConversionUnitDPSolver with
 * intBoundPrune 0 and no cutoff must be the difference of the two optima
 * within the tolerance of -a, the others not above it, and a commitment
 * fixed must have 0. With -A the
 * Solver after the 1st that close their gap must also agree with each other
 * within that relative tolerance.
 *
 * \author Antonio Frangioni \n
 *         Dipartimento di Informatica \n
 *         Universita' di Pisa \n
 *
 * \copyright &copy; by Antonio Frangioni
 */
/*--------------------------------------------------------------------------*/
/*-------------------------------- MACROS ----------------------------------*/
/*--------------------------------------------------------------------------*/

#define LOG_LEVEL 0
// 0 = only pass/fail
// 1 = result of each test
// 2 = + print optimal solutions

#define CHECK_SOLUTIONS 0
// coded bit-wise:
// bit 0: 1 = check feasibility of optimal solutions of Solver1
// bit 1: 1 = check feasibility of optimal solutions of Solver2
// bit 2: 1 = check that optimal solutions agree (dangerous, they may not)

#define CHECK_GET_SOLUTION 1
// 1 = check the Solution each Solver produces by itself, see
//     CheckGetSolution(); this is cheap and it is the only thing that a
//     "physical" Solver can offer to whoever has no abstract representation

#if( LOG_LEVEL >= 1 )
 #define LOG1( x ) std::cout << x
 #define CLOG1( y , x ) if( y ) std::cout << x
#else
 #define LOG1( x )
 #define CLOG1( y , x )
#endif

/*--------------------------------------------------------------------------*/
// if nonzero, the 1st Solver attached to the UCBlock is detached
// and re-attached to it at all iterations

#define DETACH_1ST 0

// if nonzero, each Solver attached to the UCBlock but the 1st is detached
// and re-attached to it at all iterations

#define DETACH_2ND 0

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include <algorithm>
#include <array>
#include <functional>
#include <numeric>
#include <sstream>

#include <chrono>

#include <random>

#include <iomanip>

#include <map>

// the SMS++ classes from the C++20 modules if SMSPP_TESTS_IMPORT is defined
// [see SMSpp_TESTS_IMPORT in CMakeLists.txt of the tests], else from the
// headers
#ifdef SMSPP_TESTS_IMPORT
#include "common_utils.h"
import smspp;
import smspp.ucblock;
#else
#include "ThermalUnitBlock.h"

// NuclearUnitBlock derives from ThermalUnitBlock; this same tester also drives
// the nuclear instances (a NuclearUnitBlock deserialises and casts to a
// ThermalUnitBlock), printing the modulation indicators when present. The
// nuclear DP solver (NuclearUnitExtDPSolver) is selected through the
// BlockSolverConfig (BSCFG), not hard-wired here.
#include "NuclearUnitBlock.h"

#include "ThermalUnitDPSolverBase.h"

#include "ConversionUnitBlock.h"

#include "ThermalUnitDPSolver.h"

#include "ConversionUnitDPSolver.h"

#include "BatteryUnitBlock.h"

#include "common_utils.h"

#include "FRealObjective.h"

#include "FRowConstraint.h"

#include "LinearFunction.h"

#include "DQuadFunction.h"
#endif

/*--------------------------------------------------------------------------*/
/*-------------------------------- USING -----------------------------------*/
/*--------------------------------------------------------------------------*/

using namespace SMSpp_di_unipi_it;

/*--------------------------------------------------------------------------*/
/*-------------------------------- TYPES -----------------------------------*/
/*--------------------------------------------------------------------------*/

using Range = Block::Range;

using Subset = Block::Subset;

using FunctionValue = Function::FunctionValue;

/*--------------------------------------------------------------------------*/
/*------------------------------- CONSTANTS --------------------------------*/
/*--------------------------------------------------------------------------*/

static constexpr auto INF = Inf< FunctionValue >();

/*--------------------------------------------------------------------------*/
/*------------------------------- GLOBALS ----------------------------------*/
/*--------------------------------------------------------------------------*/

UnitBlock * UBlock;          // the unit
ThermalUnitBlock * TUBlock;  // the same, if a ThermalUnitBlock, else nullptr

Index time_horizon;          // the length of the time horizon

std::vector< double > a;     // the quadratic cost coefficients
std::vector< double > b;     // the linear cost coefficients
std::vector< double > c;     // the fixed cost coefficients
//std::vector< double > l;     // the lower bounds on power production
std::vector< double > u;     // the upper bounds on power production

std::mt19937 rg;             // base random generator
std::uniform_real_distribution<> dis( 0.0 , 1.0 );

/*--------------------------------------------------------------------------*/
/*------------------------------ FUNCTIONS ---------------------------------*/
/*--------------------------------------------------------------------------*/

static void PrintSolution( void )
{
 if( ! TUBlock )
  return;
 std::cout.setf( std::ios::fixed );
 // std::cout.setf( std::ios::scientific , std::ios::floatfield );
 // std::cout << std::setprecision( 4 );

 auto p = TUBlock->get_active_power( 0 );
 std::cout << std::endl << "p = [ ";
 for( Index i = 0 ; ; ++p ) {
  std::cout << p->get_value();
  if( ++i >= time_horizon )
   break;
  else
   std::cout << ", ";
  }
 std::cout << " ]";

 auto u = TUBlock->get_commitment( 0 );
 std::cout << std::endl << "u = [ ";
 for( Index i = 0 ; ; ++u ) {
  std::cout << int( u->get_value() );
  if( ++i >= time_horizon )
   break;
  else
   std::cout << ", ";
  }
 std::cout << " ]" << std::endl;

 // modulation profile, only for a nuclear unit
 if( auto NUBlock = dynamic_cast< NuclearUnitBlock * >( TUBlock ) )
  if( auto m = NUBlock->get_modulation() ) {
   std::cout << "m = [ ";
   for( Index i = 0 ; ; ++m ) {
    std::cout << int( m->get_value() );
    if( ++i >= time_horizon )
     break;
    else
     std::cout << ", ";
    }
   std::cout << " ]" << std::endl;
   }
 }

/*--------------------------------------------------------------------------*/

#if( CHECK_SOLUTIONS & 4 )

static void GetP( std::vector< double > & P )
{
 auto p = TUBlock->get_active_power( 0 );
 for( auto & pi : P )
  pi = (p++)->get_value();
 }

static void GetU( std::vector< bool > & U )
{
 auto u = TUBlock->get_commitment( 0 );
 // apparently does not work for unfathomable reasons
 // for( auto & ui : U )
 // ui = (u++)->get_value();
 for( Index i = 0 ; i < U.size() ; ++i )
  U[ i ] = (u++)->get_value();
 }

#endif

/*--------------------------------------------------------------------------*/

static int rule_kind = 0;  // the cost of the rules that rule_cost() draws
static unsigned n_rule_chg = 0;  // the changes of the costs of the rules
static unsigned n_susd_chg = 0;  // the changes of the start-up and
                                 // shut-down costs [see -k 1024]
static Index free_from = 0;  // the first instant whose commitment the
                             // initial state does not fix

static double rule_cost( Index i );

static double fixed_cost( Index i )
{
 // returns the original fixed cost multiplied by a factor uniformly
 // distributed in [ -4 , 4 ]

 return( c[ i ] * ( 8 * dis( rg ) - 4 ) );
 }

/*--------------------------------------------------------------------------*/

static double quadratic_cost( Index i )
{
 // returns the original quadratic cost multiplied by a factor "uniformly
 // distributed" in [ 0.1 , 10 ]

 return( a[ i ] * pow( 10 , 2 * dis( rg ) - 1 ) );
 }

/*--------------------------------------------------------------------------*/

static double linear_cost( Index i )
{
 /* Randomly setting the linear cost is nontrivial, since 1UC problems have
  * an unfortunate tendency for producing "all 0" solutions with their
  * original costs. This is because a > 0, b > 0 and c > 0, so producing
  * power has a positive cost and there is no gain counter-balancing it.
  *
  * Random fixed costs can be negative (see fixed_cost()) so this provides
  * an incentive to the unit to produce, but typically one should set b < 0
  * so that also power production is convenient (least the unit is started
  * but always kept at the minimum).
  *
  * Since a > 0, the largest possible quadratic cost ist a u^2. To ensure
  * that producing energy is always more convenient than not producing
  * anything (p == 0 ==> cost == 0) one must have
  *
  *   a u^2 + b u < 0    ==>   b < - a u
  *
  * Notice that this just gives b < 0 if a == 0.
  *
  * The random value of b is therefore set as follows:
  *
  * - in 10% of the cases is equal to the original linear cost multiplied
  *   by a factor "uniformly distributed" in [ 0.1 , 10 ] (hence positive
  *   iff the original one was)
  *
  * - in all the remaining cases:
  *
  *   = if a ~= 0, then it is - | b | multiplied by a factor "uniformly
  *     distributed" in [ 0.1 , 10 ] (hence negative no matter what)
  *
  *   = else if is - a u is multiplied by a factor "uniformly distributed"
  *     in [ 4 , 1 / 4 ] (hence negative no matter what)
  *
  * Note, however, that a could have just changed prior to the call to
  * this function, so the current value in TUBlock is used rather than
  * the stored one. */

 auto ai = TUBlock->get_quad_term( i );

 return( dis( rg ) < 0.1
	 ? b[ i ] * pow( 10 , 2 * dis( rg ) - 1 )
   	 : ( abs( ai ) <= 1e-16
	     ? - abs( b[ i ] ) * pow( 10 , 2 * dis( rg ) - 1 )
	     : - ai * u[ i ] * 100 ) );
 }

/*--------------------------------------------------------------------------*/

#if CHECK_GET_SOLUTION

// check the Solution that the Solver produces by itself [see
// Solver::get_Solution()] against the one it writes into the Variable. the
// active power and the commitment are scribbled over in between, so that a
// Solution read out of the Variable rather than out of the Solver cannot pass
// unnoticed; only the round trip is checked, hence how accurate the Solver is
// does not matter here.
//
// the formulation-specific auxiliary variables are recomputed out of
// ( p , u ) on both sides of the comparison: writing the Solution back does
// it through ThermalUnitBlock::set_solution(), since those variables do not
// travel with the Solution, and the reference is taken after the same call,
// since a Solver that writes them itself only writes them as accurately as
// it solves. The perspective-cut variable is the case that matters: its cost
// is paid by the Objective, an approximate Solver leaves it above the p^2/u
// that the constraint fences, and the difference is worth its tolerance
// rather than anything about the round trip, which is what is checked here.
//
// a unit other than a ThermalUnitBlock has the active power of each of its
// generators and its commitment, if any, scribbled over, and its Solution
// must restore the value of the Objective with nothing recomputed

static bool CheckGetSolution( Solver * slvr , const char * name )
{
 if( ! TUBlock ) {
  auto obj = ( static_cast< FRealObjective * >( UBlock->get_objective() )
	       )->get_function();
  slvr->get_var_solution();
  obj->compute();
  const auto ref = obj->get_value();

  auto sol = slvr->get_Solution();
  if( ! sol ) {
   std::cerr << "Error: " << name << " returned no Solution" << std::endl;
   return( false );
   }

  for( Index g = 0 ; g < UBlock->get_number_generators() ; ++g ) {
   auto p = UBlock->get_active_power( g );
   auto u = UBlock->get_commitment( g );
   for( Index i = 0 ; i < time_horizon ; ++i ) {
    if( p && ( ! p[ i ].is_fixed() ) )
     p[ i ].set_value( -1 );
    if( u && ( ! u[ i ].is_fixed() ) )
     u[ i ].set_value( 0.5 );
    }
   }

  sol->write( UBlock );
  delete sol;

  obj->compute();
  const auto solval = obj->get_value();
  if( std::abs( ref - solval ) > 1e-6 * std::max( std::abs( ref ) ,
                                                  double( 1 ) ) ) {
   std::cerr.setf( std::ios::scientific , std::ios::floatfield );
   std::cerr << std::setprecision( 9 );
   std::cerr << "Error: " << name << " Solution is worth " << solval
	     << " but the one in the Variable is worth " << ref << std::endl;
   return( false );
   }
  return( true );
  }

 auto obj =( static_cast< FRealObjective * >( TUBlock->get_objective() )
	      )->get_function();

 // the Solution holds (p, u), from which its write() derives the rest of
 // the schedule [see ThermalUnitBlock::set_solution()]: the state it is
 // compared with is completed in the same way, since the one a Solver leaves
 // may differ in what is derived, e.g., the epigraph of the perspective
 // cuts, which is only as tight as the cuts that were separated
 slvr->get_var_solution();
 TUBlock->set_solution();
 obj->compute();
 const auto ref = obj->get_value();

 auto sol = slvr->get_Solution();
 if( ! sol ) {
  std::cerr << "Error: " << name << " returned no Solution" << std::endl;
  return( false );
  }

 auto p = TUBlock->get_active_power( 0 );
 auto u = TUBlock->get_commitment( 0 );
 // a fixed Variable keeps its value [see ColVariable::set_value()], and it
 // is not scribbled over
 for( Index i = 0 ; i < time_horizon ; ++i , ++p , ++u ) {
  if( ! p->is_fixed() )
   p->set_value( -1 );
  if( ! u->is_fixed() )
   u->set_value( 0.5 );
  }

 // the modulation of a nuclear unit is scribbled over as well: it is in the
 // Solution [see NuclearUnitBlockSolution], hence the round trip must
 // restore it too
 std::vector< double > m;
 auto NUBlock = dynamic_cast< NuclearUnitBlock * >( TUBlock );
 if( NUBlock )
  if( auto mi = NUBlock->get_modulation() ) {
   m.resize( time_horizon );
   for( Index i = 0 ; i < time_horizon ; ++i , ++mi ) {
    m[ i ] = mi->get_value();
    if( ! mi->is_fixed() )
     mi->set_value( 0.5 );
    }
   }

 sol->write( TUBlock );
 delete sol;

 if( ! m.empty() ) {
  auto mi = NUBlock->get_modulation();
  for( Index i = 0 ; i < time_horizon ; ++i , ++mi )
   if( mi->get_value() != m[ i ] ) {
    std::cerr << "Error: " << name << " Solution has modulation "
	      << mi->get_value() << " instead of " << m[ i ] << " at "
	      << i << std::endl;
    return( false );
    }
  }

 obj->compute();
 const auto solval = obj->get_value();
 if( std::abs( ref - solval ) > 1e-6 * std::max( std::abs( ref ) ,
						 double( 1 ) ) ) {
  std::cerr.setf( std::ios::scientific , std::ios::floatfield );
  std::cerr << std::setprecision( 9 );
  std::cerr << "Error: " << name << " Solution is worth " << solval
	    << " but the one in the Variable is worth " << ref << std::endl;
  return( false );
  }

 return( true );
 }

#endif

/*--------------------------------------------------------------------------*/

// what the 1st Solver, the reference, gives on one copy of the unit: the
// copies are compared on it [see CrossCheck()]

struct Reading {
 double time = 0;                 // how long it took
 int rtrn = Solver::kError;       // what compute() returned
 bool hs = false;                 // whether it has a solution
 double fo = 0;                   // the value of the solution, if any
 double lb = 0;                   // its lower bound: fo, or less if the
                                  // Solver stopped before closing its gap
 };

/*--------------------------------------------------------------------------*/

// the token that stands for a result in the report

static std::string token( bool hs , int rtrn , double fo )
{
 if( hs )                              return( fmt_obj( fo ) );
 if( rtrn == Solver::kInfeasible )     return( "Unfeas" );
 if( rtrn == Solver::kUnbounded )      return( "Unbounded" );
 if( rtrn == Solver::kCutOff )         return( "CutOff" );
 return( "Error!" );
 }

/*--------------------------------------------------------------------------*/

// the tolerance of the comparison and the check of the schedules [see -a
// and -f of the command line]

double cmp_tol = 1e-4;   // relative tolerance of the comparison of the optima
bool chk_feas = false;   // the schedule of each other Solver must satisfy the
                         // rows of the formulation of the copy
double dp_tol = 0;       // relative tolerance among the Solver after the 1st
                         // that close their gap, none if 0 [see -A]

// the copies are solved every skip_beat + 1 rounds of changes [see -b], so
// that the Modification of several rounds reach the Solver together; the
// rounds are as many times more, -n still giving the number of solves
Index skip_beat = 0;

/*--------------------------------------------------------------------------*/

// true if the optimum can be what both @p a and @p b say, i.e., if the
// intervals [ lb , fo ] of the two meet up to the tolerance of the
// comparison: the two values are the same when both have closed their gap,
// and fo is +INF for a Solver that stopped before finding a solution

static bool agree( const Reading & a , const Reading & b )
{
 if( ( a.lb == a.fo ) && ( b.lb == b.fo ) )
  return( rel_close( a.fo , b.fo , cmp_tol ) );
 double sc = 1;
 for( const double v : { a.lb , a.fo , b.lb , b.fo } )
  if( std::isfinite( v ) )
   sc = std::max( sc , std::abs( v ) );
 sc *= cmp_tol;
 return( ( a.lb <= b.fo + sc ) && ( b.lb <= a.fo + sc ) );
 }

/*--------------------------------------------------------------------------*/

// what the schedule in the Variable violates: the rows, by their violation
// relative to their scale, and the Variable out of their bounds, the worst
// ones first, so that a report says where a Solver is laxer

static std::vector< std::pair< double , std::string > > violations( void )
{
 std::vector< std::pair< double , std::string > > v;
 UBlock->for_each_constraint_group( [ & v ]( const BaseGroup & g ) {
   std::size_t k = 0;
   g.for_each_as< FRowConstraint >( [ & ]( FRowConstraint & c ) {
     const auto i = k++;
     if( c.is_relaxed() || ( ! c.get_function() ) )
      return;
     c.compute();
     if( c.abs_viol() <= 0 )
      return;
     // relative to the scale of the row: a row whose terms are large and
     // nearly cancel (e.g., a Perspective Cut, with right-hand side 0) is
     // violated by the rounding of its terms, not by the schedule
     const double val = c.get_function()->get_value();
     double sc = std::max( 1.0 , std::abs( val ) );
     if( auto lf = dynamic_cast< LinearFunction * >( c.get_function() ) ) {
      double terms = std::abs( double( lf->get_constant_term() ) );
      for( const auto & [ x , a ] : lf->get_v_var() )
       terms += std::abs( a * x->get_value() );
      sc = std::max( sc , terms );
      }
     if( std::isfinite( c.get_lhs() ) )
      sc = std::max( sc , std::abs( double( c.get_lhs() ) ) );
     if( std::isfinite( c.get_rhs() ) )
      sc = std::max( sc , std::abs( double( c.get_rhs() ) ) );
     std::ostringstream s;
     s << std::setprecision( 12 ) << g.get_name() << "[" << i << "]: "
       << c.get_lhs() << " <= " << c.get_function()->get_value() << " <= "
       << c.get_rhs() << " (violated by " << c.abs_viol() << ")";
     v.emplace_back( c.abs_viol() / sc , s.str() );
     } );
   } );
 UBlock->for_each_variable_group( [ & v ]( const BaseGroup & g ) {
   std::size_t k = 0;
   g.for_each_as< ColVariable >( [ & ]( ColVariable & x ) {
     const auto i = k++;
     const double d = std::max( x.get_lb() - x.get_value() ,
                                x.get_value() - x.get_ub() );
     if( d <= 0 )
      return;
     std::ostringstream s;
     s << std::setprecision( 12 ) << g.get_name() << "[" << i << "] = "
       << x.get_value() << " out of [ " << x.get_lb() << " , "
       << x.get_ub() << " ]";
     v.emplace_back( d / std::max( 1.0 , std::abs( x.get_value() ) ) ,
                     s.str() );
     } );
   } );
 std::sort( v.begin() , v.end() , []( const auto & a , const auto & b ) {
   return( a.first > b.first ); } );
 return( v );
 }

/*--------------------------------------------------------------------------*/

// the relative violation of the formulation that a schedule is allowed: the
// dynamic programmes are exact, hence it is far below the tolerances of the
// :MILPSolver, and only the rounding of the rows passes

static constexpr double FEAS_TOL = 1e-9;

// prints what violates the formulation by more than FEAS_TOL, the worst
// first, and the schedule

static void print_violations(
                const std::vector< std::pair< double , std::string > > & v )
{
 for( std::size_t i = 0 ; ( i < v.size() ) && ( i < 15 ) &&
                          ( v[ i ].first > FEAS_TOL ) ; ++i )
  std::cerr << "  " << v[ i ].second << std::endl;
 std::cerr << "  schedule (t: u p):";
 auto p = UBlock->get_active_power( 0 );
 auto u = UBlock->get_commitment( 0 );
 for( Index t = 0 ; t < time_horizon ; ++t )
  std::cerr << " " << t << ":" << ( u ? u[ t ].get_value() : 1 ) << " "
            << std::setprecision( 12 ) << p[ t ].get_value();
 std::cerr << std::endl;
 }

/*--------------------------------------------------------------------------*/

// solves the unit UBlock with all its Solver and compares each of them with
// the 1st; @p names are what they are called in the report, the default
// numbering if empty, and @p rd receives what the 1st one gave

static unsigned n_estimates = 0;  // the solves of -k 32768 so far

// -k 65536: the OneVarConstraint of the binary ColVariable x in which a
// Solver writes its reduced cost, the first one active on x whose interval
// contains [ 0 , 1 ] [see ThermalUnitDPSolverBase::write_reduced_cost()],
// nullptr if there is none

static OneVarConstraint * rc_place( ColVariable & x )
{
 for( Block::Index i = 0 ; i < x.get_num_active() ; ++i )
  if( auto c = dynamic_cast< OneVarConstraint * >( x.get_active( i ) ) )
   if( ( c->get_lhs() <= 0 ) && ( c->get_rhs() >= 1 ) )
    return( c );
 return( nullptr );
 }

// -k 65536: whether the reduced costs of the Solver are exact by its
// configuration, i.e., a dynamic program on the full graph with no cutoff
// [see ThermalUnitDPSolver::get_var_solution()]

static bool rc_exact( Solver * slv )
{
 if( ( ! dynamic_cast< ThermalUnitDPSolver * >( slv ) ) &&
     ( ! dynamic_cast< ConversionUnitDPSolver * >( slv ) ) )
  return( false );
 const auto bp = slv->int_par_str2idx( "intBoundPrune" );
 const auto co = slv->int_par_str2idx( "intUseCutOff" );
 return( ( bp < slv->get_num_int_par() ) && ( slv->get_int_par( bp ) == 0 ) &&
         ( ( co >= slv->get_num_int_par() ) ||
           ( slv->get_int_par( co ) == 0 ) ) );
 }

// the entries of -k 65536 compared, those wrong, and the solves of a Solver
// that wrote only 0, over the whole run

static unsigned long n_pen_checked = 0;
static unsigned long n_pen_wrong = 0;
static unsigned long n_pen_none = 0;

/*--------------------------------------------------------------------------*/

// -k 65536: the reduced costs of the commitment that each Solver of the unit
// UBlock writes by get_var_solution(), read before anything changes, with
// the duals set to 0 before, give the penalties p^1 = max{ 0 , rc } and
// p^0 = max{ 0 , - rc }, which are compared with the optimum of the 1st
// Solver @p ref , whose value is @p zs , on the unit with the commitment
// fixed to 0 and to 1 and then freed again: exact ones [see rc_exact()]
// within the relative tolerance of the comparison of the optima (-a) of the
// difference of the two optima, the others not above it; a commitment that
// is fixed must have 0, and a Solver that writes only 0 is counted apart

static bool check_penalties( Solver * ref , double zs ,
                             const std::vector< Solver * > & others )
{
 // the commitment of the unit that has a place for its reduced cost
 std::vector< std::pair< ColVariable * , OneVarConstraint * > > vars;
 std::vector< std::string > names;
 for( Index g = 0 ; g < UBlock->get_number_generators() ; ++g )
  if( auto u = UBlock->get_commitment( g ) )
   for( Index t = 0 ; t < time_horizon ; ++t )
    if( auto c = rc_place( u[ t ] ) ) {
     vars.emplace_back( u + t , c );
     names.push_back( "u[ " + std::to_string( t ) + " ]" );
     }
 if( vars.empty() ) {
  // a unit with a commitment must have the places that -B asks for
  for( Index g = 0 ; g < UBlock->get_number_generators() ; ++g )
   if( UBlock->get_commitment( g ) ) {
    std::cerr << "Error: the commitment has no OneVarConstraint for the "
              << "reduced costs [see -B]" << std::endl;
    ++n_pen_wrong;
    return( false );
    }
  return( true );
  }

 std::vector< Solver * > all = { ref };
 all.insert( all.end() , others.begin() , others.end() );
 struct Got {
  std::size_t s;
  bool exact;
  std::vector< double > rc;
  };
 std::vector< Got > got;
 for( std::size_t s = 0 ; s < all.size() ; ++s ) {
  if( ! all[ s ]->has_var_solution() )
   continue;
  for( auto & [ v , c ] : vars )
   c->set_dual( 0 );
  all[ s ]->get_var_solution();
  Got g{ s , rc_exact( all[ s ] ) , {} };
  bool any = false;
  for( auto & [ v , c ] : vars ) {
   g.rc.push_back( - c->get_dual() );
   any |= ( g.rc.back() != 0 );
   }
  if( ! any ) {
   ++n_pen_none;
   continue;
   }
  got.push_back( std::move( g ) );
  }
 if( got.empty() )
  return( true );

 // the optimum of the 1st Solver with each commitment fixed, +INF if none
 std::vector< std::array< double , 2 > > z( vars.size() );
 for( std::size_t i = 0 ; i < vars.size() ; ++i ) {
  ColVariable * v = vars[ i ].first;
  if( v->is_fixed() )
   continue;
  const double val = v->get_value();
  for( int x = 0 ; x < 2 ; ++x ) {
   v->set_value( x );
   v->is_fixed( true , eModBlck );
   const int st = ref->compute( false );
   z[ i ][ x ] = ( st == Solver::kOK ) ? double( ref->get_var_value() )
                 : ( st == Solver::kInfeasible ) ? INF
                 : std::numeric_limits< double >::quiet_NaN();
   v->is_fixed( false , eModBlck );
   }
  v->set_value( val );
  }

 const double tol = cmp_tol * std::max( 1.0 , std::abs( zs ) );
 bool ok = true;
 for( const auto & g : got )
  for( std::size_t i = 0 ; i < vars.size() ; ++i ) {
   const std::string who = "Error: Solver" + std::to_string( g.s + 1 ) +
                           ", reduced cost of " + names[ i ];
   const double rc = g.rc[ i ];
   if( vars[ i ].first->is_fixed() ) {
    if( rc != 0 ) {
     std::cerr << who << ": " << rc << " on a fixed Variable" << std::endl;
     ++n_pen_wrong;
     ok = false;
     }
    continue;
    }
   const double p[ 2 ] = { std::max( 0.0 , - rc ) , std::max( 0.0 , rc ) };
   for( int x = 0 ; x < 2 ; ++x ) {
    const double zx = z[ i ][ x ];
    if( std::isnan( zx ) )
     continue;
    const double want = zx < INF ? std::max( zx - zs , 0.0 ) : INF;
    bool good;
    if( ! ( want < INF ) )
     good = ( ! g.exact ) || ( ! ( p[ x ] < INF ) );
    else
     good = g.exact ? ( std::abs( p[ x ] - want ) <= tol )
                    : ( p[ x ] <= want + tol );
    ++n_pen_checked;
    if( ! good ) {
     std::cerr.setf( std::ios::scientific , std::ios::floatfield );
     std::cerr << std::setprecision( 12 ) << who << " = " << x << ": "
               << p[ x ] << ( g.exact ? " instead of " : " above " )
               << want << std::endl;
     ++n_pen_wrong;
     ok = false;
     }
    }
   }
 return( ok );
 }

/*--------------------------------------------------------------------------*/

static bool SolveAll( const std::vector< std::string > & names ,
		      Reading & rd )
{
 #if( CHECK_SOLUTIONS & 4 )
  std::vector< double > p1( time_horizon );
  std::vector< bool > u1( time_horizon );
  std::vector< double > p2( time_horizon );
  std::vector< bool > u2( time_horizon );
 #endif

 #if( ( LOG_LEVEL > 1 ) || ( CHECK_SOLUTIONS > 0 ) )
  auto obj = ( static_cast< FRealObjective * >( UBlock->get_objective() )
	       )->get_function();
 #endif

 try {
  // solve with the 1st Solver- - - - - - - - - - - - - - - - - - - - - - - -
  Solver * Slvr1 = UBlock->get_registered_solvers().front();
  #if DETACH_1ST
   UBlock->unregister_Solver( Slvr1 );
   UBlock->register_Solver( Slvr1 , true );  // push it to the front
  #endif
  auto start1 = std::chrono::system_clock::now();
  int rtrn1st = Slvr1->compute( false );
  auto end1 = std::chrono::system_clock::now();
  double t1 = std::chrono::duration< double >( end1 - start1 ).count();
  bool hs1st = ( ( ( rtrn1st >= Solver::kOK ) && ( rtrn1st < Solver::kError )
                   && ( rtrn1st != Solver::kUnbounded )
                   && ( rtrn1st != Solver::kInfeasible ) )
                 || ( rtrn1st == Solver::kLowPrecision ) );
  double fo1st = Slvr1->get_var_value();
  rd = { t1 , rtrn1st , hs1st , fo1st , fo1st };
  if( rtrn1st != Solver::kOK ) {
   const double lb = Slvr1->get_lb();
   if( std::isfinite( lb ) && ( lb < fo1st ) )
    rd.lb = lb;
   else
    if( ! std::isfinite( fo1st ) )
     rd.lb = -INF;  // neither a solution nor a bound
   }
  #if( ( LOG_LEVEL > 1 ) || ( CHECK_SOLUTIONS > 0 ) )
   if( hs1st ) {
    if( ! Slvr1->has_var_solution() ) {
     std::cerr << "Error: Solver1 has not found any solution" << std::endl;
     exit( 1 );
     }
    Slvr1->get_var_solution();
    #if( LOG_LEVEL > 1 )
     PrintSolution();
    #endif
    #if( CHECK_SOLUTIONS & 1 )
     if( ! UBlock->is_feasible() ) {
      std::cerr << "Error: Solver1 solution is not feasible" << std::endl;
      exit( 1 );
      }
    #endif
    obj->compute();
    auto solval = obj->get_value();
    if( abs( fo1st - solval ) > 1e-8 * std::max( abs( fo1st ) ,
                                                 double( 1 ) ) ) {
     std::cerr.setf( std::ios::scientific , std::ios::floatfield );
     std::cerr << std::setprecision( 9 );
     std::cerr << "Error: Solver1 reports value " << fo1st
	  << " but solution value is " << solval << std::endl;
     exit( 1 );
     }
    #if( CHECK_SOLUTIONS & 4 )
     GetP( p1 );
     GetU( u1 );
    #endif
    }
  #endif

  #if CHECK_GET_SOLUTION
   if( hs1st && Slvr1->has_var_solution() )
    if( ! CheckGetSolution( Slvr1 , "Solver1" ) )
     return( false );
  #endif

  // solve with each other Solver and compare it with the 1st- - - - - - - -
  // (the list is copied, as DETACH_2ND moves the Solver within it)
  const auto & reg = UBlock->get_registered_solvers();
  const std::vector< Solver * > others( std::next( reg.begin() ) , reg.end() );
  std::vector< double > times = { t1 };
  std::vector< std::string > tokens = { token( hs1st , rtrn1st , fo1st ) };
  bool all_ok = true;
  std::string all_verdict;
  // the value of the first Solver after the 1st that closes its gap, and
  // which one it is [see dp_tol]
  double closed = std::numeric_limits< double >::quiet_NaN();
  std::string closed_name;

  for( std::size_t s = 0 ; s < others.size() ; ++s ) {
   Solver * Slvr2 = others[ s ];
   const std::string sname = "Solver" + std::to_string( s + 2 );
   #if DETACH_2ND
    UBlock->unregister_Solver( Slvr2 );
    UBlock->register_Solver( Slvr2 );  // push it to the back
   #endif
   // the estimate of the optimal value, right or wrong [see -k 32768]
   const bool est = ( round_opts.wchg & 32768 ) && hs1st &&
                    std::isfinite( fo1st );
   const bool wrong = est && ( n_estimates % 2 );
   // the counters of the estimate, which only the dynamic programs keep
   const auto dp2 = dynamic_cast< ThermalUnitDPSolverBase * >( Slvr2 );
   const long lim0 = dp2 ? dp2->get_num_estimate_limits() : 0;
   const long ret0 = dp2 ? dp2->get_num_estimate_retries() : 0;
   if( est )
    Slvr2->set_value_estimate( -INF , wrong ?
                               fo1st - 0.1 * std::max( std::abs( fo1st ) ,
                                                       1.0 ) : fo1st );
   auto start2 = std::chrono::system_clock::now();
   int rtrn2nd = Slvr2->compute( false );
   auto end2 = std::chrono::system_clock::now();
   double t2 = std::chrono::duration< double >( end2 - start2 ).count();

   // a Solver stopped by its cutoff has a solution only if it says so
   bool hs2nd = ( ( ( rtrn2nd >= Solver::kOK ) && ( rtrn2nd < Solver::kError )
		    && ( rtrn2nd != Solver::kUnbounded )
		    && ( rtrn2nd != Solver::kInfeasible ) )
		  || ( rtrn2nd == Solver::kLowPrecision ) );
   if( rtrn2nd == Solver::kCutOff )
    hs2nd = Slvr2->has_var_solution();
   double fo2nd = hs2nd ? Slvr2->get_var_value() : -INF;
   if( wrong && dp2 && ( dp2->get_num_estimate_limits() > lim0 ) &&
       ( dp2->get_num_estimate_retries() == ret0 ) ) {
    std::cerr << "Error: " << sname << " has not solved again without a"
	      << " wrong estimate" << std::endl;
    return( false );
    }
   #if( ( LOG_LEVEL > 1 ) || ( CHECK_SOLUTIONS > 0 ) )
    if( hs2nd ) {
     if( ! Slvr2->has_var_solution() ) {
      std::cerr << "Error: " << sname << " has not found any solution"
		<< std::endl;
      exit( 1 );
      }
     Slvr2->get_var_solution();
     #if( LOG_LEVEL > 1 )
      PrintSolution();
     #endif
     #if( CHECK_SOLUTIONS & 2 )
      if( ! UBlock->is_feasible() ) {
       std::cerr << "Error: " << sname << " solution is not feasible"
		 << std::endl;
       //exit( 1 );
       }
     #endif
     obj->compute();
     auto solval = obj->get_value();
     if( abs( fo2nd - solval ) > 1e-8 * std::max( abs( fo2nd ) ,
						  double( 1 ) ) ) {
      std::cerr.setf( std::ios::scientific , std::ios::floatfield );
      std::cerr << std::setprecision( 9 );
      std::cerr << "Error: " << sname << " reports value " << fo2nd
		<< " but solution value is " << solval << std::endl;
      exit( 1 );
      }
     #if( CHECK_SOLUTIONS & 4 )
      GetP( p2 );
      GetU( u2 );
     #endif
     }
   #endif

   #if CHECK_GET_SOLUTION
    if( hs2nd && Slvr2->has_var_solution() )
     if( ! CheckGetSolution( Slvr2 , sname.c_str() ) )
      return( false );
   #endif

   // the schedule of the other Solver, written in the Variable and completed
   // with the auxiliary variables of the formulation, must satisfy its rows:
   // a Solver that solves a laxer problem than the formulation is caught
   // here even when its value is within the tolerance of the comparison
   if( chk_feas && hs2nd && Slvr2->has_var_solution() ) {
    Slvr2->get_var_solution();
    if( TUBlock )
     TUBlock->set_solution();
    const auto v = violations();
    if( ( ! v.empty() ) && ( v.front().first > FEAS_TOL ) ) {
     std::cerr << "Error: " << sname << " solution is not feasible in the "
	       << "formulation" << std::endl;
     print_violations( v );
     return( false );
     }
    }

   // this being a MIQP, the "abstract" Solver will have a limited
   // precision. in particular, variable lower bound constraints like
   // p >= l u can be slightly violated (with p ending up a bit lower
   // than l) due to either u being, say, 0.999999 or the constraint
   // being violated up to the accuracy tolerated by the solver,
   // yielding things like 127.999999 vs 128.000000 and thereby a final
   // var_value() slightly lower than that of the ThermalUnitDPSolver.
   // which is why the relatively loose tolerance of 2e-6 here
   //!!  if( hs1st && hs2nd && ( abs( fo1st - fo2nd ) <= 2e-6 *
   //!!  emergency version with 1e-4 to find big errors
   // bespoke verdict (kept intact, including the CHECK_SOLUTIONS dispatch
   // comparison), restructured to a single exit that prints the unified line
   bool ok = false;
   std::string verdict = "KO";
   bool decided = false;
   // the optimum is in [ lo1st , fo1st ], lo1st being the lower bound of
   // the 1st Solver when it stopped before closing its gap (e.g., on a
   // time limit); the other Solver must give a value in that interval
   const double lo1st = rd.lb;
   const double sc = cmp_tol * std::max( { double( 1 ) , std::abs( fo1st ) ,
                                           std::abs( fo2nd ) } );
   if( hs1st && hs2nd && std::isfinite( fo2nd ) &&
       ( fo2nd >= lo1st - sc ) && ( fo2nd <= fo1st + sc ) ) {
    ok = true; verdict = "OK(f)"; decided = true;

    #if( CHECK_SOLUTIONS & 4 )
     for( Index i = 0 ; i < time_horizon ; ++i ) {
      if( std::abs( p1[ i ] - p2[ i ] ) > 1e-6 *
	  std::max( std::abs( p1[ i ] ) , double( 1 ) ) ) {
       std::cerr << "p1[ " << i << " ] = " << p1[ i ] << " != p2[ " << i
		 << " ] = " << p2[ i ] << std::endl;
       return( false );
       }

      if( u1[ i ] != u2[ i ] ) {
       std::cerr << "u1[ " << i << " ] = " << u1[ i ] << " != u2[ " << i
		 << " ] = " << u2[ i ] << std::endl;
       return( false );
       }
      }
    #endif

    }

   // a Solver whose lower bound is below its value [see dblDomEps of
   // ThermalUnitDPSolverBase] gives an interval, which must contain the
   // optimum, its value being that of a schedule
   if( ( ! decided ) && hs1st && hs2nd && std::isfinite( fo2nd ) ) {
    const double lb2 = Slvr2->get_lb();
    if( ( lb2 < fo2nd ) && ( lb2 <= fo1st + sc ) &&
        ( fo2nd >= lo1st - sc ) ) {
     ok = true; verdict = "OK(b)"; decided = true;
     }
    }

   if( ( ! decided ) && ( rtrn1st == Solver::kInfeasible ) &&
       ( rtrn2nd == Solver::kInfeasible ) ) {
    ok = true; verdict = "OK(e)"; decided = true;
    }

   if( ( ! decided ) && ( rtrn1st == Solver::kUnbounded ) &&
       ( rtrn2nd == Solver::kUnbounded ) ) {
    ok = true; verdict = "OK(u)"; decided = true;
    }

   // a Solver stopped by its cutoff says that the optimum is not below its
   // lower bound, which an infeasible problem satisfies
   if( ( ! decided ) && ( rtrn2nd == Solver::kCutOff ) &&
       ( ( rtrn1st == Solver::kInfeasible ) ||
         ( hs1st && ( fo1st >= Slvr2->get_lb() - sc ) ) ) ) {
    ok = true; verdict = "OK(c)"; decided = true;
    }

   // the Solver after the 1st that close their gap solve the same problem
   // exactly, hence they must agree with each other far more closely than
   // with the 1st, whose gap and tolerances are those of a MILP
   const double tol2 = dp_tol * std::max( 1.0 , std::abs( fo2nd ) );
   if( ok && ( dp_tol > 0 ) && hs2nd && ( rtrn2nd == Solver::kOK ) &&
       std::isfinite( fo2nd ) && ( Slvr2->get_lb() >= fo2nd - tol2 ) ) {
    if( std::isnan( closed ) ) {
     closed = fo2nd;
     closed_name = sname;
     }
    else
     if( ! rel_close( closed , fo2nd , dp_tol ) ) {
      std::cerr.setf( std::ios::scientific , std::ios::floatfield );
      std::cerr << std::setprecision( 12 ) << "Error: " << sname << " gives "
		<< fo2nd << " but " << closed_name << " gives " << closed
		<< std::endl;
      ok = false;
      verdict = "KO(A)";
      }
    }

   times.push_back( t2 );
   tokens.push_back( token( hs2nd , rtrn2nd , fo2nd ) );
   if( ! ok )
    all_ok = false;
   if( all_verdict.empty() || ( ! ok ) )
    all_verdict = verdict;
   }  // end( for( s ) )

  // the penalties of the single fixings [see -k 65536]
  if( ( round_opts.wchg & 65536 ) && hs1st && ( rtrn1st == Solver::kOK ) &&
      ( ! check_penalties( Slvr1 , fo1st , others ) ) ) {
   all_ok = false;
   all_verdict = "KO(P)";
   }

  print_instance_line(
    times , tokens , std::numeric_limits< double >::quiet_NaN() , all_verdict ,
    std::numeric_limits< double >::quiet_NaN() , false , names );
  return( all_ok );
  }
 catch( std::exception &e ) {
  std::cerr << e.what() << std::endl;
  exit( 1 );
  }
 catch(...) {
  std::cerr << "Error: unknown exception thrown" << std::endl;
  exit( 1 );
  }
 }

/*--------------------------------------------------------------------------*/

// test-specific command-line knobs, set by process_specific_arg(); the
// standard parameters (instance positional, -S BlockSolverConfig, -c/-p
// prefixes) are handled centrally by common_utils. The same tester can thus
// drive different solver configurations (e.g. ThermalUnitExtDPSolver vs the
// nuclear NuclearUnitExtDPSolver) just by passing a different -S file.
long int & seed = round_opts.seed;
Index & wchg = round_opts.wchg;
int wf = 1;          // the formulation of the unit TUBlock, read back from
                      // its BlockConfig
double & p_change = round_opts.p_change;
Index & n_change = round_opts.n_change;
Index & n_repeat = round_opts.n_repeat;
double sd_cost = 0;   // the shut-down cost given to the unit, if any
bool must_run = false;   // the unit is on at every instant of the horizon

bool has_rescost = false;   // the spinning reserves are priced at res_cost
double res_cost = 0;        // (the primary) and res_cost2 (the secondary)
double res_cost2 = 0;
bool has_qcost = false;     // the reactive power is on and priced at q_cost
double q_cost = 0;
int fix_mod = 0;            // one modulation Variable out of fix_mod is fixed
std::string unit_class;     // the class of the unit of the UCBlock, if any
Index unit_index = 0;       // which unit of that class it is [see -U]

/*--------------------------------------------------------------------------*/

// one copy of the unit per formulation of its BlockConfig: each copy is read
// from the same file, given its own BlockConfig and the same
// BlockSolverConfig, and receives the same changes, so that the formulations
// are compared with each other as the Solver of each of them are

struct Formulation {
 UnitBlock * ub;           // the copy of the unit
 Configuration * bsc;      // its BlockSolverConfig, kept for the cleanup
 int wf;                   // its formulation, read back from its BlockConfig
 std::string name;         // what it is called in the report
 };

std::vector< Formulation > formulations;

/*--------------------------------------------------------------------------*/

// makes @p v the unit that the functions above work on

static void use_formulation( const Formulation & v )
{
 UBlock = v.ub;
 TUBlock = dynamic_cast< ThermalUnitBlock * >( v.ub );
 wf = v.wf;
 }

/*--------------------------------------------------------------------------*/

// the name of the formulation @p f, as in the TUBCfg-<name>.txt that give it

static std::string formulation_name( int f )
{
 static const char * const nm[] = { "3bin" , "T" , "pt" , "DP" , "SU" , "SD" ,
				     "SUSD" , "?" };
 return( std::string( nm[ f & 7 ] ) + ( ( f & 8 ) ? "-PC" : "" ) +
         ( ( f & ThermalUnitBlock::SUTypes ) ? "-STI" : "" ) );
 }

/*--------------------------------------------------------------------------*/

static bool process_specific_arg( int opt )
{
 if( process_round_option( opt ) )
  return( true );
 switch( opt ) {
  case( 'd' ): Str2Sthg( optarg , sd_cost );   return( true );
  case( 'u' ): must_run = true;                return( true );
  case( 'a' ): Str2Sthg( optarg , cmp_tol );  return( true );
  case( 'f' ): chk_feas = true;                return( true );
  case( 's' ): {
   const std::string a( optarg );
   const auto c = a.find( ',' );
   Str2Sthg( a.substr( 0 , c ).c_str() , res_cost );
   res_cost2 = res_cost;
   if( c != std::string::npos )
    Str2Sthg( a.substr( c + 1 ).c_str() , res_cost2 );
   has_rescost = true;                          return( true );
   }
  case( 'o' ): Str2Sthg( optarg , q_cost );
               has_qcost = true;                return( true );
  case( 'x' ): Str2Sthg( optarg , fix_mod );
               fix_mod = std::max( 1 , fix_mod );  return( true );
  case( 'r' ): Str2Sthg( optarg , RefObjective );
                                               return( true );
  case( 'b' ): Str2Sthg( optarg , skip_beat );  return( true );
  case( 'A' ): Str2Sthg( optarg , dp_tol );     return( true );
  case( 'U' ): {
   const std::string a( optarg );
   const auto c = a.find( ',' );
   unit_class = a.substr( 0 , c );
   if( c != std::string::npos )
    Str2Sthg( a.substr( c + 1 ).c_str() , unit_index );
                                               return( true );
   }
  default:                                     return( false );
  }
 }

/*--------------------------------------------------------------------------*/

// the unit_index-th UnitBlock of class unit_class of the UCBlock in the file,
// out of its group, the groups of the units being UnitBlock_0, UnitBlock_1,
// ... in each group of the file [see UCBlock::deserialize()], with the time
// horizon of the UCBlock

static Block * read_unit_group( void )
{
 netCDF::NcFile file( filename , netCDF::NcFile::read );
 Index k = 0;
 for( const auto & [ name , top ] : file.getGroups() )
  for( Index i = 0 ; ; ++i ) {
   const auto g = top.getGroup( "UnitBlock_" + std::to_string( i ) );
   if( g.isNull() )
    break;
   const auto type = g.getAtt( "type" );
   if( type.isNull() )
    continue;
   std::string cls;
   type.getValues( cls );
   if( ( cls != unit_class ) || ( k++ != unit_index ) )
    continue;
   // the time horizon of a unit that has none is that of its UCBlock,
   // which is not there
   auto unit = dynamic_cast< UnitBlock * >( Block::new_Block( cls ) );
   if( ! unit )
    return( nullptr );
   const auto th = top.getDim( "TimeHorizon" );
   if( ! th.isNull() )
    unit->set_time_horizon( th.getSize() );
   unit->deserialize( g );
   return( unit );
   }

 std::cout << std::endl << filename << " has no UnitBlock " << unit_index
           << " of class " << unit_class << std::endl;
 exit( 1 );
 }

/*--------------------------------------------------------------------------*/

// the linear coefficient of the Variable @p i of the Objective @p f of a
// unit, which is a DQuadFunction or a LinearFunction

static double lin_coef( Function * f , Index i )
{
 if( auto q = dynamic_cast< DQuadFunction * >( f ) )
  return( q->get_linear_coefficient( i ) );
 return( static_cast< LinearFunction * >( f )->get_coefficient( i ) );
 }

// sets the linear coefficients @p coef of the Variable @p nms of the
// Objective @p f of a unit

static void set_lin_coefs( Function * f , std::vector< double > && coef ,
                           Subset && nms )
{
 if( auto q = dynamic_cast< DQuadFunction * >( f ) )
  q->modify_linear_coefficients( std::move( coef ) , std::move( nms ) );
 else
  static_cast< LinearFunction * >( f )->modify_coefficients(
                                       std::move( coef ) , std::move( nms ) );
 }

// the Objective of the unit UBlock

static Function * unit_objective( void )
{
 return( static_cast< FRealObjective * >( UBlock->get_objective() )
         ->get_function() );
 }

/*--------------------------------------------------------------------------*/

// the Variable of the unit @p ub that a LagBFunction prices at the instant
// @p t, the active power and the reserves of each generator, in this order;
// @p kind receives, for each, 0 for a power and 1 for a reserve

static std::vector< ColVariable * > priced_vars( UnitBlock * ub , Index t ,
                                                std::vector< int > & kind )
{
 std::vector< ColVariable * > v;
 kind.clear();
 for( Index g = 0 ; g < ub->get_number_generators() ; ++g ) {
  if( auto p = ub->get_active_power( g ) ) {
   v.push_back( p + t );
   kind.push_back( 0 );
   }
  for( auto r : { ub->get_primary_spinning_reserve( g ) ,
                  ub->get_secondary_spinning_reserve( g ) } )
   if( r ) {
    v.push_back( r + t );
    kind.push_back( 1 );
    }
  }
 return( v );
 }

// gives the Objective of @p ub a term, of coefficient 0, for each Variable
// that a LagBFunction prices [see priced_vars()] and that it has not, before
// any Solver is attached, so that a price is the change of a coefficient

static void add_priced_terms( UnitBlock * ub )
{
 auto f = static_cast< FRealObjective * >( ub->get_objective() )
          ->get_function();
 std::vector< int > kind;
 for( Index t = 0 ; t < ub->get_time_horizon() ; ++t )
  for( auto x : priced_vars( ub , t , kind ) )
   if( f->is_active( x ) >= f->get_num_active_var() ) {
    if( auto q = dynamic_cast< DQuadFunction * >( f ) )
     q->add_variable( x , 0 , 0 , eNoMod );
    else
     static_cast< LinearFunction * >( f )->add_variable( x , 0 , eNoMod );
    }
 }

/*--------------------------------------------------------------------------*/

// the data of a unit that its changes start from, the same in every copy
// (those of a ThermalUnitBlock other than its prices are saved in main())

static double price_scale = 1;     // the scale of the prices [see -k 2048]
static std::vector< std::vector< double > > max_power0;  // of a
                                   // ConversionUnitBlock, per generator
static double kappa0 = 1;          // the kappa of a BatteryUnitBlock
static std::vector< std::vector< double > > price_orig;  // the coefficients
                                   // of the Variable of priced_vars()

static void save_unit_data( void )
{
 // the largest cost of a priced Variable, or of any Variable if these cost
 // nothing, or 1; a Variable that is not in the Objective costs 0
 auto f = unit_objective();
 auto coef = [ f ]( ColVariable * x ) {
  const auto i = f->is_active( x );
  return( i < f->get_num_active_var() ? lin_coef( f , i ) : 0.0 );
  };
 double sp = 0;
 double sa = 0;
 std::vector< int > kind;
 for( Index t = 0 ; t < time_horizon ; ++t )
  for( auto x : priced_vars( UBlock , t , kind ) )
   sp = std::max( sp , std::abs( coef( x ) ) );
 for( Index i = 0 ; i < f->get_num_active_var() ; ++i )
  sa = std::max( sa , std::abs( lin_coef( f , i ) ) );
 price_scale = sp > 0 ? sp : ( sa > 0 ? sa : 1 );

 price_orig.resize( time_horizon );
 for( Index t = 0 ; t < time_horizon ; ++t )
  for( auto x : priced_vars( UBlock , t , kind ) )
   price_orig[ t ].push_back( coef( x ) );

 if( auto cub = dynamic_cast< ConversionUnitBlock * >( UBlock ) ) {
  max_power0.resize( cub->get_number_generators() );
  for( Index g = 0 ; g < max_power0.size() ; ++g ) {
   max_power0[ g ].resize( time_horizon );
   for( Index t = 0 ; t < time_horizon ; ++t )
    max_power0[ g ][ t ] = cub->get_max_power( t , g );
   }
  }

 kappa0 = UBlock->get_kappa();
 }

/*--------------------------------------------------------------------------*/

// reads a copy of the unit, applies to it the (meta-)BlockConfig @p bconf
// read from @p fn and gives it what the command line asks for, building its
// abstract representation

static UnitBlock * read_unit( Configuration * bconf ,
			      const std::string & fn )
{
 auto block = unit_class.empty() ? Block::deserialize( filename )
                                 : read_unit_group();
 if( ! block ) {
  std::cout << std::endl << "Block::deserialize() failed!" << std::endl;
  exit( 1 );
  }

 auto unit = dynamic_cast< UnitBlock * >( block );
 if( ! unit ) {
  std::cout << std::endl << "The deserialized Block is not a UnitBlock"
            << std::endl;
  exit( 1 );
  }

 // the formulation of the unit comes from the BlockConfig, if any
 if( bconf )
  b_config_Block( unit , bconf , fn );

 auto tub = dynamic_cast< ThermalUnitBlock * >( block );
 if( ! tub ) {
  // as for a ThermalUnitBlock below, the reserves that a UCBlock would ask
  // for, and the terms of the Objective that a LagBFunction would price
  unit->set_reserve_vars( 3 );
  unit->generate_abstract_variables();
  unit->generate_objective( nullptr );
  unit->generate_abstract_constraints();
  add_priced_terms( unit );
  return( unit );
  }

 // enable primary + secondary spinning-reserve variables: when the unit is
 // solved standalone there is no UCBlock parent to do it, so the reserve
 // variables/constraints would otherwise never be generated. This is a
 // no-op for instances with no PrimaryRho/SecondaryRho data.
 tub->set_reserve_vars( 3 );

 // validation of commitment-gated reactive power: with -o, enable q[t] (the
 // standalone unit has no UCBlock parent to do it) and, below, price it with
 // a constant dualized reactive term, so the DP-vs-MILP check exercises the
 // box q in [Qmin_off+Qmin_on u, Qmax_off+Qmax_on u].
 if( has_qcost )
  tub->set_reactive_power( true );

 // a unit that is on before the horizon and whose minimum up time is longer
 // than it never switches within it, which is how a generator that PyPSA
 // does not commit is written; the minimum times decide the structure of the
 // model, hence they are set before the Variable are generated
 if( must_run ) {
  const std::vector< int > on( 1 , 1 );
  tub->set_init_updown_time( Block::MF_int_sp( on ) , Range( 0 , 1 ) );
  tub->set_min_up_down_time( tub->get_time_horizon() + 1 , 1 );
  }

 // the first instants in which the commitment is fixed, and therefore have
 // no start-up and shut-down variables, are those the initial state imposes
 const int tau0 = tub->get_init_up_down_time();
 free_from = tau0 > 0 ? ( Index( tau0 ) >= tub->get_min_up_time()
                          ? 0 : tub->get_min_up_time() - Index( tau0 ) )
                      : ( Index( - tau0 ) >= tub->get_min_down_time()
                          ? 0 : tub->get_min_down_time() - Index( - tau0 ) );

 // the shut-down cost, if any, is given to the unit before the Objective is
 // generated: the shut-down variables enter it only if the unit pays
 // anything to shut down
 if( sd_cost != 0 ) {
  std::vector< double > sdc( tub->get_time_horizon() - free_from ,
                             sd_cost );
  tub->set_shutdown_costs( Block::MF_dbl_sp( sdc ) ,
                           Range( free_from , tub->get_time_horizon() ) );
  }

 // with -s, price the spinning reserves with a constant (negative) cost, so
 // the reserve-rewarded multi-piece per-period cost path of the DP solvers is
 // exercised (for profiling the reserve overhead of the base solver). The
 // cost is given before the Objective is generated: a reserve whose cost is
 // zero then is not in it [see ThermalUnitBlock::generate_objective()],
 // and after the Variable are, which the cost needs
 tub->generate_abstract_variables();
 if( has_rescost ) {
  std::vector< double > rcv( tub->get_time_horizon() , res_cost );
  tub->set_primary_spinning_reserve_cost( Block::MF_dbl_sp( rcv ) ,
                                          Range( 0 , rcv.size() ) );
  std::vector< double > rcv2( tub->get_time_horizon() , res_cost2 );
  tub->set_secondary_spinning_reserve_cost( Block::MF_dbl_sp( rcv2 ) ,
                                            Range( 0 , rcv2.size() ) );
  }

 tub->generate_objective( nullptr );

 // with -k 2048, the terms that a LagBFunction would price and that the
 // Objective has not (say, a reserve of cost 0)
 if( round_opts.wchg & 2048 )
  add_priced_terms( tub );

 // with -k 65536, the places of the reduced costs are the ZOConstraint that
 // the BlockConfig asks for, which are generated with the constraints: a
 // unit solved only by dynamic programs has no MILP Solver to do it
 if( round_opts.wchg & 65536 )
  tub->generate_abstract_constraints();

 // check of the fixed Variable of the operating rules: with -x k, one
 // modulation Variable out of k is fixed to 0 and the one at the middle of
 // the horizon to 1, which any instance can do (a unit is never forced to
 // modulate, and a modulation may move the output by nothing), so that the
 // DP and the MILP solve the same restricted problem and must still agree
 if( fix_mod > 0 )
  if( auto NUBlock = dynamic_cast< NuclearUnitBlock * >( tub ) )
   if( auto m = NUBlock->get_modulation() ) {
    const Index hor = NUBlock->get_time_horizon();
    const Index k = fix_mod;
    for( Index t = 0 ; t < hor ; t += k )
     if( ! m[ t ].is_fixed() ) {
      m[ t ].set_value( 0 );
      m[ t ].is_fixed( true , eNoMod );
      }
    if( ! m[ hor / 2 ].is_fixed() ) {
     m[ hor / 2 ].set_value( 1 );
     m[ hor / 2 ].is_fixed( true , eNoMod );
     }
    }

 if( has_qcost ) {
  std::vector< double > qcost( tub->get_time_horizon() , q_cost );
  tub->set_reactive_linear_term( Block::MF_dbl_sp( qcost ) ,
                                 Range( 0 , tub->get_time_horizon() ) );
  }

 return( tub );
 }

/*--------------------------------------------------------------------------*/

// the Objective of the unit TUBlock

static DQuadFunction * objective_function( void )
{
 auto obj = TUBlock->get_objective();
 assert( obj );
 auto fro = dynamic_cast< FRealObjective * >( obj );
 assert( fro );
 auto of = dynamic_cast< DQuadFunction * >( fro->get_function() );
 assert( of );
 return( of );
 }

/*--------------------------------------------------------------------------*/

// one random change of the costs, drawn once and made to every copy of the
// unit: either the range [ strt , strt + newcsts.size() ) or the subset nms
// of the instants, and whether it is made via the abstract representation

struct CostChange {
 std::vector< double > newcsts;
 bool ranged = false;
 Index strt = 0;
 Subset nms;
 bool abstr = false;
 };

/*--------------------------------------------------------------------------*/

// draws a change of @p tochange costs, each computed by @p cost; in 50% of
// the cases it is a ranged change, in the others a sparse change

static CostChange draw_change( Index tochange , double ( *cost )( Index ) )
{
 CostChange chg;
 chg.newcsts.resize( tochange );
 chg.ranged = ( dis( rg ) <= 0.5 );
 if( chg.ranged ) {
  chg.strt = dis( rg ) * ( time_horizon - tochange );
  for( Index i = 0 ; i < tochange ; ++i )
   chg.newcsts[ i ] = cost( chg.strt + i );
  }
 else {
  chg.nms = GenerateRand( time_horizon , tochange , rg );
  for( Index i = 0 ; i < tochange ; ++i )
   chg.newcsts[ i ] = cost( chg.nms[ i ] );
  }
 chg.abstr = ( wchg & 128 ) && ( dis( rg ) < 0.5 );
 return( chg );
 }

/*--------------------------------------------------------------------------*/

// makes the change @p chg of the fixed costs to the unit TUBlock

static void change_fixed_costs( CostChange chg )
{
 auto of = objective_function();
 const Index tochange = chg.newcsts.size();

 if( chg.ranged ) {
  if( chg.abstr ) {
   // change via abstract representation
   // note that while this is a range of fixed costs, but the
   // corresponding variables may "scattered around" the objective and
   // therefore it becomes a Subset; yet, we check that if Subset
   // actually is a Range and in case convert it
   LOG1( "(r,a) - " );

   Subset nms( tochange );
   for( Index i = 0 ; i < tochange ; ++i )
    nms[ i ] = of->is_active( TUBlock->get_commitment( 0 ) +
			      ( chg.strt + i ) );

   std::sort( nms.begin() , nms.end() );
   if( nms.back() - nms.front() + 1 == nms.size() )
    of->modify_linear_coefficients( std::move( chg.newcsts ) ,
				    Range( nms.front() , nms.back() + 1 ) );
   else
    of->modify_linear_coefficients( std::move( chg.newcsts ) ,
				    std::move( nms ) );
   }
  else {  // change via call to set_* method
   LOG1( "(r) - " );
   TUBlock->set_const_term( Block::MF_dbl_sp( chg.newcsts ) ,
			    Range( chg.strt , chg.strt + tochange ) );
   }
  }
 else {
  if( chg.abstr ) {
   // change via abstract representation
   LOG1( "(s,a) - " );

   for( Index i = 0 ; i < tochange ; ++i )
    chg.nms[ i ] = of->is_active( TUBlock->get_commitment( 0 ) +
				  chg.nms[ i ] );

   of->modify_linear_coefficients( std::move( chg.newcsts ) ,
				   std::move( chg.nms ) , false );
   }
  else {  // change via call to set_* method
   LOG1( "(s) - " );
   TUBlock->set_const_term( Block::MF_dbl_sp( chg.newcsts ) ,
                            std::move( chg.nms ) ,
			    true );
   }
  }
 }

/*--------------------------------------------------------------------------*/

// makes the change @p chg of the quadratic coefficients to the unit TUBlock

static void change_quadratic_costs( CostChange chg )
{
 auto of = objective_function();
 const Index tochange = chg.newcsts.size();

 if( chg.ranged ) {
  if( chg.abstr ) {
   // change via abstract representation
   // note that while this is a range of fixed costs, but the
   // corresponding variables may "scattered around" the objective and
   // therefore it becomes a Subset; yet, we check that if Subset
   // actually is a Range and in case convert it
   LOG1( "(r,a) - " );

   if( wf & 8 ) {
    // with perspective cuts the quadratic term is the *linear*
    // coefficient of the cut variables; only the tbin/T/pt formulations
    // have them time-indexed and active in the Objective, for the others
    // (DP/SU/SD/SUSD) fall back to the physical setter
    if( auto cut = ( wf & 7 ) <= 2 ? TUBlock->get_cut() : nullptr ) {
     Subset nms( tochange );
     for( Index i = 0 ; i < tochange ; ++i )
      nms[ i ] = of->is_active( cut + ( chg.strt + i ) );

     std::sort( nms.begin() , nms.end() );
     if( nms.back() - nms.front() + 1 == nms.size() )
      of->modify_linear_coefficients( std::move( chg.newcsts ) ,
				      Range( nms.front() ,
					     nms.back() + 1 ) );
     else
      of->modify_linear_coefficients( std::move( chg.newcsts ) ,
				      std::move( nms ) );
     }
    else
     TUBlock->set_quad_term( Block::MF_dbl_sp( chg.newcsts ) ,
			     Range( chg.strt , chg.strt + tochange ) );
    }
   else {
    std::vector< double > lincsts( tochange );
    for( Index i = 0 ; i < tochange ; ++i )
     lincsts[ i ] = TUBlock->get_linear_term( chg.strt + i );

    Subset nms( tochange );
    for( Index i = 0 ; i < tochange ; ++i )
     nms[ i ] = of->is_active( TUBlock->get_active_power( 0 )
			       + ( chg.strt + i ) );

    std::sort( nms.begin() , nms.end() );
    if( nms.back() - nms.front() + 1 == nms.size() )
     of->modify_terms( chg.newcsts.begin() , lincsts.begin() ,
		       Range( nms.front() , nms.back() + 1 ) );
    else
     of->modify_terms( chg.newcsts.begin() , lincsts.begin() ,
		       std::move( nms ) );
    }
   }
  else {  // change via call to set_* method
   LOG1( "(r) - " );
   TUBlock->set_quad_term( Block::MF_dbl_sp( chg.newcsts ) ,
			   Range( chg.strt , chg.strt + tochange ) );
   }
  }
 else {
  if( chg.abstr ) {
   // change via abstract representation
   LOG1( "(s,a) - " );

   if( wf & 8 ) {
    // with perspective cuts the quadratic term is the *linear*
    // coefficient of the cut variables; only the tbin/T/pt formulations
    // have them time-indexed and active in the Objective, for the others
    // (DP/SU/SD/SUSD) fall back to the physical setter
    if( auto cut = ( wf & 7 ) <= 2 ? TUBlock->get_cut() : nullptr ) {
     for( Index i = 0 ; i < tochange ; ++i )
      chg.nms[ i ] = of->is_active( cut + chg.nms[ i ] );

     of->modify_linear_coefficients( std::move( chg.newcsts ) ,
				     std::move( chg.nms ) , false );
     }
    else
     TUBlock->set_quad_term( Block::MF_dbl_sp( chg.newcsts ) ,
                             std::move( chg.nms ) ,
			     false );
    }
   else {
    std::vector< double > lincsts( tochange );
    for( Index i = 0 ; i < tochange ; ++i )
     lincsts[ i ] = TUBlock->get_linear_term( chg.nms[ i ] );

    for( Index i = 0 ; i < tochange ; ++i )
     chg.nms[ i ] = of->is_active( TUBlock->get_active_power( 0 ) +
				   chg.nms[ i ] );

    of->modify_terms( chg.newcsts.begin() , lincsts.begin() ,
		      std::move( chg.nms ) , false );
    }
   }
  else {  // change via call to set_* method
   LOG1( "(s) - " );
   TUBlock->set_quad_term( Block::MF_dbl_sp( chg.newcsts ) ,
                           std::move( chg.nms ) ,
			   false );
   }
  }
 }

/*--------------------------------------------------------------------------*/

// makes the change @p chg of the linear coefficients to the unit TUBlock

static void change_linear_costs( CostChange chg )
{
 auto of = objective_function();
 const Index tochange = chg.newcsts.size();

 if( chg.ranged ) {
  if( chg.abstr ) {
   // change via abstract representation
   // note that while this is a range of fixed costs, but the
   // corresponding variables may "scattered around" the objective and
   // therefore it becomes a Subset; yet, we check that if Subset
   // actually is a Range and in case convert it
   LOG1( "(r,a) - " );

   Subset nms( tochange );
   for( Index i = 0 ; i < tochange ; ++i )
    nms[ i ] = of->is_active( TUBlock->get_active_power( 0 )
			      + ( chg.strt + i ) );

   std::sort( nms.begin() , nms.end() );
   if( nms.back() - nms.front() + 1 == nms.size() )
    of->modify_linear_coefficients( std::move( chg.newcsts ) ,
				    Range( nms.front() , nms.back() + 1 ) );
   else
    of->modify_linear_coefficients( std::move( chg.newcsts ) ,
				    std::move( nms ) );
   }
  else {  // change via call to set_* method
   LOG1( "(r) - " );
   TUBlock->set_linear_term( Block::MF_dbl_sp( chg.newcsts ) ,
			     Range( chg.strt , chg.strt + tochange ) );
   }
  }
 else {
  if( chg.abstr ) {
   // change via abstract representation
   LOG1( "(s,a) - " );

   for( Index i = 0 ; i < tochange ; ++i )
    chg.nms[ i ] = of->is_active( TUBlock->get_active_power( 0 ) +
				  chg.nms[ i ] );

   of->modify_linear_coefficients( std::move( chg.newcsts ) ,
				   std::move( chg.nms ) , false );
   }
  else {  // change via call to set_* method
   LOG1( "(s) - " );
   TUBlock->set_linear_term( Block::MF_dbl_sp( chg.newcsts ) ,
                             std::move( chg.nms ) ,
			     false );
   }
  }
 }

/*--------------------------------------------------------------------------*/

// returns the current cost of the rules of the kind rule_kind at the
// instant i [see change_rule_costs()] multiplied by a factor
// uniformly distributed in [ 0 , 2 ], 0 if the unit has no such cost

static double rule_cost( Index i )
{
 auto NUBlock = dynamic_cast< NuclearUnitBlock * >( TUBlock );
 const auto & cost = rule_kind == 0 ? NUBlock->get_down_modulation_cost() :
                     ( rule_kind == 1 ? NUBlock->get_deep_decrease_cost()
                                 : NUBlock->get_down_modulation_start_cost() );
 // a cost made negative through the Objective [see -k 256] is taken as 0,
 // the setters refusing negative costs
 return( cost.empty() ? 0.0 : std::max( cost[ i ] , 0.0 ) * 2 * dis( rg ) );
 }

/*--------------------------------------------------------------------------*/

// makes the change @p chg of one of the costs of the operating rules of the
// nuclear unit TUBlock: those of the downward steps ( @p which 0 ), of the
// deep decreases ( 1 ) or of the downward modulations ( 2 ), each of which
// a unit has only if it is loaded with a nonzero cost of that kind, or if
// its BlockConfig asks the Objective for the term, through which it is then
// given; via the abstract representation the coefficients are those of the
// Variable that carry the cost [see NuclearUnitBlock::generate_objective()]

static void change_rule_costs( CostChange chg , int which )
{
 auto NUBlock = dynamic_cast< NuclearUnitBlock * >( TUBlock );
 const auto & cost = which == 0 ? NUBlock->get_down_modulation_cost() :
                     ( which == 1 ? NUBlock->get_deep_decrease_cost() :
                       NUBlock->get_down_modulation_start_cost() );
 ColVariable * x = which == 0 ? NUBlock->get_modulation_down() :
                   ( which == 1 ? NUBlock->get_deep_decrease()
                                : NUBlock->get_modulation_start_down() );
 if( ( cost.empty() && ( ! chg.abstr ) ) || ( ! x ) )
  return;

 const Index tochange = chg.newcsts.size();
 Subset nms = chg.ranged ? Subset( tochange ) : chg.nms;
 if( chg.ranged )
  for( Index i = 0 ; i < tochange ; ++i )
   nms[ i ] = chg.strt + i;

 if( chg.abstr ) {
  auto of = objective_function();
  if( of->is_active( x ) >= of->get_num_active_var() )
   return;          // a cost the unit does not pay, with no term
  LOG1( "(a) - " );
  for( auto & i : nms )
   i = of->is_active( x + i );
  of->modify_linear_coefficients( std::move( chg.newcsts ) ,
                                  std::move( nms ) , false );
  return;
  }

 LOG1( "(p) - " );
 Block::MF_dbl_sp v( chg.newcsts );
 if( which == 0 )
  NUBlock->set_down_modulation_costs( v , std::move( nms ) , false );
 else
  if( which == 1 )
   NUBlock->set_deep_decrease_costs( v , std::move( nms ) , false );
  else
   NUBlock->set_down_modulation_start_costs( v , std::move( nms ) , false );
 }

/*--------------------------------------------------------------------------*/

// the changes of each kind that every copy took and that one refused [see
// to_every_copy()], and whether a change that no copy may refuse was refused

static std::map< std::string , std::pair< int , int > > copy_count;
static bool copy_error = false;

// makes the change @p make, of the kind @p kind, to every copy of the unit,
// each in turn the unit TUBlock; if a copy refuses it, by an exception, as
// the setters that check the new data do, it is undone by @p undo on the
// copies that took it, so that the copies stay the same unit: returns
// whether it was made. A change that is valid by construction (@p must) is
// not to be refused, and the run fails if it is; the refusals of the others
// are counted, and printed at the end

static bool to_every_copy( const std::string & kind ,
                           const std::function< void( void ) > & make ,
                           const std::function< void( void ) > & undo ,
                           bool must = false )
{
 for( std::size_t k = 0 ; k < formulations.size() ; ++k ) {
  use_formulation( formulations[ k ] );
  try {
   make();
   }
  catch( std::exception & e ) {
   LOG1( "(refused: " << e.what() << ") - " );
   if( must ) {
    std::cout << std::endl << kind << " refused by " <<
              formulations[ k ].name << ": " << e.what() << std::endl;
    copy_error = true;
    }
   for( std::size_t j = 0 ; j < k ; ++j ) {
    use_formulation( formulations[ j ] );
    undo();
    }
   ++copy_count[ kind ].second;
   return( false );
   }
  }
 ++copy_count[ kind ].first;
 return( true );
 }

/*--------------------------------------------------------------------------*/

// the Variable of the operating rules of the nuclear unit TUBlock that
// -k 16 fixes and frees: m_t ( @p kind 0 ), d_t ( 1 ) and delta_t ( 2 ),
// nullptr if the unit has no such rule (d_t is taken only if the direction
// of a modulation matters, as some formulations have it anyway)

static ColVariable * rule_variable( int kind )
{
 auto NUBlock = dynamic_cast< NuclearUnitBlock * >( TUBlock );
 if( ! NUBlock )
  return( nullptr );
 if( kind == 0 )
  return( NUBlock->get_modulation() );
 if( kind == 1 )
  return( NUBlock->has_modulation_direction()
          ? NUBlock->get_modulation_down() : nullptr );
 return( NUBlock->has_deep_decrease() ? NUBlock->get_deep_decrease()
                                      : nullptr );
 }

// the Variable that -k 16 has fixed, by kind and instant: only these are
// freed again, never those that the initial state or -x fix

std::vector< std::pair< int , Index > > rule_fixed;

/*--------------------------------------------------------------------------*/

// -k 16: in 50% of the cases, if any, frees one of the Variable of the rules
// that it has fixed, in the others fixes a random m_t, d_t or delta_t that
// is free in every copy: to 0, or, in a third of the cases, m_t to 1 or d_t
// to 1 with m_t (a deep decrease fixed to 1 is refused by the dynamic
// programs), which may make every copy infeasible

static void change_rule_fixing( void )
{
 if( ( ! rule_fixed.empty() ) && ( dis( rg ) < 0.5 ) ) {
  const Index h = std::min( Index( dis( rg ) * rule_fixed.size() ) ,
                            Index( rule_fixed.size() - 1 ) );
  const auto [ kind , t ] = rule_fixed[ h ];
  rule_fixed.erase( rule_fixed.begin() + h );
  LOG1( "freed variable " << kind << " at " << t << " - " );
  for( const auto & v : formulations ) {
   use_formulation( v );
   rule_variable( kind )[ t ].is_fixed( false , eModBlck );
   }
  return;
  }

 const int kind = std::min( int( 3 * dis( rg ) ) , 2 );
 const Index t = std::min( Index( dis( rg ) * time_horizon ) ,
                           time_horizon - 1 );
 const bool one = ( kind < 2 ) && ( 3 * dis( rg ) < 1 );
 std::vector< int > kinds = { kind };
 if( one && ( kind == 1 ) )
  kinds.push_back( 0 );
 for( const auto & v : formulations ) {
  use_formulation( v );
  for( const int k : kinds ) {
   const auto x = rule_variable( k );
   if( ( ! x ) || x[ t ].is_fixed() )
    return;
   }
  }

 LOG1( "fixed variable " << kind << " at " << t << " to " << one << " - " );
 for( const auto & v : formulations ) {
  use_formulation( v );
  for( const int k : kinds ) {
   const auto x = rule_variable( k );
   x[ t ].set_value( one ? 1 : 0 );
   x[ t ].is_fixed( true , eModBlck );
   }
  }
 for( const int k : kinds )
  rule_fixed.emplace_back( k , t );
 }

/*--------------------------------------------------------------------------*/

static int ramp_dir = 0;  // the modulation ramp that modulation_ramp()
                          // draws: 0 up, 1 down

// returns a modulation ramp of the direction ramp_dir at the instant i,
// uniformly distributed in [ 0 , the ramp of that direction at i ], the
// values that the setter accepts

static double modulation_ramp( Index i )
{
 return( dis( rg ) * ( ramp_dir ? TUBlock->get_delta_ramp_down( i )
                                : TUBlock->get_delta_ramp_up( i ) ) );
 }

/*--------------------------------------------------------------------------*/

// the instants of the change @p chg

static Subset instants( const CostChange & chg )
{
 if( ! chg.ranged )
  return( chg.nms );
 Subset ts( chg.newcsts.size() );
 std::iota( ts.begin() , ts.end() , chg.strt );
 return( ts );
 }

/*--------------------------------------------------------------------------*/

// -k 32: changes the modulation ramps up or down of the nuclear unit at
// @p tochange instants, a range or a subset of them, as draw_change() does

static void change_modulation_ramps( Index tochange )
{
 const int dir = ( dis( rg ) < 0.5 ) ? 0 : 1;
 use_formulation( formulations.front() );
 ramp_dir = dir;
 const auto chg = draw_change( tochange , modulation_ramp );
 const auto ts = instants( chg );

 // the ramps before the change, the same in every copy, to undo it
 const auto & cur = dir
  ? static_cast< NuclearUnitBlock * >( TUBlock )->get_modulation_ramp_down()
  : static_cast< NuclearUnitBlock * >( TUBlock )->get_modulation_ramp_up();
 std::vector< double > old( tochange );
 for( Index i = 0 ; i < tochange ; ++i )
  old[ i ] = cur[ ts[ i ] ];

 auto set = [ & ]( const std::vector< double > & val ) {
  auto NUBlock = static_cast< NuclearUnitBlock * >( TUBlock );
  if( chg.ranged ) {
   const Range rng( chg.strt , chg.strt + tochange );
   if( dir )
    NUBlock->set_modulation_ramp_down( Block::MF_dbl_sp( val ) , rng );
   else
    NUBlock->set_modulation_ramp_up( Block::MF_dbl_sp( val ) , rng );
   }
  else {
   Subset nms( chg.nms );
   if( dir )
    NUBlock->set_modulation_ramp_down( Block::MF_dbl_sp( val ) ,
                                       std::move( nms ) , false );
   else
    NUBlock->set_modulation_ramp_up( Block::MF_dbl_sp( val ) ,
                                     std::move( nms ) , false );
   }
  };

 LOG1( "changed " << tochange << " modulation ramps " <<
       ( dir ? "down" : "up" ) << " - " );
 to_every_copy( "the modulation ramps" , [ & ]() { set( chg.newcsts ); } ,
                [ & ]() { set( old ); } );
 }

/*--------------------------------------------------------------------------*/

// returns an availability of the unit at the instant i, uniformly
// distributed in [ max( 0.5 , MinPower / MaxPower ) , 1 ], so that the
// operational maximum power is not below the minimum one

static double availability( Index i )
{
 double lo = 0.5;
 if( const double mx = TUBlock->get_max_power( i ) ; mx > 0 )
  lo = std::max( lo , std::min( TUBlock->get_min_power( i ) / mx , 1.0 ) );
 return( lo + ( 1 - lo ) * dis( rg ) );
 }

/*--------------------------------------------------------------------------*/

// returns a maximum power of the unit at the instant i, the current one
// times a factor uniformly distributed in [ 0.85 , 1.15 ]

static double max_power( Index i )
{
 return( TUBlock->get_max_power( i ) * ( 0.85 + 0.3 * dis( rg ) ) );
 }

/*--------------------------------------------------------------------------*/

// -k 64: changes, in turn at random, the availability or the maximum power
// of the unit at @p tochange instants, its initial power (only if it is on
// before the horizon, where it enters the model; uniformly distributed
// between the operational bounds at 0) or its initial up/down time (by at
// most 3, in the same state); each of them is refused by the setter where
// it would change the Variable or break the data, and then made to no copy

static void change_thermal_data( Index tochange )
{
 const int what = std::min( int( 4 * dis( rg ) ) , 3 );
 use_formulation( formulations.front() );

 if( what == 3 ) {
  const auto chg = draw_change( tochange , max_power );
  const auto ts = instants( chg );
  std::vector< double > old( tochange );
  for( Index i = 0 ; i < tochange ; ++i )
   old[ i ] = TUBlock->get_max_power( ts[ i ] );

  auto set = [ & ]( const std::vector< double > & val ) {
   if( chg.ranged )
    TUBlock->set_maximum_power( Block::MF_dbl_sp( val ) ,
                                Range( chg.strt , chg.strt + tochange ) );
   else {
    Subset nms( chg.nms );
    TUBlock->set_maximum_power( Block::MF_dbl_sp( val ) , std::move( nms ) ,
                                false );
    }
   };

  LOG1( "changed " << tochange << " maximum powers - " );
  to_every_copy( "the maximum power" , [ & ]() { set( chg.newcsts ); } ,
                 [ & ]() { set( old ); } );
  return;
  }

 if( what == 0 ) {
  const auto chg = draw_change( tochange , availability );
  const auto ts = instants( chg );
  std::vector< double > old( tochange );
  for( Index i = 0 ; i < tochange ; ++i )
   old[ i ] = TUBlock->get_availability( ts[ i ] );

  auto set = [ & ]( const std::vector< double > & val ) {
   if( chg.ranged )
    TUBlock->set_availability( Block::MF_dbl_sp( val ) ,
                               Range( chg.strt , chg.strt + tochange ) );
   else {
    Subset nms( chg.nms );
    TUBlock->set_availability( Block::MF_dbl_sp( val ) , std::move( nms ) ,
                               false );
    }
   };

  LOG1( "changed " << tochange << " availabilities - " );
  to_every_copy( "the availability" , [ & ]() { set( chg.newcsts ); } ,
                 [ & ]() { set( old ); } );
  return;
  }

 if( what == 1 ) {
  const double lo = TUBlock->get_operational_min_power( 0 );
  const double hi = TUBlock->get_operational_max_power( 0 );
  const std::vector< double > val( 1 , lo + ( hi - lo ) * dis( rg ) );
  if( TUBlock->get_init_up_down_time() <= 0 )
   return;
  const std::vector< double > old( 1 , TUBlock->get_initial_power() );

  LOG1( "changed the initial power to " << val.front() << " - " );
  to_every_copy( "the initial power" , [ & ]() {
                  TUBlock->set_initial_power( Block::MF_dbl_sp( val ) ,
                                              Range( 0 , 1 ) ); } ,
                 [ & ]() {
                  TUBlock->set_initial_power( Block::MF_dbl_sp( old ) ,
                                              Range( 0 , 1 ) ); } );
  return;
  }

 const int tau0 = TUBlock->get_init_up_down_time();
 const int step = std::min( int( 7 * dis( rg ) ) , 6 ) - 3;
 const std::vector< int > val( 1 , tau0 + step );
 if( ( ! step ) || ( ( val.front() > 0 ) != ( tau0 > 0 ) ) )
  return;
 const std::vector< int > old( 1 , tau0 );

 LOG1( "changed the initial up/down time to " << val.front() << " - " );
 to_every_copy( "the initial up/down time" , [ & ]() {
                 TUBlock->set_init_updown_time( Block::MF_int_sp( val ) ,
                                                Range( 0 , 1 ) ); } ,
                [ & ]() {
                 TUBlock->set_init_updown_time( Block::MF_int_sp( old ) ,
                                                Range( 0 , 1 ) ); } );
 }

/*--------------------------------------------------------------------------*/

// -k 512: draws new costs of the start-up tiers of the unit, if it has any,
// and gives them to every copy, by set_startup_tier_costs() or, half of the
// times with -k 128, through the Objective [see
// ThermalUnitBlock::start_up_tier_objective()], where the cost of the last
// tier stays as it is, the 3bin and T formulations having it on the
// start-up variables too; each cost is the mean of the absolute values of
// the StartUpCost of the unit (1 if they are 0) times a factor uniformly
// distributed in [ -0.5 , 1.5 ], and the costs are sorted, so that they
// stay nondecreasing

static void change_tier_costs( void )
{
 use_formulation( formulations.front() );
 const auto old = TUBlock->get_start_up_tier_cost();
 if( old.empty() )
  return;

 const auto & suc = TUBlock->get_start_up_cost();
 double base = 0;
 for( const auto c : suc )
  base += std::abs( c );
 base = ( base > 0 ) ? base / suc.size() : 1;
 std::vector< double > val( old.size() );
 for( auto & v : val )
  v = base * ( 2 * dis( rg ) - 0.5 );
 std::sort( val.begin() , val.end() );

 const bool abstr = ( wchg & 128 ) && ( dis( rg ) < 0.5 );
 if( abstr ) {
  for( auto & v : val )
   v = std::min( v , old.back() );
  val.back() = old.back();
  }

 auto set = [ & ]( const std::vector< double > & k ) {
  if( abstr ) {
   auto of = objective_function();
   Subset idx;
   std::vector< double > coef;
   for( const auto & [ var , cf ] : TUBlock->start_up_tier_objective( k ) ) {
    idx.push_back( of->is_active( var ) );
    coef.push_back( cf );
    }
   if( ! idx.empty() )
    of->modify_linear_coefficients( std::move( coef ) , std::move( idx ) ,
                                    false );
   }
  else
   TUBlock->set_startup_tier_costs( Block::MF_dbl_sp( k ) ,
                                    Range( 0 , k.size() ) );
  };

 LOG1( "changed the costs of the start-up tiers" <<
       ( abstr ? " (a)" : "" ) << " - " );
 to_every_copy( "the costs of the start-up tiers" ,
                [ & ]() { set( val ); } , [ & ]() { set( old ); } , true );
 }

/*--------------------------------------------------------------------------*/

// -k 1024: changes, in turn, the start-up costs and the shut-down costs, the
// latter if the Objective has the shut-down variables, at @p tochange
// instants whose commitment the initial state does not fix, a range or a
// subset of them, by the setter or, half of the times with -k 128, through
// the Objective, where the coefficient changes by as much as the cost (in
// 3bin and T the start-up variables also pay the last tier); each new cost
// is the current one (or, if it is 0, the mean of their absolute values, 1
// if they are all 0) times a factor uniformly distributed in [ 0 , 2 ]

static void change_susd_costs( Index tochange )
{
 use_formulation( formulations.front() );
 const bool sd = n_susd_chg++ % 2;
 auto vars = [ sd ]( void ) {
  return( sd ? TUBlock->get_shut_down() : TUBlock->get_start_up() );
  };
 auto costs = [ sd ]( void ) -> const std::vector< double > & {
  return( sd ? TUBlock->get_shut_down_cost() :
               TUBlock->get_start_up_cost() );
  };
 if( ( ! vars() ) || ( free_from >= time_horizon ) ||
     ( objective_function()->is_active( vars() ) >=
       objective_function()->get_num_active_var() ) )
  return;

 tochange = std::min( tochange , time_horizon - free_from );
 Subset nms;
 if( dis( rg ) <= 0.5 ) {
  nms.resize( tochange );
  std::iota( nms.begin() , nms.end() , free_from + Index(
              dis( rg ) * ( time_horizon - free_from - tochange ) ) );
  }
 else {
  nms = GenerateRand( time_horizon - free_from , tochange , rg );
  for( auto & t : nms )
   t += free_from;
  }

 const auto & cost = costs();
 double mean = 0;
 for( const auto c : cost )
  mean += std::abs( c );
 mean = ( mean > 0 ) ? mean / cost.size() : 1;
 std::vector< double > val( tochange ) , old( tochange );
 for( Index i = 0 ; i < tochange ; ++i ) {
  old[ i ] = cost.empty() ? 0 : cost[ nms[ i ] ];
  val[ i ] = ( old[ i ] != 0 ? std::abs( old[ i ] ) : mean ) * 2 * dis( rg );
  }

 const bool abstr = ( wchg & 128 ) && ( dis( rg ) < 0.5 );
 auto set = [ & ]( const std::vector< double > & k ) {
  if( abstr ) {
   auto of = objective_function();
   const auto & c = costs();
   Subset idx( tochange );
   std::vector< double > coef( tochange );
   for( Index i = 0 ; i < tochange ; ++i ) {
    idx[ i ] = of->is_active( vars() + ( nms[ i ] - free_from ) );
    coef[ i ] = of->get_linear_coefficient( idx[ i ] ) + k[ i ] -
                ( c.empty() ? 0 : c[ nms[ i ] ] );
    }
   of->modify_linear_coefficients( std::move( coef ) , std::move( idx ) ,
                                   false );
   }
  else
   if( sd )
    TUBlock->set_shutdown_costs( Block::MF_dbl_sp( k ) , Subset( nms ) ,
                                 true );
   else
    TUBlock->set_startup_costs( Block::MF_dbl_sp( k ) , Subset( nms ) ,
                                true );
  };

 LOG1( "changed " << tochange << ( sd ? " shut-down" : " start-up" ) <<
       " costs" << ( abstr ? " (a)" : "" ) << " - " );
 to_every_copy( sd ? "the shut-down costs" : "the start-up costs" ,
                [ & ]() { set( val ); } , [ & ]() { set( old ); } , true );
 }

/*--------------------------------------------------------------------------*/

// true if the cost of the rules @p which [see change_rule_costs()], 1 for
// the deep decreases and 2 for the starts of the downward modulations, is
// in the Objective of the unit TUBlock with a term for each instant, i.e.,
// if its coefficients can be changed there; the cost of the starts of the
// downward modulations also if the unit does not pay it and its
// BlockConfig asks for the term [see NuclearUnitBlock::generate_objective()]

static bool has_rule_cost_terms( int which )
{
 auto NUBlock = dynamic_cast< NuclearUnitBlock * >( TUBlock );
 if( ! NUBlock )
  return( false );
 const auto & cost = which == 0 ? NUBlock->get_down_modulation_cost() :
                     ( which == 1 ? NUBlock->get_deep_decrease_cost()
                       : NUBlock->get_down_modulation_start_cost() );
 ColVariable * x = which == 0 ? NUBlock->get_modulation_down() :
                   ( which == 1 ? NUBlock->get_deep_decrease()
                                : NUBlock->get_modulation_start_down() );
 if( ( cost.empty() && ( which != 2 ) ) || ( ! x ) )
  return( false );
 auto of = objective_function();
 for( Index t = 0 ; t < time_horizon ; ++t )
  if( of->is_active( x + t ) >= of->get_num_active_var() )
   return( false );
 return( true );
 }

/*--------------------------------------------------------------------------*/

// returns a negative cost of the rules of the kind rule_kind at the instant
// i: minus the current one, or the mean of their absolute values if it is
// 0, or 1 if they are all 0 or the unit does not pay them, multiplied by a
// factor uniformly distributed in [ 0.5 , 2 ]

static double negative_rule_cost( Index i )
{
 auto NUBlock = dynamic_cast< NuclearUnitBlock * >( TUBlock );
 const auto & cost = rule_kind == 0 ? NUBlock->get_down_modulation_cost() :
                     ( rule_kind == 1 ? NUBlock->get_deep_decrease_cost()
                                 : NUBlock->get_down_modulation_start_cost() );
 double base = cost.empty() ? 0 : std::abs( cost[ i ] );
 if( base == 0 ) {
  for( const auto c : cost )
   base += std::abs( c );
  base = ( base > 0 ) ? base / cost.size() : 1;
  }
 return( - base * ( 0.5 + 1.5 * dis( rg ) ) );
 }

/*--------------------------------------------------------------------------*/

// -k 256: gives a negative cost to the downward steps, to the deep decreases
// and to the starts of the downward modulations of the nuclear unit at
// @p tochange instants, through the Objective, each where every copy has
// its terms

static void change_rule_costs_negative( Index tochange )
{
 for( const int which : { 0 , 1 , 2 } ) {
  bool all = true;
  for( const auto & v : formulations ) {
   use_formulation( v );
   all = all && has_rule_cost_terms( which );
   }
  if( ! all )
   continue;

  LOG1( "changed " << tochange << " costs of the rules (" << which <<
        ") to negative - " );
  use_formulation( formulations.front() );
  rule_kind = which;
  auto chg = draw_change( tochange , negative_rule_cost );
  chg.abstr = true;  // the setters refuse negative costs
  for( const auto & v : formulations ) {
   use_formulation( v );
   change_rule_costs( chg , which );
   }
  }
 }

/*--------------------------------------------------------------------------*/

// @p tochange instants, a range or a subset of them

static Subset draw_instants( Index tochange )
{
 Subset ts;
 if( dis( rg ) <= 0.5 ) {
  ts.resize( tochange );
  std::iota( ts.begin() , ts.end() ,
             Index( dis( rg ) * ( time_horizon - tochange ) ) );
  }
 else
  ts = GenerateRand( time_horizon , tochange , rg );
 return( ts );
 }

/*--------------------------------------------------------------------------*/

// -k 2048: prices the Variable of priced_vars() at @p tochange instants
// through the Objective, as a LagBFunction does: the coefficient of a power
// is its original one plus a price uniformly distributed in [ -2 s , 2 s ],
// that of a reserve its original one minus a reward in [ 0 , s ], with s the
// price_scale

static void change_prices( Index tochange )
{
 const auto ts = draw_instants( tochange );
 std::vector< double > val;
 std::vector< int > kind;
 use_formulation( formulations.front() );
 for( const auto t : ts ) {
  priced_vars( UBlock , t , kind );
  for( std::size_t j = 0 ; j < kind.size() ; ++j )
   val.push_back( price_orig[ t ][ j ] + price_scale *
                  ( kind[ j ] ? - dis( rg ) : 4 * dis( rg ) - 2 ) );
  }

 LOG1( "priced " << tochange << " instants - " );
 for( const auto & v : formulations ) {
  use_formulation( v );
  auto f = unit_objective();
  Subset nms;
  for( const auto t : ts )
   for( auto x : priced_vars( UBlock , t , kind ) )
    nms.push_back( f->is_active( x ) );
  set_lin_coefs( f , std::vector< double >( val ) , std::move( nms ) );
  }
 }

/*--------------------------------------------------------------------------*/

// the Variable that -k 4096 fixes at the instant @p t of the unit UBlock:
// its commitment if it has one with values 0 and 1 (not that of several
// modules), the active power of its 1st generator if it has no commitment;
// @p commit says which, nullptr if none

static ColVariable * fixing_var( Index t , bool & commit )
{
 for( Index g = 0 ; g < UBlock->get_number_generators() ; ++g )
  if( auto u = UBlock->get_commitment( g ) ) {
   commit = true;
   return( u[ t ].get_ub() <= 1 ? u + t : nullptr );
   }
 commit = false;
 auto p = UBlock->get_active_power( 0 );
 return( p ? p + t : nullptr );
 }

// the instants whose Variable -k 4096 has fixed: only these are freed again

static std::vector< Index > unit_fixed;

/*--------------------------------------------------------------------------*/

// -k 4096: in 50% of the cases, if any, frees one of the Variable that it has
// fixed, in the others fixes that of a random instant [see fixing_var()]
// that is free in every copy, the commitment to 0 or 1 and the active power
// to 0 if within the bounds of the Variable, which may make every copy
// infeasible

static void change_unit_fixing( void )
{
 bool commit;
 if( ( ! unit_fixed.empty() ) && ( dis( rg ) < 0.5 ) ) {
  const Index h = std::min( Index( dis( rg ) * unit_fixed.size() ) ,
                            Index( unit_fixed.size() - 1 ) );
  const Index t = unit_fixed[ h ];
  unit_fixed.erase( unit_fixed.begin() + h );
  LOG1( "freed variable at " << t << " - " );
  for( const auto & v : formulations ) {
   use_formulation( v );
   fixing_var( t , commit )->is_fixed( false , eModBlck );
   }
  return;
  }

 const Index t = std::min( Index( dis( rg ) * time_horizon ) ,
                           time_horizon - 1 );
 const bool one = ( dis( rg ) < 0.5 );
 for( const auto & v : formulations ) {
  use_formulation( v );
  const auto x = fixing_var( t , commit );
  if( ( ! x ) || x->is_fixed() )
   return;
  }

 // not out of the bounds of the Variable, e.g., those the initial state
 // puts on the first commitments
 const double val = ( commit && one ) ? 1 : 0;
 const auto x = fixing_var( t , commit );
 for( Index i = 0 ; i < x->get_num_active() ; ++i )
  if( auto b = dynamic_cast< OneVarConstraint * >( x->get_active( i ) ) )
   if( ( ! b->is_relaxed() ) &&
       ( ( val < b->get_lhs() ) || ( val > b->get_rhs() ) ) )
    return;

 LOG1( "fixed variable at " << t << " to " << val << " - " );
 for( const auto & v : formulations ) {
  use_formulation( v );
  const auto x = fixing_var( t , commit );
  x->set_value( val );
  x->is_fixed( true , eModBlck );
  }
 unit_fixed.push_back( t );
 }

/*--------------------------------------------------------------------------*/

static unsigned n_unit_cost_chg = 0;  // the changes of -k 8192

// -k 8192: changes at @p tochange instants, a range or a subset of them, the
// costs of a ConversionUnitBlock, in turn the fixed, the start-up and the
// shut-down ones, by the setter or, half of the times with -k 128, through
// the Objective, where the coefficient changes by as much as the cost, and
// the cost of a BatteryUnitBlock by the setter; each new cost is the current
// one (or, if it is 0, the mean of their absolute values, 1 if they are all
// 0) times a factor uniformly distributed in [ 0 , 2 ]

static void change_unit_costs( Index tochange )
{
 use_formulation( formulations.front() );
 const bool conv = dynamic_cast< ConversionUnitBlock * >( UBlock );
 if( ( ! conv ) && ( ! dynamic_cast< BatteryUnitBlock * >( UBlock ) ) )
  return;
 const int which = conv ? int( n_unit_cost_chg++ % 3 ) : 3;

 // the cost of the kind which at the instant t of the unit UBlock
 auto cost = [ which ]( Index t ) -> double {
  if( which == 3 ) {
   const auto & c = static_cast< BatteryUnitBlock * >( UBlock )->get_cost();
   return( c.empty() ? 0 : c[ t ] );
   }
  auto cub = static_cast< ConversionUnitBlock * >( UBlock );
  return( which == 0 ? cub->get_const_term( t ) :
          ( which == 1 ? cub->get_start_up_cost( t )
                       : cub->get_shut_down_cost( t ) ) );
  };

 // the Variable whose coefficient in the Objective the cost is
 auto vars = [ which ]( void ) -> ColVariable * {
  auto cub = static_cast< ConversionUnitBlock * >( UBlock );
  return( which == 0 ? cub->get_unit_commitment() :
          ( which == 1 ? cub->get_start_up() : cub->get_shut_down() ) );
  };

 const auto nms = draw_instants( tochange );
 double mean = 0;
 for( Index t = 0 ; t < time_horizon ; ++t )
  mean += std::abs( cost( t ) );
 mean = ( mean > 0 ) ? mean / time_horizon : 1;
 std::vector< double > val( tochange ) , old( tochange );
 for( Index i = 0 ; i < tochange ; ++i ) {
  old[ i ] = cost( nms[ i ] );
  val[ i ] = ( old[ i ] != 0 ? std::abs( old[ i ] ) : mean ) * 2 * dis( rg );
  }

 const bool abstr = conv && ( wchg & 128 ) && ( dis( rg ) < 0.5 );
 auto set = [ & ]( const std::vector< double > & k ) {
  if( abstr ) {
   auto f = unit_objective();
   Subset idx( tochange );
   std::vector< double > coef( tochange );
   for( Index i = 0 ; i < tochange ; ++i ) {
    idx[ i ] = f->is_active( vars() + nms[ i ] );
    coef[ i ] = lin_coef( f , idx[ i ] ) + k[ i ] - cost( nms[ i ] );
    }
   set_lin_coefs( f , std::move( coef ) , std::move( idx ) );
   return;
   }
  if( which == 3 ) {
   static_cast< BatteryUnitBlock * >( UBlock )->set_cost(
                              Block::MF_dbl_sp( k ) , Subset( nms ) , false );
   return;
   }
  auto cub = static_cast< ConversionUnitBlock * >( UBlock );
  if( which == 0 )
   cub->set_const_term( Block::MF_dbl_sp( k ) , Subset( nms ) , false );
  else
   if( which == 1 )
    cub->set_startup_costs( Block::MF_dbl_sp( k ) , Subset( nms ) , false );
   else
    cub->set_shutdown_costs( Block::MF_dbl_sp( k ) , Subset( nms ) , false );
  };

 static const char * const kind[] = { "the fixed costs" ,
                                      "the start-up costs" ,
                                      "the shut-down costs" ,
                                      "the costs of the battery" };
 LOG1( "changed " << tochange << " of " << kind[ which ] <<
       ( abstr ? " (a)" : "" ) << " - " );
 to_every_copy( kind[ which ] , [ & ]() { set( val ); } ,
                [ & ]() { set( old ); } , true );
 }

/*--------------------------------------------------------------------------*/

// -k 16384: raises by the setter the maximum power of a random generator of
// a ConversionUnitBlock at @p tochange instants, a range or a subset of
// them, to the original one plus up to half of its absolute value, or the
// kappa of a BatteryUnitBlock to the original one times a factor uniformly
// distributed in [ 1 , 1.5 ]; a change that a copy refuses (e.g., the kappa
// of a battery that follows a reference schedule) is made to none

static void change_unit_size( Index tochange )
{
 use_formulation( formulations.front() );
 if( dynamic_cast< ConversionUnitBlock * >( UBlock ) ) {
  const Index ng = max_power0.size();
  const Index g = std::min( Index( dis( rg ) * ng ) , ng - 1 );
  const auto nms = draw_instants( tochange );
  std::vector< double > val( tochange ) , old( tochange );
  for( Index i = 0 ; i < tochange ; ++i ) {
   const double mp = max_power0[ g ][ nms[ i ] ];
   old[ i ] = UBlock->get_max_power( nms[ i ] , g );
   val[ i ] = mp + 0.5 * dis( rg ) * std::abs( mp );
   }
  auto set = [ & ]( const std::vector< double > & k ) {
   static_cast< ConversionUnitBlock * >( UBlock )->set_maximum_power(
                         Block::MF_dbl_sp( k ) , g , Subset( nms ) , false );
   };
  LOG1( "changed " << tochange << " maximum powers of " << g << " - " );
  to_every_copy( "the maximum power" , [ & ]() { set( val ); } ,
                 [ & ]() { set( old ); } );
  return;
  }

 if( dynamic_cast< BatteryUnitBlock * >( UBlock ) ) {
  const std::vector< double > val = { kappa0 * ( 1 + 0.5 * dis( rg ) ) };
  const std::vector< double > old = { UBlock->get_kappa() };
  auto set = [ & ]( const std::vector< double > & k ) {
   static_cast< BatteryUnitBlock * >( UBlock )->set_kappa(
                                    Block::MF_dbl_sp( k ) , Range( 0 , 1 ) );
   };
  LOG1( "changed the kappa - " );
  to_every_copy( "the kappa" , [ & ]() { set( val ); } ,
                 [ & ]() { set( old ); } );
  }
 }

/*--------------------------------------------------------------------------*/

// compares what the 1st Solver, the reference, gave on each copy of
// the unit, i.e., the formulations with each other: they are the same unit,
// hence they must have the same optimum, up to the tolerance with which the
// Solver of each copy are compared [see SolveAll()], or be all infeasible or
// all unbounded; a reference that stopped before closing its gap (e.g., on a
// time limit) only gives an interval [ lb , fo ], which must contain the
// optimum of the others [see agree()]

static bool CrossCheck( const std::vector< Reading > & rd )
{
 if( rd.size() < 2 )
  return( true );

 bool all_hs = true;
 bool all_inf = true;
 bool all_unb = true;
 for( const auto & r : rd ) {
  all_hs &= r.hs;
  all_inf &= ( r.rtrn == Solver::kInfeasible );
  all_unb &= ( r.rtrn == Solver::kUnbounded );
  }

 bool ok = false;
 std::string verdict = "KO";
 if( all_hs ) {
  ok = true;
  for( const auto & r : rd )
   if( ! agree( r , rd.front() ) )
    ok = false;
  if( ok )
   verdict = "OK(f)";
  }
 else
  if( all_inf ) {
   ok = true; verdict = "OK(e)";
   }
  else
   if( all_unb ) {
    ok = true; verdict = "OK(u)";
    }

 std::vector< double > times;
 std::vector< std::string > tokens;
 std::vector< std::string > names;
 for( std::size_t k = 0 ; k < rd.size() ; ++k ) {
  times.push_back( rd[ k ].time );
  tokens.push_back( token( rd[ k ].hs , rd[ k ].rtrn , rd[ k ].fo ) );
  names.push_back( formulations[ k ].name );
  }
 print_instance_line( times , tokens ,
		      std::numeric_limits< double >::quiet_NaN() , verdict ,
		      std::numeric_limits< double >::quiet_NaN() , false ,
		      names );
 return( ok );
 }

/*--------------------------------------------------------------------------*/

// solves every copy of the unit with all its Solver, then compares the
// copies with each other and, if @p ref is not NaN, the 1st Solver of each
// with the optimum @p ref

static bool SolveCopies( double ref =
			 std::numeric_limits< double >::quiet_NaN() )
{
 bool ok = true;
 std::vector< Reading > rd( formulations.size() );
 for( std::size_t k = 0 ; k < formulations.size() ; ++k ) {
  use_formulation( formulations[ k ] );
  // with one copy the report stays the one of the Solver
  std::vector< std::string > names;
  if( formulations.size() > 1 )
   for( std::size_t s = 0 ;
	s < formulations[ k ].ub->get_registered_solvers().size() ; ++s )
    names.push_back( formulations[ k ].name + " S" + std::to_string( s ) );
  if( ! SolveAll( names , rd[ k ] ) )
   ok = false;
  }

 if( ! CrossCheck( rd ) )
  ok = false;
 ++n_estimates;  // right and wrong at alternate solves [see -k 32768]

 if( ! std::isnan( ref ) )
  for( std::size_t k = 0 ; k < rd.size() ; ++k )
   if( ! ( rd[ k ].hs && agree( rd[ k ] , { 0 , 0 , true , ref , ref } ) ) ) {
    std::cerr << "Error: " << formulations[ k ].name << " S0 gives "
	      << token( rd[ k ].hs , rd[ k ].rtrn , rd[ k ].fo )
	      << " but the optimum of the instance is " << fmt_obj( ref )
	      << std::endl;
    ok = false;
    }

 return( ok );
 }

/*--------------------------------------------------------------------------*/

int main( int argc , char **argv )
{
 // override the default terminate handler to print the exception message
 std::set_terminate( smspp_terminate );

 // reading command line parameters - - - - - - - - - - - - - - - - - - - - -
 // - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
 // standard params (instance positional + -S) are parsed by common_utils;
 // the test only appends its own knobs

 docopt_desc = "SMS++ UnitBlock Solver test.\n";
 round_opts = { 0 , 135 , 100 , 10 , 0.6 };
 add_round_options(
  "                                    1 fixed costs, 2 quadratic\n"
  "                                    coefficients, 4 linear\n"
  "                                    coefficients, 8 costs of the\n"
  "                                    operating rules of a nuclear\n"
  "                                    unit, 16 fix to 0 (m and d also\n"
  "                                    to 1) or free a Variable m, d\n"
  "                                    or delta of the rules, 32\n"
  "                                    modulation ramps, 64\n"
  "                                    availability, maximum power,\n"
  "                                    initial power or initial\n"
  "                                    up/down time, 128 also\n"
  "                                    via abstract representation,\n"
  "                                    256 negative costs of the\n"
  "                                    downward steps, of the deep\n"
  "                                    decreases and of the starts of\n"
  "                                    the downward modulations, via\n"
  "                                    the Objective, 512 costs of the\n"
  "                                    start-up tiers, 1024 start-up and\n"
  "                                    shut-down costs; of any unit,\n"
  "                                    2048 prices of the active power\n"
  "                                    and of the reserves via the\n"
  "                                    Objective, 4096 fix or free the\n"
  "                                    commitment (or the active power),\n"
  "                                    8192 costs of a conversion unit\n"
  "                                    or of a battery, 16384 maximum\n"
  "                                    power of a conversion unit or\n"
  "                                    kappa of a battery; 32768 the\n"
  "                                    other Solver given the value of\n"
  "                                    the 1st as an estimate, right and\n"
  "                                    wrong at alternate solves;\n"
  "                                    65536 the reduced costs of the\n"
  "                                    commitment each Solver writes,\n"
  "                                    against the 1st Solver with each\n"
  "                                    commitment fixed (-a)\n" );
 short_opts += "d:ua:fs:o:x:r:b:A:U:";
 const std::vector< option > my_opts = {
   { "sdcost"   , required_argument , nullptr , 'd' } ,
   { "mustrun"  , no_argument , nullptr , 'u' } ,
   { "accuracy" , required_argument , nullptr , 'a' } ,
   { "feasible" , no_argument , nullptr , 'f' } ,
   { "rescost"  , required_argument , nullptr , 's' } ,
   { "qcost"    , required_argument , nullptr , 'o' } ,
   { "fixmod"   , required_argument , nullptr , 'x' } ,
   { "ref"      , required_argument , nullptr , 'r' } ,
   { "beat"     , required_argument , nullptr , 'b' } ,
   { "dpaccuracy" , required_argument , nullptr , 'A' } ,
   { "unit"     , required_argument , nullptr , 'U' } };
 long_opts.insert( std::prev( long_opts.end() ) ,
                   my_opts.begin() , my_opts.end() );
 help += "  -d, --sdcost <v>                shut-down cost of the unit at\n"
         "                                  each instant, the instance\n"
         "                                  having none [0]\n"
         "  -u, --mustrun                   the unit is on at every instant,\n"
         "                                  as a generator PyPSA does not\n"
         "                                  commit\n"
         "  -a, --accuracy <v>              relative tolerance of the\n"
         "                                  comparison of the optima [1e-4]\n"
         "  -f, --feasible                  the schedule of each other\n"
         "                                  Solver must satisfy the rows of\n"
         "                                  the formulation\n"
         "  -s, --rescost <v>[,<w>]         cost of the primary (v) and\n"
         "                                  secondary (w, v if not given)\n"
         "                                  spinning reserves at each\n"
         "                                  instant, instead of the\n"
         "                                  instance's\n"
         "  -o, --qcost <v>                 the unit has reactive power,\n"
         "                                  priced at v at each instant\n"
         "  -x, --fixmod <k>                fixes to 0 one modulation\n"
         "                                  Variable out of k and to 1 the\n"
         "                                  one at the middle of the\n"
         "                                  horizon\n"
         "  -r, --ref <v>                   the optimum of the instance,\n"
         "                                  that the 1st Solver must give\n"
         "                                  at the first solve [none]\n"
         "  -b, --beat <k>                  the copies are solved every\n"
         "                                  k + 1 rounds of changes, whose\n"
         "                                  Modification reach the Solver\n"
         "                                  together [0]\n"
         "  -A, --dpaccuracy <v>            relative tolerance among the\n"
         "                                  Solver after the 1st that close\n"
         "                                  their gap [none]\n"
         "  -U, --unit <class>[,<k>]        the unit is the k-th [0]\n"
         "                                  UnitBlock of that class of the\n"
         "                                  UCBlock in the file\n";

 process_args( argc , argv , process_specific_arg );

 // the BlockSolverConfig (-S) and the BlockConfig (-B), which gives the
 // formulation of the unit (e.g., TUBCfg-T.txt), or the list of them (-F),
 // must be provided explicitly, the latter but for a unit of -U: the test
 // never falls back to a hardcoded default Configuration [see
 // get_formulations()]

 rg.seed( seed );  // seed the pseudo-random number generator

 // read the Block, once per formulation - - - - - - - - - - - - - - - - - -
 // - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
 // the formulation of each copy comes from its BlockConfig, and it is read
 // back, as the changes below depend on it: 0 3bin, 1 T, 2 pt, 3 DP, 4 SU,
 // 5 SD, 6 SUSD, +8 also Perspective Cuts

 // a unit out of a UCBlock (-U) needs no BlockConfig, the formulation of
 // a ThermalUnitBlock given none being T
 auto forms = get_formulations( ! unit_class.empty() );

 for( std::size_t k = 0 ; k < forms.configs.size() ; ++k ) {
  auto ub = read_unit( forms.configs[ k ] , forms.file );

  int f = 1;  // the T formulation, the one of a unit given no BlockConfig
  if( auto bc = ub->get_BlockConfig() )
   if( auto sc = dynamic_cast< SimpleConfiguration< int > * >(
					bc->f_static_variables_Configuration ) )
    f = sc->f_value;

  formulations.push_back( { ub , nullptr , f , std::to_string( k ) + ":" +
			    ( dynamic_cast< ThermalUnitBlock * >( ub )
			      ? formulation_name( f ) : ub->classname() ) } );
  }

 // save some original data of the unit - - - - - - - - - - - - - - - - - - -
 // they are the same in every copy

 use_formulation( formulations.front() );
 time_horizon = UBlock->get_time_horizon();
 save_unit_data();
 if( TUBlock ) {
  a.resize( time_horizon );
  b.resize( time_horizon );
  c.resize( time_horizon );
  // l.resize( time_horizon );
  u.resize( time_horizon );
  for( Index i = 0 ; i < time_horizon ; ++i ) {
   a[ i ] = TUBlock->get_quad_term( i );
   b[ i ] = TUBlock->get_linear_term( i );
   c[ i ] = TUBlock->get_const_term( i );
   // l[ i ] = TUBlock->get_operational_min_power( i );
   u[ i ] = TUBlock->get_operational_max_power( i );
   }
  }

 // attach the Solver(s) to each copy of the unit- - - - - - - - - - - - - - -
 // - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
 // do this by reading an appropriate BlockSolverConfig from file and
 // apply() it to the copy; note that the BlockSolverConfig is clear()-ed
 // and kept to do the cleanup at the end, hence each copy reads its own.
 // BSC may be a plain BlockSolverConfig or a meta-config
 // SimpleConfiguration< std::map< std::string , Configuration * > >;
 // s_config_Block() dispatches on the runtime type and clears the config(s)
 // for final cleanup.

 for( auto & v : formulations ) {
  v.bsc = solver_config_of( forms , &v - formulations.data() );
  s_config_Block( v.ub , v.bsc , sconf_file );

  if( v.ub->get_registered_solvers().size() < 2 ) {
   std::cout << std::endl << "too few Solver registered to the Block"
             << std::endl;
   exit( 1 );
   }
  }

 delete forms.owner;

 // first solver call - - - - - - - - - - - - - - - - - - - - - - - - - - - - 
 // - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

 LOG1( "First call: " );

 bool AllPassed = SolveCopies( RefObjective );
 Index n_solved = 1;

 // main loop - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
 // - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
 // now, for n_repeat times:
 // - up to n_change constant terms are changed
 // - up to n_change linear terms are changed
 // - up to n_change quadratic terms are changed
 // - up to n_change costs of the rules are changed
 // - a Variable of the rules is fixed or freed, up to n_change modulation
 //   ramps, availabilities, or the initial state are changed, and up to
 //   n_change costs of the rules are made negative [see -k]
 //
 // then the Solver are called to re-solve each copy of the unit. Each
 // change is drawn once and made to every copy, so that the pseudo-random
 // sequence, and therefore what each copy is asked, is that of a run with
 // that copy alone

 // the changes of the costs and of the data of a ThermalUnitBlock are made
 // only to one
 const bool thermal = ( TUBlock != nullptr );

 for( Index rep = 0 ; rep < n_repeat * ( skip_beat + 1 ) ; ) {
  if( ! AllPassed )
   break;

  LOG1( rep << ": ");

  // change fixed costs - - - - - - - - - - - - - - - - - - - - - - - - - - -
  if( ( wchg & 1 ) && thermal && ( dis( rg ) <= p_change ) )
   if( Index tochange = std::min( time_horizon ,
                                  Index( dis( rg ) * n_change ) ) ) {
    LOG1( "changed " << tochange << " fixed costs" );
    const auto chg = draw_change( tochange , fixed_cost );
    for( const auto & v : formulations ) {
     use_formulation( v );
     change_fixed_costs( chg );
     }
    }

  // change quadratic coefficients- - - - - - - - - - - - - - - - - - - - - -
  if( ( wchg & 2 ) && thermal && ( dis( rg ) <= p_change ) )
   if( Index tochange = std::min( time_horizon ,
                                  Index( dis( rg ) * n_change ) ) ) {
    LOG1( "changed " << tochange << " quadratic coeffs" );
    const auto chg = draw_change( tochange , quadratic_cost );
    for( const auto & v : formulations ) {
     use_formulation( v );
     change_quadratic_costs( chg );
     }
    }

  // change linear coefficients - - - - - - - - - - - - - - - - - - - - - - -
  // linear_cost() reads the current quadratic coefficients, which are the
  // same in every copy, from the first one
  if( ( wchg & 4 ) && thermal && ( dis( rg ) <= p_change ) )
   if( Index tochange = std::min( time_horizon ,
                                  Index( dis( rg ) * n_change ) ) ) {
    LOG1( "changed " << tochange << " linear coeffs" );
    use_formulation( formulations.front() );
    const auto chg = draw_change( tochange , linear_cost );
    for( const auto & v : formulations ) {
     use_formulation( v );
     change_linear_costs( chg );
     }
    }

  // change the costs of the operating rules- - - - - - - - - - - - - - - - -
  // each nonnegative, the original one scaled by a factor in [ 0 , 2 ]
  if( ( wchg & 8 ) && dynamic_cast< NuclearUnitBlock * >( TUBlock ) &&
      ( dis( rg ) <= p_change ) )
   if( Index tochange = std::min( time_horizon ,
                                  Index( dis( rg ) * n_change ) ) ) {
    // the three costs in turn, so that every run with three changes of
    // them changes each (the draw is kept, so that the next ones are as
    // they were)
    dis( rg );
    const int which = int( n_rule_chg++ % 3 );
    LOG1( "changed " << tochange << " costs of the rules (" << which <<
          ")" );
    use_formulation( formulations.front() );
    rule_kind = which;
    const auto chg = draw_change( tochange , rule_cost );
    for( const auto & v : formulations ) {
     use_formulation( v );
     change_rule_costs( chg , which );
     }
    }

  // the changes of what the Solver have seen when they were attached, each
  // of a nuclear unit but those of the thermal data; each is drawn once and
  // made to every copy, or to none if one refuses it [see to_every_copy()]
  const bool nuclear =
   ( dynamic_cast< NuclearUnitBlock * >( TUBlock ) != nullptr );

  // fix to 0, or free again, a Variable of the rules- - - - - - - - - - - - -
  if( ( wchg & 16 ) && nuclear && ( dis( rg ) <= p_change ) )
   change_rule_fixing();

  // change the modulation ramps- - - - - - - - - - - - - - - - - - - - - - -
  if( ( wchg & 32 ) && nuclear && ( dis( rg ) <= p_change ) )
   if( Index tochange = std::min( time_horizon ,
                                  Index( dis( rg ) * n_change ) ) )
    change_modulation_ramps( tochange );

  // change the thermal data- - - - - - - - - - - - - - - - - - - - - - - - -
  if( ( wchg & 64 ) && thermal && ( dis( rg ) <= p_change ) )
   if( Index tochange = std::min( time_horizon ,
                                  Index( dis( rg ) * n_change ) ) )
    change_thermal_data( tochange );

  // negative costs of the rules- - - - - - - - - - - - - - - - - - - - - - -
  if( ( wchg & 256 ) && nuclear && ( dis( rg ) <= p_change ) )
   if( Index tochange = std::min( time_horizon ,
                                  Index( dis( rg ) * n_change ) ) )
    change_rule_costs_negative( tochange );

  // change the costs of the start-up tiers - - - - - - - - - - - - - - - - -
  if( ( wchg & 512 ) && thermal && ( dis( rg ) <= p_change ) )
   change_tier_costs();

  // change the start-up and shut-down costs- - - - - - - - - - - - - - - - -
  if( ( wchg & 1024 ) && thermal && ( dis( rg ) <= p_change ) )
   if( Index tochange = std::min( time_horizon ,
                                  Index( dis( rg ) * n_change ) ) )
    change_susd_costs( tochange );

  // the prices of the active power and of the reserves- - - - - - - - - - -
  if( ( wchg & 2048 ) && ( dis( rg ) <= p_change ) )
   if( Index tochange = std::min( time_horizon ,
                                  Index( dis( rg ) * n_change ) ) )
    change_prices( tochange );

  // fix or free the commitment, or the active power- - - - - - - - - - - - -
  if( ( wchg & 4096 ) && ( dis( rg ) <= p_change ) )
   change_unit_fixing();

  // the costs of the unit by its setters- - - - - - - - - - - - - - - - - - -
  if( ( wchg & 8192 ) && ( dis( rg ) <= p_change ) )
   if( Index tochange = std::min( time_horizon ,
                                  Index( dis( rg ) * n_change ) ) )
    change_unit_costs( tochange );

  // the maximum power, or the kappa, of the unit by its setters- - - - - - -
  if( ( wchg & 16384 ) && ( dis( rg ) <= p_change ) )
   if( Index tochange = std::min( time_horizon ,
                                  Index( dis( rg ) * n_change ) ) )
    change_unit_size( tochange );

  // finally, re-solve the problems- - - - - - - - - - - - - - - - - - - - -
  // ... every skip_beat + 1 rounds

  if( ! ( ++rep % ( skip_beat + 1 ) ) ) {
   if( ! SolveCopies() )
    AllPassed = false;
   ++n_solved;
   }
  #if( LOG_LEVEL >= 1 )
  else
   std::cout << std::endl;
  #endif

  }  // end( main loop )- - - - - - - - - - - - - - - - - - - - - - - - - - -
     // - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

 // a change valid by construction refused; the others, which the setters
 // may refuse, are counted
 if( copy_error )
  AllPassed = false;
 for( const auto & [ kind , n ] : copy_count )
  if( n.second )
   std::cout << "the changes of " << kind << ": " << n.first << " made, " <<
             n.second << " refused" << std::endl;

 // with several copies, which formulations have been compared, and how many
 // times
 // the penalties of the single fixings compared [see -k 65536]
 if( wchg & 65536 )
  std::cout << "penalties of the single fixings: " << n_pen_checked
	    << " compared, " << n_pen_wrong << " wrong, " << n_pen_none
	    << " solves of a Solver that wrote only 0" << std::endl;

 if( AllPassed && ( formulations.size() > 1 ) ) {
  std::cout << "formulations";
  for( const auto & v : formulations )
   std::cout << " " << v.name;
  std::cout << " agree in " << n_solved << " solves" << std::endl;
  }

 if( AllPassed )
  std::cout << GREEN( All tests passed!! ) << std::endl;
 else
  std::cout << RED( Shit happened!! ) << std::endl;

 // destroy objects and vectors - - - - - - - - - - - - - - - - - - - - - - - 
 // - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

 for( auto & v : formulations ) {
  // apply() the clear()-ed BlockSolverConfig (or meta-config) to cleanup
  // Solver, then delete it and the copy of the unit
  s_config_Block( v.ub , v.bsc );
  delete( v.bsc );
  delete( v.ub );
  }

 // terminate - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
 // - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

 return( AllPassed ? 0 : 1 );

 }  // end( main )

/*--------------------------------------------------------------------------*/
/*-------------------------- File test_tudps.cpp ---------------------------*/
/*--------------------------------------------------------------------------*/
