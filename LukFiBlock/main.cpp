/*--------------------------------------------------------------------------*/
/*----------------------------- File main.cpp ------------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * Small main() for testing LukFiBlock: it loads one from a stream, attaches
 * to it the Solver of a BlockSolverConfig (a BundleSolver) and solves it.
 *
 * Usage: LukFi_test [ LukFi_file [ BlockSolverConfig_file [ f* ] ] ], the
 * files being LukFiB.txt and BSCfg.txt by default. If the optimal value f*
 * of the function is given, the exit code is 1 unless compute() returns
 * kOK and the value of the best point found is f* up to 1e-6 relative
 * (absolute if | f* | < 1); this is what the battery batches/batch checks.
 *
 * \author Antonio Frangioni \n
 *         Dipartimento di Informatica \n
 *         Universita' di Pisa \n
 *
 * \author Enrico Gorgone \n
 *         Dipartimento di Matematica ed Informatica \n
 *         Universita' di Cagliari \n
 *
 * \author Donato Meoli \n
 *         Dipartimento di Informatica \n
 *         Universita' di Pisa \n
 *
 * \copyright &copy; by Antonio Frangioni
 */
/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <fstream>

// the SMS++ classes from the C++20 modules if SMSPP_TESTS_IMPORT is defined
// [see SMSpp_TESTS_IMPORT in CMakeLists.txt of the tests], else from the
// headers
#ifdef SMSPP_TESTS_IMPORT
import smspp;
#else
#include "BlockSolverConfig.h"
#include "SMSTerminate.h"
#endif

/*--------------------------------------------------------------------------*/
/*-------------------------------- USING -----------------------------------*/
/*--------------------------------------------------------------------------*/

using namespace std;

using namespace SMSpp_di_unipi_it;

/*--------------------------------------------------------------------------*/
/*----------------------------- CONSTANTS ----------------------------------*/
/*--------------------------------------------------------------------------*/

const char *const logF = "log.bn";

const double fTol = 1e-6;  // relative accuracy of the value against f*

/*--------------------------------------------------------------------------*/
/*--------------------------------- Main -----------------------------------*/
/*--------------------------------------------------------------------------*/

int main( int argc , char **argv )
{
 // override the default terminate handler to print the exception message
 std::set_terminate( smspp_terminate );

 // reading command line parameters - - - - - - - - - - - - - - - - - - - - -
 // - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

 if( argc > 4 ) {
  cerr << "Usage: " << argv[ 0 ]
       << " [LukFi_file_name [BlockSolverConfig_file_name [f*]]]" << endl;
  return( 1 );
  }

 ifstream ProbFile( argc < 2 ? "LukFiB.txt" : argv[ 1 ] );
 if( ! ProbFile.is_open() ) {
  cerr << "Error: cannot open input file "
       << ( argc < 2 ? "LukFiB.txt" : argv[ 1 ] ) << endl;
  return( 1 );
  }

 auto sLukFi = Block::new_Block( "LukFiBlock" );
 ProbFile >> *sLukFi;
 ProbFile.close();

 cout << *sLukFi;

 ProbFile.open( argc < 3 ? "BSCfg.txt" : argv[ 2 ] );
 if( ! ProbFile.is_open() ) {
  cerr << "Error: cannot open file " << ( argc < 3 ? "BSCfg.txt" : argv[ 2 ] )
       << endl;
  return( 1 );
  }

 BlockSolverConfig * bsc = new BlockSolverConfig;
 ProbFile >> *( bsc );
 ProbFile.close();

 bsc->apply( sLukFi );
 bsc->clear();

 // a BlockSolverConfig that attaches no Solver (e.g., one read from an
 // empty or malformed file, or a "differential" one) leaves nothing to run
 if( sLukFi->get_registered_solvers().empty() ) {
  cerr << "Error: no Solver attached to the LukFiBlock by "
       << ( argc < 3 ? "BSCfg.txt" : argv[ 2 ] ) << endl;
  delete bsc;
  delete sLukFi;
  return( 1 );
  }

 auto slvr = ( sLukFi->get_registered_solvers() ).front();

 // open log-file - - - - - - - - - - -  - - - - - - - - - - - - - - - - - -
 //- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

 ofstream LOGFile( logF , ofstream::out );
 if( ! LOGFile.is_open() )
  cerr << "Warning: cannot open log file """ << logF << """" << endl;
 else
  slvr->set_log( &LOGFile );

 int rtrn = slvr->compute( false );

 LOGFile << std::endl << std::endl << "f* = "
	 << slvr->get_lb() << " (optimal value)" << std::endl;

 const double ub = slvr->get_ub();
 cout.precision( 12 );
 cout << "status = " << rtrn << ", value = " << ub << ", lower bound = "
      << slvr->get_lb() << endl;

 int ret = 0;
 if( argc > 3 ) {  // check the value against f*
  const double fstar = std::strtod( argv[ 3 ] , nullptr );
  const double err = std::abs( ub - fstar );
  if( ( rtrn != Solver::kOK ) ||
      ! ( err <= fTol * std::max( 1.0 , std::abs( fstar ) ) ) ) {
   cout << "KO: f* = " << fstar << ", error = " << err << endl;
   ret = 1;
   }
  else
   cout << "OK: f* = " << fstar << ", error = " << err << endl;
  }

 bsc->apply( sLukFi );

 delete bsc;

 delete sLukFi;

 return( ret );
 }

/*--------------------------------------------------------------------------*/
/*------------------------- End File main.cpp ------------------------------*/
/*--------------------------------------------------------------------------*/
