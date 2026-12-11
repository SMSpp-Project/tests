/*--------------------------------------------------------------------------*/
/*-------------------------- File test.cpp ---------------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * Main for testing MultiKnapsackAssignBlock.
 *
 * An instance of the Multiple Knapsack Assignment Problem is loaded into a
 * MultiKnapsackAssignBlock, a BlockSolverConfig is applied that registers
 * to it the Solver to be compared, and SolveAll() cross-checks them against
 * one another and, if given with -r, against the optimum of the instance.
 * The Solver are typically a :MILPSolver on the abstract representation of
 * the whole tree and a LagrangianDualSolver relaxing the constraints that
 * link the BinaryKnapsackBlock sub-Block, whose sub-problems are solved by
 * a Solver of BinaryKnapsackBlock; the Lagrangian dual of this integer
 * problem is a relaxation, which -R declares.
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

#include <chrono>
#include <future>
#include <iostream>
#include <thread>
#include <memory>
#include <string>
#include <vector>

#include "common_utils.h"
#include "Objective.h"

/*--------------------------------------------------------------------------*/
/*-------------------------------- USING -----------------------------------*/
/*--------------------------------------------------------------------------*/

using namespace SMSpp_di_unipi_it;

/*--------------------------------------------------------------------------*/
/*--------------------------------- MAIN -----------------------------------*/
/*--------------------------------------------------------------------------*/
// -J uses compute_async on the SAME Block and the shared bound cross-check.
// Without -J retain the generic sequential tester and formulation interface.
namespace {
int parallel_test( int argc , char ** argv )
{
 std::set_terminate( smspp_terminate );
 docopt_desc = "SMS++ MultiKnapsackAssignBlock parallel cross-check.\n";
 short_opts += "Jr:";
 const std::vector< option > opts = {
  { "parallel-solvers" , no_argument , nullptr , 'J' } ,
  { "ref" , required_argument , nullptr , 'r' }
  };
 long_opts.insert( std::prev( long_opts.end() ) , opts.begin() , opts.end() );
 help += "  -J, --parallel-solvers          run Solver concurrently with compute_async\n"
         "  -r, --ref <value>               the optimum of the instance [none]\n";
 process_args( argc , argv , []( int opt ) {
  if( opt == 'J' ) return( true );
  if( opt == 'r' ) { Str2Sthg( optarg , RefObjective ); return( true ); }
  return( false );
  } );

 auto forms = get_formulations( true );
 std::unique_ptr< Configuration > owner( forms.owner );
 if( forms.configs.size() != 1 )
  throw( std::invalid_argument( "-J expects a single formulation; "
                               "use the sequential tester for multiple formulations" ) );
 std::unique_ptr< Block > block( Block::new_Block( "MultiKnapsackAssignBlock" ) );
 if( ! block )
  throw( std::runtime_error( "MultiKnapsackAssignBlock missing from factory" ) );
 block->load( filename );
 if( forms.configs[ 0 ] )
  b_config_Block( block.get() , forms.configs[ 0 ] , forms.file );
 std::unique_ptr< Configuration > config( solver_config_of( forms , 0 ) );
 struct Detach {
  Block * block;
  Configuration * config;
  ~Detach() {
   config->clear();
   s_config_Block( block , config , sconf_file );
   }
  } detach{ block.get() , config.get() };
 solver_relaxation = attach_formulation_Solvers( block.get() , config.get() ,
                                                 forms , 0 , false );
 if( block->get_registered_solvers().empty() ) return( 77 );
 if( dryrun ) return( 0 );
 // Launch Solver directly through its asynchronous API.
 std::vector< Solver * > solvers;
 auto * bsc = dynamic_cast< BlockSolverConfig * >( config.get() );
 if( bsc ) {
  const auto & registered = bsc->get_Solvers( block.get() );
  solvers.assign( registered.begin() , registered.end() );
  }
 else {
  const auto & registered = block->get_registered_solvers();
  solvers.assign( registered.begin() , registered.end() );
  }
 print_solver_parameters( block.get() );
 const auto count = solvers.size();
 std::vector< std::future< int > > tasks( count );
 std::vector< std::chrono::steady_clock::time_point > started( count );
 std::vector< int > status( count , Solver::kError );
 std::vector< double > times( count , 0 );
 std::size_t pending = 0;
 for( std::size_t k = 0 ; k < count ; ++k ) {
  started[ k ] = std::chrono::steady_clock::now();
  try { tasks[ k ] = solvers[ k ]->compute_async( false ); ++pending; }
  catch( const std::exception & e ) {
   std::cerr << solvers[ k ]->classname() << ": " << e.what() << std::endl;
   }
  }
 while( pending ) {
  for( std::size_t k = 0 ; k < count ; ++k ) {
   if( ! tasks[ k ].valid() || tasks[ k ].wait_for( std::chrono::seconds( 0 ) )
                                           != std::future_status::ready )
    continue;
   times[ k ] = std::chrono::duration< double >(
                 std::chrono::steady_clock::now() - started[ k ] ).count();
   try { status[ k ] = tasks[ k ].get(); }
   catch( const std::exception & e ) {
    std::cerr << solvers[ k ]->classname() << ": " << e.what() << std::endl;
    }
   --pending;
   }
  if( pending ) std::this_thread::sleep_for( std::chrono::microseconds( 100 ) );
  }
 // Read bounds only after both computations have completed.
 std::vector< SolverReading > readings( count );
 std::vector< bool > feasible( count , false );
 std::vector< std::string > tokens( count ), names( count );
 for( std::size_t k = 0 ; k < count ; ++k ) {
  names[ k ] = solvers[ k ]->classname();
  const int st = status[ k ];
  feasible[ k ] = ( st >= Solver::kOK && st < Solver::kError &&
                   st != Solver::kUnbounded && st != Solver::kInfeasible ) ||
                   st == Solver::kLowPrecision;
  if( feasible[ k ] ) {
   readings[ k ] = read_bounds( solvers[ k ] , k );
   if( is_relaxation( k ) )
    readings[ k ].valid = block->get_objective_sense() == Objective::eMax
                          ? SolverReading::kUpper : SolverReading::kLower;
   tokens[ k ] = reading_token( readings[ k ] );
   if( st != Solver::kOK ) tokens[ k ] += " (stop)";
   }
  else if( st == Solver::kInfeasible ) tokens[ k ] = "Unfeas";
  else if( st == Solver::kUnbounded ) tokens[ k ] = "Unbounded";
  else tokens[ k ] = "Error! (status " + std::to_string( st ) + ")";
  }
 std::string verdict;
 double diff;
 const bool ok = cross_check( readings , feasible , status , RefObjective ,
                              1e-6 , verdict , diff );
 print_instance_line( times , tokens , RefObjective , verdict , diff , true , names );
 return( ok ? 0 : 1 );
}
}  // namespace

int main( int argc , char ** argv )
{
 for( int k = 1 ; k < argc ; ++k )
  if( std::string( argv[ k ] ) == "-J" ||
      std::string( argv[ k ] ) == "--parallel-solvers" ) {
   try { return( parallel_test( argc , argv ) ); }
   catch( const std::exception & e ) {
    std::cerr << e.what() << std::endl;
    return( 1 );
    }
   }
 help += "  -J, --parallel-solvers          run Solver concurrently with compute_async\n";
 return( load_solve_test( argc , argv ,
                          "SMS++ MultiKnapsackAssignBlock test.\n" ,
                          "MultiKnapsackAssignBlock" , false ) );
}

/*-------------------------- End File test.cpp -----------------------------*/
