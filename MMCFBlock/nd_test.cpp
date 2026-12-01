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
 * close to it. A formulation may also be the separable one, typically
 * solved by LagrangianDualSolver that relax its flow conservation and copy
 * constraints, and then the values of all its Solver must be the same, and
 * not above the optimal value.
 *
 * Usage:
 *
 *   MMCFND_test -F formulations [-t frmt] [-k budget] [-r samples]
 *               [-e seed] [-g gap] < instance >
 *
 * formulations is the list of the formulations [see read_formulations()],
 * each a pair of its BlockConfig and its BlockSolverConfig, the monolithic
 * one first, frmt is the format of MMCFBlock::load() ('s' for the Canad
 * instances, the default), budget the most arcs that can be opened (none
 * by default), gap the relative tolerance of the comparisons (1e-5 by
 * default).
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

/// loads the instance in a MMCFNetworkDesignBlock, with its budget and its
/// BlockConfig and BlockSolverConfig read from file

MMCFNetworkDesignBlock * build( const std::string & inst , char frmt ,
				Index budget , Configuration * bc ,
				Configuration * sc )
{
 auto blk = new MMCFNetworkDesignBlock;
 std::ifstream f( inst );
 if( ! f.is_open() )
  throw( std::invalid_argument( "cannot open " + inst ) );
 blk->load( f , frmt );
 if( budget < Inf< Index >() )
  blk->set_budget( budget );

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

 if( blk->get_registered_solvers().empty() )
  throw( std::logic_error( "no Solver for the MMCFNetworkDesignBlock" ) );
 return( blk );
 }

/*--------------------------------------------------------------------------*/

bool close( double a , double b , double gap ) {
 return( std::abs( a - b ) <= gap * std::max( 1.0 , std::abs( b ) ) );
 }

/*--------------------------------------------------------------------------*/

void cleanup( MMCFNetworkDesignBlock * blk ) {
 blk->unregister_Solvers( true );  // and deletes them
 delete blk;
 }

/*--------------------------------------------------------------------------*/

char frmt = 's';
Index budget = Inf< Index >();
int samples = 5 , seed = 0;
double gap = 1e-5;

bool process_specific_arg( int opt )
{
 switch( opt ) {
  case( 't' ): frmt = optarg[ 0 ];          return( true );
  case( 'k' ): budget = std::stoul( optarg ); return( true );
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
 short_opts += "t:k:r:e:g:";
 const std::vector< option > my_opts = {
   { "type"    , required_argument , nullptr , 't' } ,
   { "budget"  , required_argument , nullptr , 'k' } ,
   { "samples" , required_argument , nullptr , 'r' } ,
   { "seed"    , required_argument , nullptr , 'e' } ,
   { "gap"     , required_argument , nullptr , 'g' } };
 long_opts.insert( std::prev( long_opts.end() ) ,
                   my_opts.begin() , my_opts.end() );
 help += "  -t, --type <c>                  format of the instance [s]\n"
         "  -k, --budget <n>                most arcs opened [none]\n"
         "  -r, --samples <n>               the y at which the Benders cut\n"
         "                                  is checked [5]\n"
         "  -e, --seed <n>                  seed of the y [0]\n"
         "  -g, --gap <x>                   relative tolerance [1e-5]\n"
         "\n"
         "The formulations (-F) are the formulations, the monolithic one\n"
         "first, each a pair of its BlockConfig and its BlockSolverConfig.\n";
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

 // the formulations, the monolithic one first- - - - - - - - - - - - - - -
 std::vector< MMCFNetworkDesignBlock * > blks;
 for( Index f = 0 ; f < forms.configs.size() ; ++f )
  blks.push_back( build( inst , frmt , budget , forms.configs[ f ] ,
                         solver_config_of( forms , f ) ) );
 delete forms.owner;
 auto mono = blks.front();
 MMCFNetworkDesignBlock * bend = nullptr;
 for( Index f = 1 ; f < blks.size() ; ++f )
  if( blks[ f ]->get_formulation() == MMCFNetworkDesignBlock::kBenders )
   bend = blks[ f ];
 if( mono->get_formulation() != MMCFNetworkDesignBlock::kMonolithic ) {
  std::cerr << "the first BlockConfig is not the monolithic formulation"
            << std::endl;
  return( 1 );
  }

 auto smono = mono->get_registered_solvers().front();
 const int st1 = smono->compute();
 const double v1 = smono->get_var_value();
 std::cout << inst << " | mono = " << v1 << " (" << st1 << ")" << std::endl;
 ok &= ( st1 == Solver::kOK );

 if( bend ) {
  auto sbend = bend->get_registered_solvers().front();
  const int st2 = sbend->compute();
  const double v2 = sbend->get_var_value();
  const bool same = ( st1 == Solver::kOK ) && ( st2 == Solver::kOK ) &&
                    close( v2 , v1 , gap );
  ok &= same;
  std::cout << inst << " | Benders = " << v2 << " (" << st2 << ") -> "
            << ( same ? "OK" : "KO" ) << std::endl;
  }

 // the separable ones: all their Solver give the same value, which is a
 // lower bound on the optimal one
 for( auto blk : blks ) {
  if( blk->get_formulation() != MMCFNetworkDesignBlock::kSeparable )
   continue;
  double first = 0;
  bool hasfirst = false;
  for( auto s : blk->get_registered_solvers() ) {
   const int st = s->compute();
   const double v = s->get_var_value();
   const bool good = ( ( st == Solver::kOK ) ||
                       ( st == Solver::kLowPrecision ) ) &&
                     ( v <= v1 + gap * std::max( 1.0 , std::abs( v1 ) ) ) &&
                     ( ( ! hasfirst ) || close( v , first , gap ) );
   if( ! hasfirst ) {
    first = v;
    hasfirst = true;
    }
   ok &= good;
   std::cout << inst << " | separable = " << v << " (" << st << ") -> "
             << ( good ? "OK" : "KO" ) << std::endl;
   }
  }

 // the cuts at random y- - - - - - - - - - - - - - - - - - - - - - - - - -
 const Index m = mono->get_MMCFBlock()->get_NArcs();
 if( ! bend )
  samples = 0;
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

 for( auto blk : blks )
  cleanup( blk );

 std::cout << ( ok ? "OK" : "KO" ) << std::endl;
 return( ok ? 0 : 1 );
 }

/*--------------------------------------------------------------------------*/
/*-------------------------- End File nd_test.cpp --------------------------*/
/*--------------------------------------------------------------------------*/
