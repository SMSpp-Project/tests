/*--------------------------------------------------------------------------*/
/*-------------------- File test_center_reeval_shf.cpp ---------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * Tester of bit 2 of intFrcLstSS of BundleSolver together with bit 3 of
 * intRstAlg, which keeps the lower bound of the method through a change
 * known in an interval.
 *
 * The Block is the maximization over y in [ -1 , 1 ]^2 of the Lagrangian
 * function, a LagBFunction, of the Linear Program
 *
 *     min { c_w w : z in [ 0 , 1 ]^2 , w in [ 0 , 1 ] }
 *
 * whose two rows z_k - 0.5 are relaxed with the multipliers y_k, so that
 * the function is - 0.5 ( | y_0 | + | y_1 | ) and its maximum is 0 at y = 0;
 * the inner Block is solved by the HiGHSMILPSolver of LBFBSCfg-reeval.txt.
 * The two BundleSolver of BSPar-reeval-shf.txt (the 1st with the bit, the
 * 2nd without, both with bit 3 of intRstAlg) run each on a copy of the
 * Block, since two BundleSolver on the same Block would write the names of
 * the global pool of the same function, and the first compute() of both
 * ends with kOK at the maximum: the box of y makes the lower bound of the
 * method finite there, which the log of the second compute() prints as the
 * kept one (asserted, else the case proves nothing).
 *
 * Then the cost c_w = 1 of w, which no relaxed row has, goes down to 0.5:
 * w stays at 0 for every y, so that the function does not change anywhere,
 * but the LagBFunction can only say that it may have gone down by at most
 * 0.5, an interval with which the value at the centre is not known. With
 * the bit the centre is computed first, and compares with the lower bound
 * kept: the second compute() ends with kOK at its first iteration. Without
 * it the value at the centre is not known until the first serious step,
 * and the second compute() takes more than one iteration. The tester
 * asserts both.
 *
 * The master of both is the BDMinQuadSolver of BSCfg-bdmq.txt. The test is
 * skipped (exit status 77) if HiGHSMILPSolver is not in the build.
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
import smspp.milpsolver;
#else
#include "AbstractBlock.h"

#include "BlockSolverConfig.h"

#include "ColVariable.h"

#include "FRealObjective.h"

#include "LagBFunction.h"

#include "LinearFunction.h"

#include "OneVarConstraint.h"

#include "BundleSolver.h"
#endif

/*--------------------------------------------------------------------------*/

using namespace std;
using namespace SMSpp_di_unipi_it;

using Index = Block::Index;

#define RED( x )   "\x1B[31m" #x "\033[0m"
#define GREEN( x ) "\x1B[32m" #x "\033[0m"

const double ACC = 1e-6;     ///< dblRelAcc of BSCfg-bdmq.txt
const double CW = 1;         ///< the cost of w
const double CW2 = 0.5;      ///< the cost of w after the change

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
 AbstractBlock * inner = nullptr;     ///< the inner Block
 FRealObjective * eobj = nullptr;     ///< the Objective of the LagBFunction
 LinearFunction * cost = nullptr;     ///< the objective of the inner Block
 BlockSolverConfig * bsc = nullptr;   ///< the BlockSolverConfig of root
 BlockSolverConfig * ibsc = nullptr;  ///< that of the inner Block
 BundleSolver * slvr = nullptr;       ///< the Solver that runs
 std::ostringstream log;              ///< its log
 };

/*--------------------------------------------------------------------------*/

static BlockSolverConfig * read_bsc( const std::string & file )
{
 auto bsc = dynamic_cast< BlockSolverConfig * >(
                                     Configuration::deserialize( file ) );
 if( ! bsc ) {
  cerr << "Error: " << file << " does not hold a BlockSolverConfig" << endl;
  exit( 1 );
  }
 return( bsc );
 }

/*--------------------------------------------------------------------------*/

/// the k-th copy, with the BundleSolver of BSPar-reeval-shf.txt registered

