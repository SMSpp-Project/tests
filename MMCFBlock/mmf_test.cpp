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
 *                   < instance.nc4 >
 *
 * gap is the tolerance of the comparison, relative to max( 1 , rate )
 * (1e-6 by default); with -w, the rates of the i-th Solver are written to
 * prefix.i, one per line.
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
#else
#include "MMCFMaxMinSolver.h"

#include "common_utils.h"

#include "BlockSolverConfig.h"
#endif

#include <chrono>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>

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

bool process_specific_arg( int opt )
{
 switch( opt ) {
  case( 'a' ): ref_file = optarg;        return( true );
  case( 'g' ): gap = std::atof( optarg ); return( true );
  case( 'w' ): out_prefix = optarg;      return( true );
  default:                               return( false );
  }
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
 short_opts += "a:g:w:";
 const std::vector< option > my_opts = {
   { "rates" , required_argument , nullptr , 'a' } ,
   { "gap"   , required_argument , nullptr , 'g' } ,
   { "write" , required_argument , nullptr , 'w' } };
 long_opts.insert( std::prev( long_opts.end() ) ,
                   my_opts.begin() , my_opts.end() );
 help += "  -a, --rates <file>              the reference rates\n"
         "  -g, --gap <x>                   relative tolerance [1e-6]\n"
         "  -w, --write <prefix>            rates of Solver i to prefix.i\n";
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
  const bool same = ( st == Solver::kOK ) && sized && ( err <= gap );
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

 s_config_Block( blk , bsc );
 delete bsc;
 delete blk;

 return( ok ? 0 : 1 );

 }  // end( main )

/*--------------------------------------------------------------------------*/
/*------------------------ End File mmf_test.cpp ---------------------------*/
/*--------------------------------------------------------------------------*/
