/*--------------------------------------------------------------------------*/
/*--------------------------- File nd_test.cpp -----------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * Main for testing MMCFNetworkDesignBlock: the same instance of the
 * Multicommodity Min-Cost Flow Network Design problem is solved in the
 * monolithic formulation, typically by a MILPSolver, and in the Benders one,
 * typically by a MILPSolver whose lazy-constraint callback separates the
 * Benders cuts out of a LagrangianDualSolver of the hidden copy of the
 * MMCFBlock, and the two optimal values are compared. Then, for some random
 * y, the value of the Benders cut at y is compared with the cost of the flow
 * at y, i.e., the value of the monolithic formulation with the y fixed
 * minus the fixed costs: the cut must never be above it, and it should be
 * close to it. Each further formulation (e.g., the arc one, as a MILP) is
 * solved by the first of its Solver, whose optimal value must be the one of
 * the monolithic formulation; each other Solver of it gives a lower bound
 * [see Solver::get_lb()] (e.g., a LagrangianDualSolver of the separable
 * formulation), which must not be above that and must be the one of the
 * second Solver.
 *
 * Usage:
 *
 *   MMCFND_test -F formulations [-t frmt] [-r samples] [-e seed] [-g gap]
 *               < instance >
 *
 * formulations is the list of the formulations [see read_formulations()],
 * each a pair of its BlockConfig and its BlockSolverConfig, the first two
 * being the monolithic and the Benders ones in any order, frmt is the format of MMCFBlock::load()
 * ('s' for the Canad instances, the default), gap the relative tolerance of
 * the comparisons (1e-5 by default).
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
#include "MMCFNetworkDesignBlock.h"

#include "common_utils.h"

#include "BlockSolverConfig.h"
#include "Solver.h"
#endif

#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>

/*--------------------------------------------------------------------------*/
/*-------------------------------- USING -----------------------------------*/
/*--------------------------------------------------------------------------*/

using namespace SMSpp_di_unipi_it;

using Index = Block::Index;

/*--------------------------------------------------------------------------*/
/*------------------------------ FUNCTIONS ---------------------------------*/
/*--------------------------------------------------------------------------*/

namespace {

/// loads the instance in a MMCFNetworkDesignBlock, with its BlockConfig and
/// BlockSolverConfig read from file

MMCFNetworkDesignBlock * build( const std::string & inst , char frmt ,
				Configuration * bc , Configuration * sc )
{
 auto blk = new MMCFNetworkDesignBlock;
 std::ifstream f( inst );
 if( ! f.is_open() )
  throw( std::invalid_argument( "cannot open " + inst ) );
 blk->load( f , frmt );

 b_config_Block( blk , bc , fconf_file );

 blk->generate_abstract_variables();
 blk->generate_abstract_constraints();
 blk->generate_objective();

 auto bsc = dynamic_cast< BlockSolverConfig * >( sc );
 if( ! bsc )
  throw( std::invalid_argument( fconf_file + " has a BlockSolverConfig that "
                                "is not" ) );
 bsc->apply( blk );
 delete bsc;
 apply_solver_verbosity( blk );  // the logs of -v

 if( blk->get_registered_solvers().empty() )
  throw( std::logic_error( "no Solver for the MMCFNetworkDesignBlock" ) );
 return( blk );
 }

/*--------------------------------------------------------------------------*/

bool close( double a , double b , double gap ) {
 return( std::isfinite( a ) && std::isfinite( b ) &&
         ( std::abs( a - b ) <= gap * std::max( 1.0 , std::abs( b ) ) ) );
 }

/*--------------------------------------------------------------------------*/

void cleanup( MMCFNetworkDesignBlock * blk ) {
 blk->unregister_Solvers( true );  // and deletes them
 delete blk;
 }

/*--------------------------------------------------------------------------*/

char frmt = 's';
int samples = 5 , seed = 0;
double gap = 1e-5;

bool process_specific_arg( int opt )
{
 switch( opt ) {
  case( 't' ): frmt = optarg[ 0 ];          return( true );
  case( 'r' ): samples = std::atoi( optarg ); return( true );
  case( 'e' ): seed = std::atoi( optarg );    return( true );
  case( 'g' ): gap = std::atof( optarg );     return( true );
  default:                                    return( false );
  }
 }

}  // end( anonymous namespace )

/*--------------------------------------------------------------------------*/
/*--------------------------------- MAIN -----------------------------------*/
/*--------------------------------------------------------------------------*/