static void make_copy( Copy & cp , Index k )
{
 cp.root = new AbstractBlock();
 auto y = new std::vector< ColVariable >( 2 );
 cp.root->add_static_variable( *y , "y" );
 auto box = new std::vector< BoxConstraint >( 2 );
 for( Index i = 0 ; i < 2 ; ++i ) {
  (*y)[ i ].is_positive( false , eNoMod );
  ( *box )[ i ].set_variable( &(*y)[ i ] , eNoMod );
  ( *box )[ i ].set_lhs( -1 , eNoMod );
  ( *box )[ i ].set_rhs( 1 , eNoMod );
  }
 cp.root->add_static_constraint( *box , "box" );

 // the linear part, all 0
 LinearFunction::v_coeff_pair pairs( 2 );
 for( Index i = 0 ; i < 2 ; ++i )
  pairs[ i ] = std::make_pair( &(*y)[ i ] , 0.0 );
 auto obj0 = new FRealObjective( cp.root ,
                                 new LinearFunction( std::move( pairs ) ) );
 obj0->set_sense( Objective::eMax , eNoMod );
 cp.root->set_objective( obj0 , eNoMod );

 // the inner Block: z in [ 0 , 1 ]^2 and w in [ 0 , 1 ]
 cp.inner = new AbstractBlock();
 auto x = new std::vector< ColVariable >( 3 );
 cp.inner->add_static_variable( *x , "x" );
 auto xbox = new std::vector< BoxConstraint >( 3 );
 for( Index i = 0 ; i < 3 ; ++i ) {
  ( *xbox )[ i ].set_variable( &(*x)[ i ] , eNoMod );
  ( *xbox )[ i ].set_lhs( 0 , eNoMod );
  ( *xbox )[ i ].set_rhs( 1 , eNoMod );
  }
 cp.inner->add_static_constraint( *xbox , "xbox" );
 cp.cost = new LinearFunction( LinearFunction::v_coeff_pair{
                 { &(*x)[ 0 ] , 0.0 } , { &(*x)[ 1 ] , 0.0 } ,
                 { &(*x)[ 2 ] , CW } } );
 auto iobj = new FRealObjective( cp.inner , cp.cost );
 iobj->set_sense( Objective::eMin , eNoMod );
 cp.inner->set_objective( iobj , eNoMod );

 cp.ibsc = read_bsc( "LBFBSCfg-reeval.txt" );
 cp.ibsc->apply( cp.inner );

 // the rows z_k - 0.5 relaxed with y_k
 auto lbf = new LagBFunction( cp.inner );
 LagBFunction::v_dual_pair dp;
 for( Index i = 0 ; i < 2 ; ++i )
  dp.emplace_back( &(*y)[ i ] , new LinearFunction(
                    LinearFunction::v_coeff_pair{ { &(*x)[ i ] , 1.0 } } ,
                    -0.5 ) );
 lbf->set_dual_pairs( std::move( dp ) );

 auto sub = new AbstractBlock( cp.root );
 cp.eobj = new FRealObjective( sub , lbf );
 cp.eobj->set_sense( Objective::eMax , eNoMod );
 sub->set_objective( cp.eobj , eNoMod );
 cp.root->add_nested_Block( sub );

 cp.bsc = read_bsc( "BSPar-reeval-shf.txt" );
 cp.bsc->apply( cp.root );
 cp.slvr = dynamic_cast< BundleSolver * >(
       *std::next( cp.root->get_registered_solvers().begin() , k ) );
 if( ! cp.slvr ) {
  cerr << "Error: the Solver " << k << " of BSPar-reeval-shf.txt is not a "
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
 cp.ibsc->clear();
 cp.ibsc->apply( cp.inner );
 delete cp.ibsc;

 // the LagBFunction owns its inner Block; the Objective only clear()s its
 // Function when the Block goes, hence it is deleted here
 cp.eobj->set_function( nullptr , eNoMod , true );
 delete cp.root;
 }

/*--------------------------------------------------------------------------*/

int main( void )
{
 // the inner Block is solved by HiGHS [see LBFBSCfg-reeval.txt]
 if( ! Solver::has_Solver( "HiGHSMILPSolver" ) ) {
  cout << "HiGHSMILPSolver is not in this build: nothing to do" << endl;
  return( 77 );
  }

 cout << std::setprecision( 10 );

 const char * const name[] = { "the bit on" , "the bit off" };
 Copy cp[ 2 ];

 for( Index k = 0 ; k < 2 ; ++k ) {
  make_copy( cp[ k ] , k );
  auto & c = cp[ k ];

  auto status = c.slvr->compute( false );
  const double v0 = c.slvr->get_lb();
  cout << name[ k ] << ": first compute(), status " << status << ", value "
       << v0 << ", " << c.slvr->get_elapsed_iterations() << " iterations"
       << endl;
  check( ( status == Solver::kOK ) && ( std::abs( v0 ) <= 10 * ACC ) ,
         std::string( name[ k ] ) + ": kOK at the maximum 0 first (else the "
         "case proves nothing)" );

  // the cost of w goes down: the function may only have gone down
  c.cost->modify_coefficient( 2 , CW2 , eModBlck );

  c.log.str( "" );
  status = c.slvr->compute( false );
  const double v1 = c.slvr->get_lb();
  const auto iters = c.slvr->get_elapsed_iterations();

  // the lower bound kept through the change, as the log prints it
  const auto & log = c.log.str();
  const auto at = log.find( " ~ kept LB = " );
  double kept = Inf< double >();
  if( at != std::string::npos )
   std::istringstream( log.substr( at + 13 ) ) >> kept;
  cout << name[ k ] << ": second compute(), status " << status << ", value "
       << v1 << ", " << iters << " iterations, kept LB " << kept << endl;
  check( std::abs( kept - v0 ) <=
                                10 * ACC * std::max( 1.0 , std::abs( v0 ) ) ,
         std::string( name[ k ] ) + ": the lower bound kept is the value of "
         "the first compute() (else the case proves nothing)" );

  if( k == 0 )
   check( ( status == Solver::kOK ) && ( iters == 1 ) ,
          "the bit on: kOK at the first iteration" );
  else
   check( iters > 1 , "the bit off: more than one iteration" );
  }

 for( auto & c : cp )
  delete_copy( c );

 if( failed ) {
  cout << "center_reeval_shf_test: " << failed << " check(s) failed"
       << endl;
  return( 1 );
  }
 cout << "center_reeval_shf_test: all checks passed" << endl;
 return( 0 );
 }

/*--------------------------------------------------------------------------*/
/*----------------- End File test_center_reeval_shf.cpp --------------------*/
/*--------------------------------------------------------------------------*/
