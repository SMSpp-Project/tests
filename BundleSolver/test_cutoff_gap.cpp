/*--------------------------------------------------------------------------*/
/*----------------------- File test_cutoff_gap.cpp -------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * Tester of dblCutOffGap of BundleSolver, the margin of a cutoff reached by
 * the stability centre.
 *
 * The Block is the maximization of the concave PolyhedralFunction
 *
 *     f( x ) = min{ x , 2 - x }
 *
 * of one free variable, whose maximum is v* = 1 at x = 1, while the
 * starting point x = 0 has f = 0. The two BundleSolver of
 * BSPar-cutoff-gap.txt have the cutoff 0.5, below v* and above f( 0 ); the
 * 1st has the margin dblCutOffGap 1 of BSCfg-cut-gap.txt, the 2nd none.
 * With the margin, the log has a line "cutoff gap: Fi = ... ~ Fi + v* = ...
 * ~ L = ... ~ D = ..." at each iteration with a fresh master, in the frame
 * of the minimization that BundleSolver does (Fi = -f at the centre, L =
 * -0.5), and the tester checks that (i) no trial point beyond the cutoff
 * stops compute(), (ii) there is no "optimal at the bound" exit, (iii) the
 * cutoff is not the lower bound of the master, i.e., some line has Fi + v*
 * below L, and (iv) compute() ends with kCutOff at a centre beyond the
 * cutoff, the last line having Fi <= L and D <= dblCutOffGap ( L - Fi ).
 * Then (v), on a copy whose PolyhedralFunction has no upper bound, after
 * the same run every linearization of the global pool is deleted, which
 * leaves the centre and its value as they are and the bundle empty, and
 * compute() is called again: its first master, with no model of the
 * function but the fictitious bound of MasterProblemBlock, predicts
 * nothing, so its v* is not fresh and there is no line, while the global
 * lower bound of the previous call, still valid since the function has not
 * changed, ends compute() with kCutOff at once, with no evaluation.
 * Without the margin, compute() ends with kCutOff at the first trial point
 * beyond the cutoff, with no such line. The tester also checks that
 * dblCutOffGap has its index, name and default, and that NaN and negative
 * values are rejected.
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
#include <cstdio>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <sstream>
#include <stdexcept>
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
const double CUT = 0.5;      ///< dblUpCutOff of BSPar-cutoff-gap.txt
const double GAP = 1;        ///< dblCutOffGap of BSCfg-cut-gap.txt

static int failed = 0;

/*--------------------------------------------------------------------------*/

static void check( bool ok , const std::string & what )
{
 cout << ( ok ? GREEN( ok ) : RED( KO ) ) << "   " << what << endl;
 if( ! ok )
  ++failed;
 }

/*--------------------------------------------------------------------------*/

/// a copy of the Block, with the BundleSolver of BSPar-cutoff-gap.txt

struct Copy {
 AbstractBlock * root = nullptr;      ///< the Block
 PolyhedralFunction * pf = nullptr;   ///< the function
 std::vector< ColVariable > * x = nullptr;  ///< the variable
 BlockSolverConfig * bsc = nullptr;   ///< the BlockSolverConfig
 BundleSolver * slvr = nullptr;       ///< the Solver that runs
 std::ostringstream log;              ///< its log
 };

/*--------------------------------------------------------------------------*/

/// a copy, with the k-th BundleSolver of BSPar-cutoff-gap.txt registered
/** The upper bound of the PolyhedralFunction is \p bnd. */

