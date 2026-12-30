/*--------------------------------------------------------------------------*/
/*--------------------------- File mmf_test.cpp ----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * Main for testing MMCFMaxMinSolver: an MMCFBlock is read out of a netCDF
 * file, every Solver of the BlockSolverConfig of -S computes the max-min
 * fair rates of its pairs of an origin and a destination, and the rates
 * are compared with those of the reference file of -a (one rate per line,
 * in the order of MMCFMaxMinSolver::get_rates()), computed by some other
 * code; the number of Linear Programs, the iterations of the inner
 * Solver and the wall-clock time of compute() are printed. A Solver whose
 * inner Solver is not in this build is skipped.
 *
 * Usage:
 *
 *   MMCFMaxMin_test -S solvercfg -a rates [-g gap] [-w prefix]
 *                   [-k checkcfg [-q levels]] < instance.nc4 >
 *
 * gap is the tolerance of the comparison, relative to max( 1 , rate )
 * (1e-6 by default); with -w, the rates of the i-th Solver are written to
 * prefix.i, one per line.
 *
 * With -k, checkcfg is the ComputeConfig of an MMCFMaxMinSolver with the
 * linear algorithm (MMFCfg.txt), the checker, which is not registered to
 * the MMCFBlock and is only asked max_level(), the Linear Program of the
 * linear method with some pairs fixed, to check each run level by level,
 * with lambda = dblLevelTol of the Solver checked, t each of its levels,
 * Delta its gap and kappa = 2: (1) with the pairs whose rate is below
 * t ( 1 - 1e-9 ) fixed at max{ 0 , rate - lambda max{ 1 , rate } }, the
 * value is at least t - 1e-9 max{ 1 , t }, i.e., t is routable given the
 * previous levels; (2) with those pairs fixed at their exact rate and those
 * with demand below b = t + max{ kappa lambda max{ 1 , t } , Delta +
 * lambda max{ 1 , t } } fixed at their demand, the value is at most b, or
 * at most b + lambda sum max{ 1 , rate } over the pairs below if the exact
 * rates are not routable and the Linear Program is solved again with them
 * lowered by lambda max{ 1 , rate } ("relaxed"), i.e., t is within lambda
 * of its max-min value, which is not checked ("demand only") if no pair
 * has rate t and demand above it; (3) with all the pairs fixed at
 * max{ 0 , rate - lambda max{ 1 , rate } }, the Linear Program is not
 * empty. A run that does not end is INCOMPLETE and fails the check. The
 * check is binding for a Solver with intSearch 2 and dblNewtonAcc > 0,
 * whose result is then right if it ends with kOK, has rates of the right
 * size and passes the check, the distance from the rates of -a being only
 * printed; for the others it is only printed. With -q, levels is a list of
 * levels (from 0, separated by commas) that a binding Solver has to fail
 * exactly, the rest of the check passing ("expected FAIL"). If the build
 * has no Solver of the checker, or the instance is one it rejects, the
 * check is skipped. A Solver with intNewtonArchive and dblNewtonSigma
 * positive has to reject no certificate and, with a LagrangianDualSolver
 * inside that has solved at least twice, to have moved some entry of the
 * global pools to the new deficits [see LagBFunction::get_pool_moved()].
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

// the SMS++ classes from the C++20 modules if SMSPP_TESTS_IMPORT is defined
// [see SMSpp_TESTS_IMPORT in CMakeLists.txt of the tests], else from the
// headers
#ifdef SMSPP_TESTS_IMPORT
#include "common_utils.h"
import smspp;
import smspp.mmcfblock;
#if defined( HAVE_LagrangianDualSolver )
import smspp.lagrangiandualsolver;
#endif
#else
#include "MMCFMaxMinSolver.h"

#include "common_utils.h"

#include "BlockSolverConfig.h"

#if defined( HAVE_LagrangianDualSolver )
#include "FRealObjective.h"

#include "LagBFunction.h"

#include "LagrangianDualSolver.h"
#endif
#endif

#include <algorithm>
#include <chrono>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

/*--------------------------------------------------------------------------*/
/*-------------------------------- USING -----------------------------------*/
/*--------------------------------------------------------------------------*/

