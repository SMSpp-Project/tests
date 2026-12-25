/*--------------------------------------------------------------------------*/
/*----------------------- File test_cutoff_frc.cpp -------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * Tester of bit 0 of intFrcLstSS of BundleSolver after a kCutOff: the
 * components are computed at the returned point at the end of compute()
 * also when the cutoff stops the method at a stability centre whose
 * components were computed before a Modification.
 *
 * The Block is the maximization of the concave PolyhedralFunction
 *
 *     f( x ) = min{ 1 + x , 1 - x }
 *
 * of one free variable, whose maximum is v* = 1 at x = 0. The BundleSolver
 * of BSPar-cutoff-frc.txt has bit 0 of intFrcLstSS and the cutoff 1.25 of
 * BSCfg-cut-frc.txt, so that the first compute() ends with kOK at the
 * maximum. Then the tester raises all the constants by 0.5 without a
 * Modification and sends to the Observer of the function the
 * C05FunctionMod of type AlphaChanged with an empty which() and shift()
 * 0.5, which says exactly that, since no C05Function of the core issues one
 * with a finite shift(). In the second compute() the centre is worth 1.5,
 * beyond the cutoff, and the method stops with kCutOff at once: the log has
 * the line "Recomputing the current point", since what the components gave
 * at the centre is that of the function before the change.
 *
 * The master is the BDMinQuadSolver of BSCfg-bdmq.txt.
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
#include <memory>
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

using MultiVector = PolyhedralFunction::MultiVector;
using RealVector = PolyhedralFunction::RealVector;

#define RED( x )   "\x1B[31m" #x "\033[0m"
#define GREEN( x ) "\x1B[32m" #x "\033[0m"

const double ACC = 1e-6;     ///< dblRelAcc of BSCfg-bdmq.txt
const double BND = 1e+6;     ///< the upper bound of the PolyhedralFunction
const double DELTA = 0.5;    ///< the change of the constants

static int failed = 0;

/*--------------------------------------------------------------------------*/

static void check( bool ok , const std::string & what )
{
 cout << ( ok ? GREEN( ok ) : RED( KO ) ) << "   " << what << endl;
 if( ! ok )
  ++failed;
 }

/*--------------------------------------------------------------------------*/

int main( void )
{
 cout << std::setprecision( 10 );

 auto root = new AbstractBlock();
 auto x = new std::vector< ColVariable >( 1 );
 root->add_static_variable( *x , "x" );

 // the linear part, all 0
 LinearFunction::v_coeff_pair pairs( 1 );
 pairs[ 0 ] = std::make_pair( &(*x)[ 0 ] , 0.0 );
 auto obj0 = new FRealObjective( root ,
                                 new LinearFunction( std::move( pairs ) ) );
 obj0->set_sense( Objective::eMax , eNoMod );
 root->set_objective( obj0 , eNoMod );

 MultiVector A = { { 1 } , { -1 } };
 RealVector b = { 1 , 1 };
 PolyhedralFunction::VarVector vars = { &(*x)[ 0 ] };

 auto sub = new AbstractBlock( root );
 auto pf = new PolyhedralFunction( std::move( vars ) , std::move( A ) ,
                                   std::move( b ) , BND , false );
 auto objs = new FRealObjective( sub , pf );
 objs->set_sense( Objective::eMax , eNoMod );
 sub->set_objective( objs , eNoMod );
 root->add_nested_Block( sub );

 auto bsc = dynamic_cast< BlockSolverConfig * >(
                     Configuration::deserialize( "BSPar-cutoff-frc.txt" ) );
 if( ! bsc ) {
  cerr << "Error: BSPar-cutoff-frc.txt does not hold a BlockSolverConfig"
       << endl;
  return( 1 );
  }
 bsc->apply( root );
 auto slvr = dynamic_cast< BundleSolver * >(
                              root->get_registered_solvers().front() );
 if( ! slvr ) {
  cerr << "Error: the Solver of BSPar-cutoff-frc.txt is not a BundleSolver"
       << endl;
  return( 1 );
  }
 std::ostringstream log;
 slvr->set_log( &log );

 // the first compute(): the cutoff is never reached
 auto status = slvr->compute( false );
 const double v0 = slvr->get_lb();
 cout << "first compute(): status " << status << ", value " << v0 << endl;
 check( ( status == Solver::kOK ) && ( std::abs( v0 - 1 ) <= 10 * ACC ) ,
        "kOK at the maximum 1 first (else the instance is not built)" );

 // all the constants raised by DELTA, and the Modification that says it
 pf->modify_constants( RealVector( { 1 + DELTA , 1 + DELTA } ) ,
                       Block::Range( 0 , 2 ) , eNoMod );
 pf->get_Observer()->add_Modification(
                 std::make_shared< C05FunctionMod >(
                      pf , C05FunctionMod::AlphaChanged , Block::Subset() ,
                      DELTA ) );

 // the second compute(): the centre is beyond the cutoff
 log.str( "" );
 status = slvr->compute( false );
 const double v1 = slvr->get_lb();
 const bool recomputed = ( log.str().find( "Recomputing the current point" )
                           != std::string::npos );
 cout << "second compute(): status " << status << ", value " << v1
      << ", recomputed " << ( recomputed ? "yes" : "no" ) << endl;
 check( status == Solver::kCutOff , "kCutOff after the change" );
 check( std::abs( v1 - ( 1 + DELTA ) ) <= 10 * ACC ,
        "the value of the centre after the change" );
 check( recomputed , "the components computed again at the centre" );

 bsc->clear();
 bsc->apply( root );
 delete bsc;
 delete root;

 if( failed ) {
  cout << "cutoff_frc_test: " << failed << " check(s) failed" << endl;
  return( 1 );
  }
 cout << "cutoff_frc_test: all checks passed" << endl;
 return( 0 );
 }

/*--------------------------------------------------------------------------*/
/*-------------------- End File test_cutoff_frc.cpp ------------------------*/
/*--------------------------------------------------------------------------*/
