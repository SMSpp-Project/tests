/*--------------------------------------------------------------------------*/
/*---------------------- File test_center_reeval.cpp -----------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * Tester of bit 2 of intFrcLstSS of BundleSolver, which at the beginning of
 * compute() computes at the stability centre the components whose value
 * there is not known.
 *
 * The Block is the maximization of the concave PolyhedralFunction
 *
 *     f( x ) = min{ A: 1 + x , B: 1 - x , C: 2 - 0.01 x }
 *
 * of one free variable, whose maximum is 1 at x = 0, row C being active
 * nowhere. The two BundleSolver of BSPar-reeval.txt (the 1st with the bit,
 * the 2nd without) do one iteration for each call and have a large initial
 * t, which a call whose centre has an unknown value keeps (dbltEmpty -1);
 * the k-th of them runs on the k-th of two copies of the Block, since two
 * BundleSolver on the same Block would write the names of the global pool of
 * the same function. After the calls that bring the stability centre to the
 * maximum, the tester changes row A into 1 + 100 x and deletes row B on a
 * channel of the Block, so that the PolyhedralFunction issues in one
 * GroupModification an AllLinearizationChanged with shift() NaN, which
 * keeps the model, and a GlobalPoolRemoved; the new maximum is about 2 at
 * x = 0.01, and the function is very low far from the centre.
 *
 * Then a compute() of each copy: the model is the changed row A alone,
 * whose maximum is far, and the trial point of the first iteration is there.
 * With the bit the centre is computed first, the trial point is a null step
 * and the value returned is not below that of the changed function at the
 * old centre, which the tester computes on its own, and the log has no line
 * "Fi1 defined ==> SS" (the phase 0 of the method); without the bit the
 * value at the centre is not known, the trial point becomes the centre, the
 * log has the line and the value is below: the tester asserts both, so that
 * the two asserts tell the bit on from the bit off.
 *
 * The master of both is the BDMinQuadSolver of BSCfg-bdmq.txt.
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

#include <cmath>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <sstream>
#include <string>
#include <vector>

// the SMS++ classes from the C++20 modules if SMSPP_TESTS_IMPORT is defined
// [see SMSpp_TESTS_IMPORT in CMakeLists.txt of the tests], else from the
// headers
#ifdef SMSPP_TESTS_IMPORT
import smspp;
import smspp.bundlesolver;
import smspp.bdminquadsolver;
#else
#include "AbstractBlock.h"

#include "BlockSolverConfig.h"

#include "ColVariable.h"

#include "FRealObjective.h"

#include "LinearFunction.h"

#include "PolyhedralFunction.h"

#include "BundleSolver.h"
#endif

/*--------------------------------------------------------------------------*/

using namespace std;
using namespace SMSpp_di_unipi_it;

using Index = Block::Index;
using MultiVector = PolyhedralFunction::MultiVector;
using RealVector = PolyhedralFunction::RealVector;

#define RED( x )   "\x1B[31m" #x "\033[0m"
#define GREEN( x ) "\x1B[32m" #x "\033[0m"

const double ACC = 1e-6;     ///< dblRelAcc of BSCfg-bdmq.txt
const double BND = 1e+6;     ///< the upper bound of the PolyhedralFunction
const Index MAXCALLS = 50;   ///< the calls that bring the centre to x = 0

static int failed = 0;

/*--------------------------------------------------------------------------*/

static void check( bool ok , const std::string & what )
{
 cout << ( ok ? GREEN( ok ) : RED( KO ) ) << "   " << what << endl;
 if( ! ok )
  ++failed;
 }

/*--------------------------------------------------------------------------*/

/// a copy of the Block, with its BundleSolver

struct Copy {
 AbstractBlock * root = nullptr;      ///< the Block
 PolyhedralFunction * pf = nullptr;   ///< the function
 std::vector< ColVariable > * x = nullptr;  ///< the variable
 BlockSolverConfig * bsc = nullptr;   ///< the BlockSolverConfig
 BundleSolver * slvr = nullptr;       ///< the Solver that runs
 std::ostringstream log;              ///< its log
 };

/*--------------------------------------------------------------------------*/

/// the k-th copy, with the BundleSolver of BSPar-reeval.txt registered