using namespace SMSpp_di_unipi_it;

using Index = Block::Index;

/*--------------------------------------------------------------------------*/
/*------------------------------ FUNCTIONS ---------------------------------*/
/*--------------------------------------------------------------------------*/

namespace {

std::string ref_file;
std::string out_prefix;
double gap = 1e-6;
std::string check_cfg;           ///< the ComputeConfig of the checker (-k)
std::vector< Index > expect_fail;  ///< the levels expected to fail (-q)
bool expect = false;             ///< true if -q is given

bool process_specific_arg( int opt )
{
 switch( opt ) {
  case( 'a' ): ref_file = optarg;        return( true );
  case( 'g' ): gap = std::atof( optarg ); return( true );
  case( 'w' ): out_prefix = optarg;      return( true );
  case( 'k' ): check_cfg = optarg;       return( true );
  case( 'q' ): {
   expect = true;
   std::istringstream is( optarg );
   for( std::string l ; std::getline( is , l , ',' ) ; )
    if( ! l.empty() )
     expect_fail.push_back( Index( std::stoul( l ) ) );
   return( true );
   }
  default:                               return( false );
  }
 }

/*--------------------------------------------------------------------------*/

/// the check of -k of the run of \p mms, ended with status \p st
/** One line per level and a final one, prefixed by \p pre; returns true
 * if the run is complete, (3) passes and the levels that fail are those of
 * -q (none without it). */

bool check_run( MMCFMaxMinSolver * mms , int st , MMCFMaxMinSolver * chk ,
                const std::string & pre )
{
 using MMS = MMCFMaxMinSolver;
 const double lam = mms->get_dbl_par( MMS::dblLevelTol );
 const double kappa = 2;
 const auto & rate = mms->get_rates();
 const auto & lev = mms->get_levels();
 const auto & dlt = mms->get_level_gaps();
 const auto & dem = mms->get_demands();
 const auto & how = mms->get_level_closings();
 const Index np = dem.size();
 const bool complete = ( ( st == Solver::kOK ) ||
                         ( st == Solver::kLowPrecision ) ) &&
                       ( rate.size() == np );
 auto big = []( double x ) { return( std::max( 1.0 , x ) ); };
 auto low = [ & ]( Index h ) {
  return( std::max( 0.0 , rate[ h ] - lam * big( rate[ h ] ) ) );
  };

 std::vector< Index > failed;
 Index nforced = 0 , nfb = 0 , nrel = 0;
 if( complete )
  for( Index i = 0 ; i < lev.size() ; ++i ) {
   const double t = lev[ i ];
   const double d = ( i < dlt.size() ) ? dlt[ i ] : 0;

   // (1) t is routable given the pairs below, with their losses
   std::vector< bool > fix( np , false );
   std::vector< double > r( np , 0 );
   for( Index h = 0 ; h < np ; ++h )
    if( rate[ h ] < t * ( 1 - 1e-9 ) ) {
     fix[ h ] = true;
     r[ h ] = low( h );
     }
   const double t1 = chk->max_level( r , fix );
   const bool ok1 = ( t1 >= t - 1e-9 * big( t ) );

   // (2) t is within lambda of the max-min value given the exact rates
   // below, the pairs with demand below the bound at their demand
   const double b = t + std::max( kappa * lam * big( t ) ,
                                  d + lam * big( t ) );
   bool demand_only = true;
   for( Index h = 0 ; h < np ; ++h )
    if( ( std::abs( rate[ h ] - t ) <= 1e-9 * big( t ) ) &&
        ( dem[ h ] > t * ( 1 + 1e-9 ) ) )
     demand_only = false;
   double t2 = 0;
   bool relaxed = false;
   bool ok2 = true;
   if( ! demand_only ) {
    double slack = 0;
    for( Index h = 0 ; h < np ; ++h ) {
     fix[ h ] = false;
     r[ h ] = 0;
     if( rate[ h ] < t * ( 1 - 1e-9 ) ) {
      fix[ h ] = true;
      r[ h ] = rate[ h ];
      slack += lam * big( rate[ h ] );
      }
     else
      if( dem[ h ] < b ) {
       fix[ h ] = true;
       r[ h ] = dem[ h ];
       }
     }
    t2 = chk->max_level( r , fix );
    double bnd = b;
    if( t2 == - Inf< double >() ) {
     relaxed = true;
     for( Index h = 0 ; h < np ; ++h )
      if( rate[ h ] < t * ( 1 - 1e-9 ) )
       r[ h ] = low( h );
     t2 = chk->max_level( r , fix );
     bnd += slack;
     }
    ok2 = ( t2 <= bnd );
    }

   const auto c = ( i < how.size() ) ? how[ i ] : MMS::eClosed;
   nforced += ( c == MMS::eForced );
   nfb += ( c == MMS::eFallback ) || ( c == MMS::eFallbackRelaxed );
   nrel += ( c == MMS::eFallbackRelaxed );
   const bool ok = ok1 && ok2;
   if( ! ok )
    failed.push_back( i );
   std::cout << pre << "check: level " << i << " " << t << " " << t1
             << " (1) " << ( demand_only ? 0 : t2 ) << " (2) "
             << ( demand_only ? "demand only" :
                  ( relaxed ? "relaxed" : "exact" ) )
             << " bound " << b << " " << ( ok ? "ok" : "FAIL" )
             << ( c == MMS::eForced ? " forced" :
                  ( c == MMS::eFallback ? " fallback" :
                    ( c == MMS::eFallbackRelaxed ? " fallback relaxed" :
                      "" ) ) )
             << std::endl;
   }

 // (3) all the rates together, with their losses
 bool final_ok = false;
 if( complete ) {
  std::vector< double > r( np );
  for( Index h = 0 ; h < np ; ++h )
   r[ h ] = low( h );
  const std::vector< bool > all( np , true );
  final_ok = std::isfinite( chk->max_level( r , all ) );
  }

 const bool levels_ok = expect ? ( failed == expect_fail ) : failed.empty();
 std::cout << pre << "check: " << ( complete ? "complete" : "INCOMPLETE" )
           << " levels " << lev.size() << " forced " << nforced
           << " fallback " << nfb << " relaxed " << nrel << " final "
           << ( final_ok ? "ok" : "FAIL" );
 if( expect && levels_ok && ( ! failed.empty() ) )
  std::cout << " expected FAIL";
 std::cout << std::endl;
 return( complete && final_ok && levels_ok );
 }

/*--------------------------------------------------------------------------*/

/// the entries moved and deleted in the global pools of the components
/** Those of the LagBFunction of the Lagrangian dual of the inner Solver of
 * \p mms, if it is a LagrangianDualSolver, and in \p follow whether the
 * global pool of any of them follows the sides (intPoolSides); false if it
 * is not. */

bool pool_counts( MMCFMaxMinSolver * mms , unsigned long & moved ,
                  unsigned long & purged , bool & follow )
{
 moved = purged = 0;
 follow = false;
#if defined( HAVE_LagrangianDualSolver )
 auto lds = dynamic_cast< LagrangianDualSolver * >( mms->get_inner_Solver() );
 if( ( ! lds ) || ( ! lds->get_inner_Solver() ) ||
     ( ! lds->get_inner_Solver()->get_Block() ) )
  return( false );
 for( auto sb : lds->get_inner_Solver()->get_Block()->get_nested_Blocks() )
  if( auto o = dynamic_cast< FRealObjective * >( sb->get_objective() ) )
   if( auto lbf = dynamic_cast< LagBFunction * >( o->get_function() ) ) {
    moved += lbf->get_pool_moved();
    purged += lbf->get_pool_purged();
    follow |= ( lbf->get_int_par( LagBFunction::intPoolSides ) != 0 );
    }
 return( true );
#else
 return( false );
#endif
 }

}  // end( anonymous namespace )