int main( int argc , char ** argv )
{
 docopt_desc = "SMS++ MMCFNetworkDesignBlock test.\n";
 // the formulations are compared within -g: no -E, no -R
 override_short_opt( 'E' );
 override_short_opt( 'R' );
 short_opts += "t:r:e:g:";
 const std::vector< option > my_opts = {
   { "type"    , required_argument , nullptr , 't' } ,
   { "samples" , required_argument , nullptr , 'r' } ,
   { "seed"    , required_argument , nullptr , 'e' } ,
   { "gap"     , required_argument , nullptr , 'g' } };
 long_opts.insert( std::prev( long_opts.end() ) ,
                   my_opts.begin() , my_opts.end() );
 help += "  -t, --type <c>                  format of the instance [s]\n"
         "  -r, --samples <n>               the y at which the Benders cut\n"
         "                                  is checked [5]\n"
         "  -e, --seed <n>                  seed of the y [0]\n"
         "  -g, --gap <x>                   relative tolerance [1e-5]\n"
         "\n"
         "The formulations (-F) are pairs of a BlockConfig and a\n"
         "BlockSolverConfig, the monolithic and the Benders ones first.\n";
 process_args( argc , argv , process_specific_arg );
 const std::string inst( filename );

 auto forms = get_formulations();
 if( forms.configs.size() < 2 ) {
  std::cerr << argv[ 0 ] << ": the formulations are at least two"
            << std::endl;
  return( 1 );
  }

 std::cout << std::setprecision( 10 );
 bool ok = true;

 // the two formulations, the monolithic one and the Benders one - - - - - -
 auto f0 = build( inst , frmt , forms.configs[ 0 ] ,
                  solver_config_of( forms , 0 ) );
 auto f1 = build( inst , frmt , forms.configs[ 1 ] ,
                  solver_config_of( forms , 1 ) );
 std::vector< MMCFNetworkDesignBlock * > others;
 for( Index i = 2 ; i < forms.configs.size() ; ++i )
  others.push_back( build( inst , frmt , forms.configs[ i ] ,
                           solver_config_of( forms , i ) ) );
 delete forms.owner;
 const bool first_mono =
  f0->get_formulation() == MMCFNetworkDesignBlock::kMonolithic;
 auto mono = first_mono ? f0 : f1;
 auto bend = first_mono ? f1 : f0;
 if( ( mono->get_formulation() != MMCFNetworkDesignBlock::kMonolithic ) ||
     ( bend->get_formulation() != MMCFNetworkDesignBlock::kBenders ) ) {
  std::cerr << "the BlockConfig give the wrong formulations" << std::endl;
  return( 1 );
  }

 auto smono = mono->get_registered_solvers().front();
 auto sbend = bend->get_registered_solvers().front();

 const int st1 = smono->compute();
 const double v1 = smono->get_var_value();
 std::cout << inst << " | mono = " << v1 << " (" << st1 << ")" << std::endl;
 const int st2 = sbend->compute();
 const double v2 = sbend->get_var_value();
 const bool same = ( st1 == Solver::kOK ) && ( st2 == Solver::kOK ) &&
                   close( v2 , v1 , gap );
 ok &= same;
 std::cout << inst << " | Benders = " << v2 << " (" << st2 << ") -> "
           << ( same ? "OK" : "KO" ) << std::endl;

 // the further formulations: the first of their Solver gives the optimum,
 // each other one a lower bound, the same as the second one- - - - - - - -
 for( auto blk : others ) {
  auto it = blk->get_registered_solvers().begin();
  const auto end = blk->get_registered_solvers().end();
  const int st = ( *it )->compute();
  const double v = ( *it )->get_var_value();
  const bool eq = ( st1 == Solver::kOK ) && ( st == Solver::kOK ) &&
                  close( v , v1 , gap );
  ok &= eq;
  std::cout << inst << " | formulation " << blk->get_formulation() << " = "
            << v << " (" << st << ") -> " << ( eq ? "OK" : "KO" )
            << std::endl;

  double lb0 = 0;
  for( Index i = 2 ; ++it != end ; ++i ) {
   const int stb = ( *it )->compute();
   const double lb = ( *it )->get_lb();
   if( i == 2 )
    lb0 = lb;
   const bool bnd = ( stb == Solver::kOK ) && std::isfinite( lb ) &&
                    ( lb <= v1 + gap * std::max( 1.0 , std::abs( v1 ) ) ) &&
                    close( lb , lb0 , gap );
   ok &= bnd;
   std::cout << "  Solver " << i << ": bound = " << lb << " ("
             << stb << ", " << ( *it )->get_elapsed_iterations()
             << " iterations) -> " << ( bnd ? "OK" : "KO" ) << std::endl;
   }
  cleanup( blk );
  }

 // the cuts at random y- - - - - - - - - - - - - - - - - - - - - - - - - -
 const Index m = mono->get_MMCFBlock()->get_NArcs();
 const auto & F = mono->get_MMCFBlock()->get_F();
 std::mt19937 rg( seed );
 std::bernoulli_distribution open( 0.8 );
 for( int r = 0 ; r < samples ; ++r ) {
  std::vector< double > y( m );
  double fy = 0;
  for( Index j = 0 ; j < m ; ++j ) {
   y[ j ] = open( rg ) ? 1 : 0;
   fy += F[ j ] * y[ j ];
   }

  // the cost of the flow at y: the monolithic formulation with y fixed
  for( Index j = 0 ; j < m ; ++j ) {
   auto yj = mono->get_y( j );
   if( yj->is_fixed() )
    yj->is_fixed( false );
   yj->set_value( y[ j ] );
   yj->is_fixed( true );
   }
  const int st = smono->compute();
  if( st == Solver::kInfeasible ) {
   std::cout << "  y" << r << ": infeasible, skipped" << std::endl;
   continue;
   }
  if( st != Solver::kOK ) {
   std::cout << "  y" << r << ": status " << st << " -> KO" << std::endl;
   ok = false;
   continue;
   }
  const double phi = smono->get_var_value() - fy;

  // the Benders cut there
  for( Index j = 0 ; j < m ; ++j )
   bend->get_y( j )->set_value( y[ j ] );
  bend->separate_Benders_cut( -1 );
  const double cv = bend->get_last_cut_value();

  const bool valid = cv <= phi + gap * std::max( 1.0 , std::abs( phi ) );
  const bool tight = close( cv , phi , 1e-3 );
  ok &= valid;
  std::cout << "  y" << r << ": flow = " << phi << " cut = " << cv
            << " Solver = " << bend->get_last_Solver_value() << " -> "
            << ( valid ? ( tight ? "OK" : "OK (loose)" ) : "KO" ) << std::endl;
  }

 cleanup( mono );
 cleanup( bend );

 std::cout << ( ok ? "OK" : "KO" ) << std::endl;
 return( ok ? 0 : 1 );
 }

/*--------------------------------------------------------------------------*/
/*-------------------------- End File nd_test.cpp --------------------------*/
/*--------------------------------------------------------------------------*/
