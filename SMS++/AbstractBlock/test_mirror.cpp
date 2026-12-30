/*--------------------------------------------------------------------------*/
/*-------------------------- File test.cpp ---------------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * Tester for AbstractBlock::mirror(), i.e., for the copy of the abstract
 * representation of a Block that any Block has without having written a line
 * for it.
 *
 * The copy is checked to be the same problem as the original, by solving the
 * two with the same Solver and comparing the optimal values; to move solution
 * information back to the original; and to follow the original when this
 * changes, which an UpdateSolver attached to the latter does by mapping every
 * Modification forward.
 *
 * Two originals are used: an AbstractBlock carrying one object of each kind
 * the mirror knows, inner Block comprised, and a BinaryKnapsackBlock, which
 * has a physical representation of its own and generates its abstract one.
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

#include "common_utils.h"

// the SMS++ classes from the C++20 modules if SMSPP_TESTS_IMPORT is defined
// [see SMSpp_TESTS_IMPORT in CMakeLists.txt of the tests], else from the
// headers
#ifdef SMSPP_TESTS_IMPORT
import smspp;
import smspp.binaryknapsackblock;
#else
#include "AbstractBlock.h"
#include "BinaryKnapsackBlock.h"
#include "BlockSolverConfig.h"
#include "ColVariable.h"
#include "DQuadFunction.h"
#include "FRealObjective.h"
#include "FRowConstraint.h"
#include "LinearFunction.h"
#include "OneVarConstraint.h"
#include "Solver.h"
#include "UpdateSolver.h"
#endif

/*--------------------------------------------------------------------------*/
/*-------------------------------- USING -----------------------------------*/
/*--------------------------------------------------------------------------*/

using namespace SMSpp_di_unipi_it;

/*--------------------------------------------------------------------------*/
/*----------------------------- GLOBALS ------------------------------------*/
/*--------------------------------------------------------------------------*/

static int failed = 0;

/// the :MILPSolver to solve with, the first of these in the factory being
/// used unless one is named on the command line

static const std::vector< std::string > SolverNames =
 { "CPXMILPSolver" , "GRBMILPSolver" , "HiGHSMILPSolver" , "SCIPMILPSolver" };

static std::string solver_name;

/*--------------------------------------------------------------------------*/
/*------------------------------ FUNCTIONS ---------------------------------*/
/*--------------------------------------------------------------------------*/
/// an AbstractBlock that deletes its Objective, which an AbstractBlock does
/// not do with one given to it by set_objective() [see Block::set_objective()]

class OwnBlock : public AbstractBlock {
 public:
 explicit OwnBlock( Block * father = nullptr ) : AbstractBlock( father ) {}
 ~OwnBlock() override {
  const auto obj = get_objective();
  reset_objective();
  delete obj;
  }
 };

/*--------------------------------------------------------------------------*/
/// tells the Block whose groups are groups that the container c of the
/// last of them is its own, which it then deletes [see
/// BaseGroup::set_storage_deleter()]

template< class C >
static void owned( const Vec_Group & groups , C * c )
{
 groups.back()->set_storage_deleter( [ c ]( void ) { delete c; } );
 }

/*--------------------------------------------------------------------------*/

static void check( const std::string & what , double a , double b ,
                   double eps );

/*--------------------------------------------------------------------------*/
/// solves \p blck with the Solver the command line asks for
/** Attaches the Solver to \p blck, computes, and detaches it. Note that
 * clearing a BlockSolverConfig un-registers *every* Solver of the Block and
 * deletes it, so whoever holds one of its own takes it off first. */

static double solve( Block * blck )
{
 if( ! Solver::has_Solver( solver_name ) ) {
  std::cerr << "no Solver " << solver_name << " in the factory" << std::endl;
  std::exit( 1 );
  }

 auto bsc = new BlockSolverConfig();
 bsc->add_ComputeConfig( std::string( solver_name ) , nullptr );
 bsc->apply( blck );

 auto slvr = blck->get_registered_solvers().back();
 slvr->compute();
 const double value = slvr->get_var_value();

 bsc->clear();
 bsc->apply( blck );
 delete bsc;

 return( value );
 }