static void make_copy( Copy & cp , Index k , double bnd = BND )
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

 MultiVector A = { { 1 } , { -1 } };
 RealVector b = { 0 , 2 };
 PolyhedralFunction::VarVector vars = { &(*cp.x)[ 0 ] };

 auto sub = new AbstractBlock( cp.root );
 cp.pf = new PolyhedralFunction( std::move( vars ) , std::move( A ) ,
                                 std::move( b ) , bnd , false );
 auto objs = new FRealObjective( sub , cp.pf );
 objs->set_sense( Objective::eMax , eNoMod );
 sub->set_objective( objs , eNoMod );
 cp.root->add_nested_Block( sub );

 cp.bsc = dynamic_cast< BlockSolverConfig * >(
                     Configuration::deserialize( "BSPar-cutoff-gap.txt" ) );
 if( ! cp.bsc ) {
  cerr << "Error: BSPar-cutoff-gap.txt does not hold a BlockSolverConfig"
       << endl;
  exit( 1 );
  }
 cp.bsc->apply( cp.root );

 cp.slvr = dynamic_cast< BundleSolver * >(
       *std::next( cp.root->get_registered_solvers().begin() , k ) );
 if( ! cp.slvr ) {
  cerr << "Error: the Solver " << k << " of BSPar-cutoff-gap.txt is not a "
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

/// a line "cutoff gap: Fi = ... ~ Fi + v* = ... ~ L = ... ~ D = ..."

struct GapLine {
 double Fi , Fv , L , D;
 };

/*--------------------------------------------------------------------------*/

static std::vector< GapLine > gap_lines( const std::string & log )
{
 std::vector< GapLine > lines;
 std::istringstream is( log );
 std::string line;
 while( std::getline( is , line ) ) {
  const auto p = line.find( "cutoff gap: " );
  if( p == std::string::npos )
   continue;
  GapLine g;
  if( std::sscanf( line.c_str() + p ,
                   "cutoff gap: Fi = %lf ~ Fi + v* = %lf ~ L = %lf ~ D = %lf" ,
                   & g.Fi , & g.Fv , & g.L , & g.D ) == 4 )
   lines.push_back( g );
  }
 return( lines );
 }

/*--------------------------------------------------------------------------*/

/// dblCutOffGap by index and by name, its default and its rejected values

static void check_parameter( void )
{
 auto s = dynamic_cast< BundleSolver * >(
                                  Solver::new_Solver( "BundleSolver" ) );
 if( ! s ) {
  check( false , "a BundleSolver out of the factory" );
  return;
  }

 const auto idx = s->dbl_par_str2idx( "dblCutOffGap" );
 check( idx == BundleSolver::dblCutOffGap , "dblCutOffGap has its index" );
 check( s->dbl_par_idx2str( BundleSolver::dblCutOffGap ) == "dblCutOffGap" ,
        "dblCutOffGap has its name" );
 check( std::isinf( s->get_dflt_dbl_par( BundleSolver::dblCutOffGap ) ) &&
        std::isinf( s->get_dbl_par( BundleSolver::dblCutOffGap ) ) ,
        "dblCutOffGap is Inf by default" );
 s->set_par( idx , 0.5 );
 check( s->get_dbl_par( idx ) == 0.5 , "dblCutOffGap set to 0.5 by index" );
 check( s->get_dbl_par( BundleSolver::dblMPXRefTol ) == 0 ,
        "dblMPXRefTol is not touched" );

 auto rejected = [ & ]( double v ) {
  try {
   s->set_par( idx , v );
   }
  catch( const std::invalid_argument & ) {
   return( s->get_dbl_par( idx ) == 0.5 );
   }
  return( false );
  };
 check( rejected( -1 ) , "a negative dblCutOffGap is rejected" );
 check( rejected( std::numeric_limits< double >::quiet_NaN() ) ,
        "a NaN dblCutOffGap is rejected" );

 delete s;
 }

/*--------------------------------------------------------------------------*/

int main( void )
{
 cout << std::setprecision( 10 );

 check_parameter();

 const char * const name[] = { "the margin" , "no margin" };
 Copy cp[ 2 ];

 for( Index k = 0 ; k < 2 ; ++k ) {
  make_copy( cp[ k ] , k );
  auto & c = cp[ k ];

  // the starting point is below the cutoff, otherwise the centre would
  // stop compute() at once and the run would prove nothing
  (*c.x)[ 0 ].set_value( 0 );
  c.pf->compute();
  const double f0 = c.pf->get_value();
  check( f0 < CUT , std::string( name[ k ] ) + ": f( x0 ) = " +
         std::to_string( f0 ) + " below the cutoff" );

  const int status = c.slvr->compute( false );
  const double v = c.slvr->get_lb();
  const std::string log = c.log.str();
  const auto lines = gap_lines( log );
  const bool at_point =
                  ( log.find( "            stop (cutoff)" ) != string::npos );
  const bool at_bound =
                  ( log.find( "optimal at the bound" ) != string::npos );
  cout << name[ k ] << ": status " << status << ", value " << v << ", "
       << lines.size() << " cutoff gap lines" << endl;

  if( k == 0 ) {
   check( ! at_point , "(i) no stop at a trial point beyond the cutoff" );
   check( ! at_bound , "(ii) no stop optimal at the bound" );
   bool below = false;
   for( const auto & g : lines )
    if( g.Fv < g.L )
     below = true;
   check( below , "(iii) the model goes below the cutoff" );
   check( ( status == Solver::kCutOff ) && ( v >= CUT ) ,
          "(iv) kCutOff at a value beyond the cutoff" );
   check( ( ! lines.empty() ) && ( lines.back().Fi <= lines.back().L ) &&
          ( lines.back().D <= GAP * ( lines.back().L - lines.back().Fi ) ) ,
          "(iv) the centre within the margin at the end" );
   }
  else {
   check( ( status == Solver::kCutOff ) && ( v >= CUT ) && at_point ,
          "kCutOff at the first trial point beyond the cutoff" );
   check( lines.empty() , "no cutoff gap line" );
   }
  }

 // (v) the centre of the run with the margin, with no model of the function
 Copy nm;
 make_copy( nm , 0 , std::numeric_limits< double >::infinity() );
 (*nm.x)[ 0 ].set_value( 0 );
 const int st1 = nm.slvr->compute( false );
 check( ( st1 == Solver::kCutOff ) && ( nm.slvr->get_lb() >= CUT ) ,
        "(v) with no bound, kCutOff at a value beyond the cutoff" );
 Block::Subset all;
 const Index gp = nm.pf->get_int_par( C05Function::intGPMaxSz );
 for( Index n = 0 ; n < gp ; ++n )
  if( nm.pf->is_linearization_there( n ) )
   all.push_back( n );
 nm.pf->delete_linearizations( std::move( all ) , true );
 nm.log.str( "" );
 const int st2 = nm.slvr->compute( false );
 const double v2 = nm.slvr->get_lb();
 const std::string log2 = nm.log.str();
 const auto lines2 = gap_lines( log2 );
 cout << "no model: status " << st2 << ", value " << v2 << ", "
      << lines2.size() << " cutoff gap lines" << endl;
 check( lines2.empty() , "(v) no line with no model" );
 check( ( st2 == Solver::kCutOff ) && ( v2 >= CUT ) &&
        ( log2.find( " evaluations 0 " ) != string::npos ) ,
        "(v) kCutOff at once by the global lower bound" );
 delete_copy( nm );

 for( auto & c : cp )
  delete_copy( c );

 if( failed ) {
  cout << "cutoff_gap_test: " << failed << " check(s) failed" << endl;
  return( 1 );
  }
 cout << "cutoff_gap_test: all checks passed" << endl;
 return( 0 );
 }

/*--------------------------------------------------------------------------*/
/*-------------------- End File test_cutoff_gap.cpp ------------------------*/
/*--------------------------------------------------------------------------*/