static void make_copy( Copy & cp , Index k )
{
 cp.root = new AbstractBlock();

 cp.x = new std::vector< ColVariable >( 1 );
 cp.root->add_static_variable( *cp.x , "x" );

 // the linear part, all 0
 LinearFunction::v_coeff_pair pairs( 1 );
 pairs[ 0 ] = std::make_pair( &(*cp.x)[ 0 ] , 0.0 );
 auto obj0 = new FRealObjective( cp.root ,
                                 new LinearFunction( std::move( pairs ) ) );
 obj0->set_sense( Objective::eMax , eNoMod );
 cp.root->set_objective( obj0 , eNoMod );

 MultiVector A = { { 1 } , { -1 } , { -0.01 } };
 RealVector b = { 1 , 1 , 2 };
 PolyhedralFunction::VarVector vars = { &(*cp.x)[ 0 ] };

 auto sub = new AbstractBlock( cp.root );
 cp.pf = new PolyhedralFunction( std::move( vars ) , std::move( A ) ,
                                 std::move( b ) , BND , false );
 auto objs = new FRealObjective( sub , cp.pf );
 objs->set_sense( Objective::eMax , eNoMod );
 sub->set_objective( objs , eNoMod );
 cp.root->add_nested_Block( sub );

 cp.bsc = dynamic_cast< BlockSolverConfig * >(
                     Configuration::deserialize( "BSPar-reeval.txt" ) );
 if( ! cp.bsc ) {
  cerr << "Error: BSPar-reeval.txt does not hold a BlockSolverConfig"
       << endl;
  exit( 1 );
  }
 cp.bsc->apply( cp.root );

 cp.slvr = dynamic_cast< BundleSolver * >(
       *std::next( cp.root->get_registered_solvers().begin() , k ) );
 if( ! cp.slvr ) {
  cerr << "Error: the Solver " << k << " of BSPar-reeval.txt is not a "
       << "BundleSolver" << endl;
  exit( 1 );
  }
 cp.slvr->set_log( &cp.log );
 }

/*--------------------------------------------------------------------------*/

static void delete_copy( Copy & cp )
{
 cp.bsc->clear();
 cp.bsc->apply( cp.root );
 delete cp.bsc;
 delete cp.root;
 }

/*--------------------------------------------------------------------------*/

int main( void )
{
 cout << std::setprecision( 10 );

 const char * const name[] = { "the bit on" , "the bit off" };
 Copy cp[ 2 ];

 for( Index k = 0 ; k < 2 ; ++k ) {
  make_copy( cp[ k ] , k );
  auto & c = cp[ k ];

  // the calls that bring the stability centre to the maximum, x = 0
  int status = Solver::kError;
  Index calls = 0;
  while( ( calls < MAXCALLS ) && ( status != Solver::kOK ) ) {
   status = c.slvr->compute( false );
   ++calls;
   }
  const double v0 = c.slvr->get_lb();
  cout << name[ k ] << ": " << calls << " calls, status " << status
       << ", value " << v0 << endl;
  check( ( status == Solver::kOK ) &&
         ( std::abs( v0 - 1 ) <= 10 * ACC ) ,
         std::string( name[ k ] ) + ": the centre at the maximum 1 first "
         "(else the instance is not built)" );

  // the value of the changed function at the old centre, on its own
  c.slvr->get_var_solution();
  const double xc = (*c.x)[ 0 ].get_value();
  const double f1 = std::min( 1 + 100 * xc , 2 - 0.01 * xc );

  // row A changed and row B deleted on a channel of the Block
  const auto chnl = c.root->open_channel();
  const auto par = Observer::make_par( eModBlck , chnl );
  c.pf->modify_row( 0 , RealVector( { 100 } ) , 1 , par );
  c.pf->delete_row( 1 , par );
  c.root->close_channel( chnl );

  c.log.str( "" );
  status = c.slvr->compute( false );
  const double v1 = c.slvr->get_lb();
  const bool phase0 =
             ( c.log.str().find( "Fi1 defined ==> SS" ) != std::string::npos );
  const double tol = ACC * std::max( 1.0 , std::abs( f1 ) );
  cout << name[ k ] << ": old centre " << xc << ", f there " << f1
       << ", status " << status << ", value " << v1 << ", phase 0 "
       << ( phase0 ? "yes" : "no" ) << endl;

  if( k == 0 ) {
   check( ! phase0 , "the bit on: no phase 0 after the change" );
   check( v1 >= f1 - tol ,
          "the bit on: the value not below that of the old centre" );
   }
  else {
   check( phase0 , "the bit off: the phase 0 after the change" );
   check( v1 < f1 - tol ,
          "the bit off: the value below that of the old centre" );
   }
  }

 for( auto & c : cp )
  delete_copy( c );

 if( failed ) {
  cout << "center_reeval_test: " << failed << " check(s) failed" << endl;
  return( 1 );
  }
 cout << "center_reeval_test: all checks passed" << endl;
 return( 0 );
 }

/*--------------------------------------------------------------------------*/
/*------------------- End File test_center_reeval.cpp ----------------------*/
/*--------------------------------------------------------------------------*/