/*--------------------------------------------------------------------------*/
/// solves the original and the copy and compares, keeping \p us attached

static void check_pair( const std::string & what , Block * orig ,
                        Block * copy , Solver * us )
{
 orig->unregister_Solver( us , false );
 const double a = solve( orig );
 const double b = solve( copy );
 orig->register_Solver( us );
 check( what , a , b , 1e-9 );
 }

/*--------------------------------------------------------------------------*/

static void check( const std::string & what , double a , double b ,
                   double eps )
{
 const bool ok = std::abs( a - b ) <= eps * std::max( 1.0 , std::abs( a ) );

 std::cout << std::left << std::setw( 36 ) << what << std::right
           << std::setw( 14 ) << std::setprecision( 10 ) << a
           << std::setw( 14 ) << b << ( ok ? "   OK" : "   *** DIFFERENT" )
           << std::endl;

 if( ! ok )
  ++failed;
 }

/*--------------------------------------------------------------------------*/
/// an AbstractBlock with one object of each kind the mirror knows
/** Static and dynamic Constraint, the OneVarConstraint that carry the bounds,
 * FRowConstraint over a LinearFunction, a quadratic Objective, and an inner
 * Block whose Constraint is written in the Variable of the father as well as
 * in its own, which is what a copy has to keep. Every Variable is continuous:
 * the Objective is quadratic, and a general-purpose Solver does not take an
 * integer Variable there. With \p linear, the Objective is its linear part,
 * which is what the inner Block can be summed into [see
 * AbstractBlock::mirror()]. */

static AbstractBlock * build_toy( bool linear = false )
{
 auto ab = new OwnBlock();
 ab->set_name( std::string( "toy" ) );

 auto x = new std::vector< ColVariable >( 4 );
 for( auto & var : *x )
  var.set_type( ColVariable::kContinuous , eNoMod );
 ab->add_static_variable( *x , "x" );
 owned( ab->get_static_variable_groups() , x );

 auto bx = new std::vector< BoxConstraint >( 4 );
 for( Index i = 0 ; i < 4 ; ++i ) {
  (*bx)[ i ].set_variable( & (*x)[ i ] , eNoMod );
  (*bx)[ i ].set_lhs( 0 , eNoMod );
  (*bx)[ i ].set_rhs( 3 , eNoMod );
  }
 ab->add_static_constraint( *bx , "box" );
 owned( ab->get_static_constraint_groups() , bx );

 auto nn = new std::vector< NNConstraint >( 1 );
 (*nn)[ 0 ].set_variable( & (*x)[ 0 ] , eNoMod );
 ab->add_static_constraint( *nn , "nonneg" );
 owned( ab->get_static_constraint_groups() , nn );

 auto rows = new std::list< FRowConstraint >( 2 );
 auto it = rows->begin();
 it->set_function( new LinearFunction( { { & (*x)[ 0 ] , 1 } ,
                                         { & (*x)[ 1 ] , 1 } ,
                                         { & (*x)[ 2 ] , 1 } ,
                                         { & (*x)[ 3 ] , 1 } } ) , eNoMod );
 it->set_lhs( 4 , eNoMod );
 it->set_rhs( Inf< double >() , eNoMod );
 ++it;
 it->set_function( new LinearFunction( { { & (*x)[ 0 ] , 1 } ,
                                         { & (*x)[ 1 ] , -1 } } ) , eNoMod );
 it->set_lhs( - Inf< double >() , eNoMod );
 it->set_rhs( 1 , eNoMod );
 ab->add_dynamic_constraint( *rows , "rows" );
 owned( ab->get_dynamic_constraint_groups() , rows );

 Function * of;
 if( linear )
  of = new LinearFunction( { { & (*x)[ 0 ] , 3 } , { & (*x)[ 1 ] , 2 } ,
                             { & (*x)[ 2 ] , -1 } , { & (*x)[ 3 ] , 1 } } );
 else
  of = new DQuadFunction( { { & (*x)[ 0 ] , 3 , 1 } ,
                            { & (*x)[ 1 ] , 2 , 0 } ,
                            { & (*x)[ 2 ] , -1 , 0.5 } ,
                            { & (*x)[ 3 ] , 1 , 0 } } );
 auto obj = new FRealObjective( ab , of );
 obj->set_sense( Objective::eMin , eNoMod );
 ab->set_objective( obj , eNoMod );

 auto in = new OwnBlock( ab );
 in->set_name( std::string( "inner" ) );

 auto y = new std::vector< ColVariable >( 2 );
 for( auto & var : *y )
  var.set_type( ColVariable::kPosUnitary , eNoMod );
 in->add_static_variable( *y , "y" );
 owned( in->get_static_variable_groups() , y );

 auto irows = new std::vector< FRowConstraint >( 1 );
 (*irows)[ 0 ].set_function( new LinearFunction(
                              { { & (*y)[ 0 ] , 1 } , { & (*y)[ 1 ] , 1 } ,
                                { & (*x)[ 0 ] , -1 } } ) , eNoMod );
 (*irows)[ 0 ].set_lhs( - Inf< double >() , eNoMod );
 (*irows)[ 0 ].set_rhs( 0 , eNoMod );
 in->add_static_constraint( *irows , "link" );
 owned( in->get_static_constraint_groups() , irows );

 auto iof = new LinearFunction( { { & (*y)[ 0 ] , -2 } ,
                                  { & (*y)[ 1 ] , -3 } } );
 auto iobj = new FRealObjective( in , iof );
 iobj->set_sense( Objective::eMin , eNoMod );
 in->set_objective( iobj , eNoMod );

 ab->add_nested_Block( in );

 return( ab );
 }