/*--------------------------------------------------------------------------*/
/*--------------------------------- MAIN -----------------------------------*/
/*--------------------------------------------------------------------------*/

int main( int argc , char ** argv )
{
 docopt_desc = "SMS++ MMCFMaxMinSolver test.\n";
 override_short_opt( 'E' );
 override_short_opt( 'R' );
 short_opts += "a:g:w:k:q:";
 const std::vector< option > my_opts = {
   { "rates" , required_argument , nullptr , 'a' } ,
   { "gap"   , required_argument , nullptr , 'g' } ,
   { "write" , required_argument , nullptr , 'w' } ,
   { "check" , required_argument , nullptr , 'k' } ,
   { "check-expect" , required_argument , nullptr , 'q' } };
 long_opts.insert( std::prev( long_opts.end() ) ,
                   my_opts.begin() , my_opts.end() );
 help += "  -a, --rates <file>              the reference rates\n"
         "  -g, --gap <x>                   relative tolerance [1e-6]\n"
         "  -w, --write <prefix>            rates of Solver i to prefix.i\n"
         "  -k, --check <cfg>               check each level with the\n"
         "                                  MMCFMaxMinSolver of cfg\n"
         "  -q, --check-expect <levels>     the levels that have to fail\n";
 process_args( argc , argv , process_specific_arg );
 require_solver_config();

 std::vector< double > ref;
 {
  std::ifstream f( ref_file );
  if( ! f.is_open() ) {
   std::cerr << argv[ 0 ] << ": cannot open the rates " << ref_file
             << std::endl;
   return( 1 );
   }
  for( double r ; f >> r ; )
   ref.push_back( r );
  }

 auto blk = dynamic_cast< MMCFBlock * >( Block::deserialize( filename ) );
 if( ! blk ) {
  std::cerr << filename << " holds no MMCFBlock" << std::endl;
  return( 1 );
  }
 blk->generate_abstract_variables();

 auto bsc = Configuration::deserialize( sconf_file );
 if( ! bsc ) {
  std::cerr << "cannot load the BlockSolverConfig " << sconf_file
            << std::endl;
  return( 1 );
  }
 s_config_Block( blk , bsc , sconf_file );
 apply_solver_verbosity( blk );

 std::cout << std::setprecision( 10 );

 // the checker of -k, not registered to the Block, whose Linear Program is
 // built at the first max_level(), which says if it can be
 MMCFMaxMinSolver * chk = nullptr;
 if( ! check_cfg.empty() ) {
  auto cc = dynamic_cast< ComputeConfig * >(
                                    Configuration::deserialize( check_cfg ) );
  if( ! cc ) {
   std::cerr << "cannot load the ComputeConfig " << check_cfg << std::endl;
   return( 1 );
   }
  chk = dynamic_cast< MMCFMaxMinSolver * >(
                              Solver::new_Solver( "MMCFMaxMinSolver" ) );
  chk->set_ComputeConfig( cc );
  delete cc;
  chk->set_Block( blk );
  std::string why;
  try {
   if( std::isnan( chk->max_level( {} , {} ) ) )
    why = "no Solver of " +
          chk->get_str_par( MMCFMaxMinSolver::strInnerBSC ) +
          " in this build";
   }
  catch( const std::invalid_argument & e ) {
   why = e.what();
   }
  if( ! why.empty() ) {
   std::cout << filename << " | check skipped: " << why << std::endl;
   chk->set_Block( nullptr );
   delete chk;
   chk = nullptr;
   }
  }
 bool ok = true;
 Index i = 0;
 for( auto s : blk->get_registered_solvers() ) {
  auto mms = dynamic_cast< MMCFMaxMinSolver * >( s );
  if( ! mms ) {
   std::cerr << "Solver " << i << " is not an MMCFMaxMinSolver"
             << std::endl;
   ok = false;
   ++i;
   continue;
   }
  const auto start = std::chrono::steady_clock::now();
  const int st = mms->compute();
  const std::chrono::duration< double > time =
   std::chrono::steady_clock::now() - start;
  if( ( st == Solver::kError ) && ( ! mms->get_inner_Solver() ) ) {
   std::cout << filename << " | Solver " << i << ": no inner Solver of "
             << mms->get_str_par( MMCFMaxMinSolver::strInnerBSC )
             << " in this build, skipped" << std::endl;
   ++i;
   continue;
   }

  double err = 0;
  const auto & rate = mms->get_rates();
  const bool sized = rate.size() == ref.size();
  if( ( st == Solver::kOK ) && sized )
   for( Index k = 0 ; k < ref.size() ; ++k )
    err = std::max( err , std::abs( rate[ k ] - ref[ k ] ) /
                          std::max( 1.0 , std::abs( ref[ k ] ) ) );

  // the check of -k, binding for the inexact Newton method, whose levels
  // within dblLevelTol may give rates a bit off those of -a
  const std::string pre = filename + " | Solver " + std::to_string( i ) +
                          " ";
  const bool binding =
   ( mms->get_int_par( MMCFMaxMinSolver::intSearch ) == 2 ) &&
   ( mms->get_dbl_par( MMCFMaxMinSolver::dblNewtonAcc ) > 0 );
  bool checked = true;
  if( chk )
   checked = check_run( mms , st , chk , pre );
  bool same = binding ? ( ( st == Solver::kOK ) && sized && checked ) :
                        ( ( st == Solver::kOK ) && sized && ( err <= gap ) );

  // the certificates and the global pools of the inexact Newton method
  if( ( mms->get_int_par( MMCFMaxMinSolver::intNewtonArchive ) > 0 ) &&
      ( mms->get_dbl_par( MMCFMaxMinSolver::dblNewtonSigma ) > 0 ) ) {
   const Index rej = mms->get_rejected_certificates();
   unsigned long moved , purged;
   bool follow;
   const bool lds = pool_counts( mms , moved , purged , follow );
   std::cout << pre << "rejected certificates " << rej;
   if( lds )
    std::cout << ", global pools " << moved << " entries moved to the new "
              << "sides, " << purged << " deleted";
   std::cout << std::endl;
   same &= ( rej == 0 );
   if( lds && follow && ( mms->get_num_LP() >= 2 ) )
    same &= ( moved > 0 );
   }
  if( ( st == Solver::kOK ) && ( ! out_prefix.empty() ) ) {
   std::ofstream o( out_prefix + "." + std::to_string( i ) );
   o.precision( 17 );
   for( auto r : rate )
    o << r << std::endl;
   }
  ok &= same;
  std::cout << filename << " | Solver " << i << " (intSearch "
            << mms->get_int_par( MMCFMaxMinSolver::intSearch )
            << ", intScratch "
            << mms->get_int_par( MMCFMaxMinSolver::intScratch ) << ", "
            << mms->get_str_par( MMCFMaxMinSolver::strInnerBSC )
            << "): status " << st << ", " << mms->get_num_LP() << " LP, "
            << mms->get_levels().size() << " linear steps, "
            << mms->get_elapsed_iterations() << " iterations, "
            << "max error " << err << ", time " << time.count() << " s -> "
            << ( same ? "OK" : "KO" )
            << std::endl;
  ++i;
  }

 if( chk ) {
  chk->set_Block( nullptr );
  delete chk;
  }

 s_config_Block( blk , bsc );
 delete bsc;
 delete blk;

 return( ok ? 0 : 1 );

 }  // end( main )

/*--------------------------------------------------------------------------*/
/*------------------------ End File mmf_test.cpp ---------------------------*/
/*--------------------------------------------------------------------------*/