/*--------------------------------------------------------------------------*/
/*-------------------------------- main() ----------------------------------*/
/*--------------------------------------------------------------------------*/

int main( int argc , char ** argv )
{
 docopt_desc = "SMS++ AbstractBlock::mirror() test.\n";
 filename_optional = true;   // the positional is the name of the Solver
 // the positional argument names the Solver, and the configurations
 // are fixed: no -B, -F, -S, -E or -R
 override_short_opt( 'B' );
 override_short_opt( 'F' );
 override_short_opt( 'S' );
 override_short_opt( 'E' );
 override_short_opt( 'R' );
 process_args( argc , argv );

 if( ! filename.empty() )
  solver_name = filename;
 else
  solver_name = first_Solver_of( SolverNames ,
                                 "the checks of the mirrored Block" );

 if( solver_name.empty() )
  return( 0 );

 std::cout << std::left << std::setw( 36 ) << "case" << std::right
           << std::setw( 14 ) << "original" << std::setw( 14 ) << "mirror"
           << std::endl;

 {  // an AbstractBlock with an inner Block and a quadratic Objective - - - -

  auto orig = build_toy();
  auto copy = new AbstractBlock();
  copy->mirror( orig );

  for( auto & issue : copy->get_mirror_issues() )
   std::cerr << "  issue: " << issue << std::endl;

  check( "toy" , solve( orig ) , solve( copy ) , 1e-9 );

  // the solution of the copy written back into the original
  copy->mirror_write();
  double diff = 0;
  auto xo = orig->get_static_variable_v< ColVariable >( 0 );
  for( auto & var : *xo )
   diff += std::abs( var.get_value() -
                     copy->mirror_of( & var )->get_value() );
  check( "gap after mapping back" , 0 , diff , 0 );

  delete copy;
  delete orig;
  }

 {  // the inner Block copied into the root of the copy - - - - - - - - - - -

  /* What a Solver reading the root of a Block and one component per inner
   * Block is given when the inner Block is part of the root [see
   * AbstractBlock::mirror()]: the same problem, the Objective of the inner
   * Block being summed into that of the root with its weight. */

  auto orig = build_toy( true );
  orig->get_nested_Block( 0 )->set_objective_weight( 2 , eNoMod );
  auto copy = new AbstractBlock();
  copy->mirror( orig , { 0 } );

  for( auto & issue : copy->get_mirror_issues() )
   std::cerr << "  issue: " << issue << std::endl;

  check( "flat copy: issues" , 0 , copy->get_mirror_issues().size() , 0 );
  check( "flat copy: inner Block" , 0 , copy->get_number_nested_Blocks() ,
         0 );
  check( "flat copy: copy of the inner one" , 1 ,
         copy->mirror_of_Block( orig->get_nested_Block( 0 ) ) == copy , 0 );
  check( "flat copy" , solve( orig ) , solve( copy ) , 1e-9 );

  // the solution of the copy written back into the inner Block too
  copy->mirror_write();
  double diff = 0;
  auto yo = orig->get_nested_Block( 0 )->get_static_variable_v<
                                                           ColVariable >( 0 );
  for( auto & var : *yo )
   diff += std::abs( var.get_value() -
                     copy->mirror_of( & var )->get_value() );
  check( "flat copy: gap after mapping back" , 0 , diff , 0 );

  delete copy;
  delete orig;
  }

 {  // a Block that is not an AbstractBlock, and a change of it - - - - - - -

  auto bkb = new BinaryKnapsackBlock();
  const Index n = 12;
  BinaryKnapsackBlock::doubleVec weights( n ) , profits( n );
  for( Index i = 0 ; i < n ; ++i ) {
   weights[ i ] = 3 + ( ( 7 * i ) % 11 );
   profits[ i ] = 5 + ( ( 13 * i ) % 17 );
   }
  bkb->load( n , 30 , weights , profits );
  bkb->generate_abstract_variables();
  bkb->generate_abstract_constraints();
  bkb->generate_objective();

  auto copy = new AbstractBlock();
  copy->mirror( bkb );

  for( auto & issue : copy->get_mirror_issues() )
   std::cerr << "  issue: " << issue << std::endl;

  check( "knapsack" , solve( bkb ) , solve( copy ) , 1e-9 );

  /* An UpdateSolver attached to the original maps forward to the copy every
   * Modification the original issues, which is what keeps the two the same
   * problem with nobody writing a line. */

  auto us = new UpdateSolver( copy );
  bkb->register_Solver( us );

  if( auto cnst = bkb->get_static_constraint< FRowConstraint >( 0 ) ) {
   cnst->set_rhs( 20 );
   check_pair( "after the capacity is changed" , bkb , copy , us );
   }

  if( auto obj = dynamic_cast< FRealObjective * >( bkb->get_objective() ) )
   if( auto lf = dynamic_cast< LinearFunction * >( obj->get_function() ) ) {
    lf->modify_coefficient( 0 , 100 );
    check_pair( "after a profit is changed" , bkb , copy , us );
    }

  auto var = bkb->get_static_variable_v< ColVariable >( 0 );
  if( var && ( var->size() > 1 ) ) {
   (*var)[ 1 ].set_value( 0 );
   (*var)[ 1 ].is_fixed( true , eModBlck );
   check_pair( "after a Variable is fixed" , bkb , copy , us );
   }

  bkb->unregister_Solver( us , false );
  delete us;
  delete copy;
  delete bkb;
  }

 std::cout << ( failed ? "*** SOME TEST FAILED" : "All tests passed!!" )
           << std::endl;

 return( failed );
 }

/*--------------------------------------------------------------------------*/
/*---------------------------- End File test.cpp ---------------------------*/
/*--------------------------------------------------------------------------*/
