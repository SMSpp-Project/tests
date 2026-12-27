/*--------------------------------------------------------------------------*/
/*---------------------------- File test_bds.cpp ---------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * Validation test for BendersDecompositionSolver on a small two-stage linear
 * program that the test writes itself out of AbstractBlock, so that it
 * needs no Block but the ones of the core library.
 *
 * Two equivalent models of the same problem are built:
 *
 * - a *monolithic* AbstractBlock (the first-stage Variable y and the
 *   second-stage Variable x in one Block) solved by a :MILPSolver, giving the
 *   reference optimum;
 *
 * - a *structured* AbstractBlock (a master Block with y, one nested sub-Block
 *   with x whose Constraint couple y) solved by
 *   BendersDecompositionSolver.
 *
 * The test checks that the two optima coincide within a relative tolerance.
 *
 * \author Antonio Frangioni \n
 *         Dipartimento di Informatica \n
 *         Universita' di Pisa \n
 *
 * \author Donato Meoli \n
 *         Dipartimento di Informatica \n
 *         Universita' di Pisa \n
 *
 * \copyright &copy; by Antonio Frangioni, Donato Meoli
 */
/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include <algorithm>
#include <cmath>
#include <iostream>
#include <random>
#include <stdexcept>
#include <vector>

#include <boost/multi_array.hpp>

// the SMS++ classes from the C++20 modules if SMSPP_TESTS_IMPORT is defined
// [see SMSpp_TESTS_IMPORT in CMakeLists.txt of the tests], else from the
// headers
#ifdef SMSPP_TESTS_IMPORT
import smspp;
import smspp.bendersdecompositionsolver;
#else
#include "AbstractBlock.h"
#include "BendersDecompositionSolver.h"
#include "BlockSolverConfig.h"
#include "ColVariable.h"
#include "FakeSolver.h"
#include "FRealObjective.h"
#include "FRowConstraint.h"
#include "LinearFunction.h"
#include "Objective.h"
#include "OneVarConstraint.h"
#endif

using namespace SMSpp_di_unipi_it;

/*--------------------------------------------------------------------------*/
/*------------------------------ THE INSTANCE ------------------------------*/
/*--------------------------------------------------------------------------*/

// a small instance: M first-stage Variable, N second-stage rows
static const int M = 3;
static const int N = 4;
static const double fixed_cost[ M ] = { 5 , 7 , 6 };
static const double capacity [ M ] = { 3 , 3 , 3 };
static const double demand   [ N ] = { 1 , 1 , 1 , 1 };
static const double cost[ M ][ N ] = { { 2 , 3 , 4 , 5 } ,
                                       { 4 , 1 , 2 , 3 } ,
                                       { 3 , 4 , 1 , 2 } };

// big-M cost of the slack of a row: it makes the subproblem always feasible
// (so only Benders optimality cuts are needed),
// while being large enough that the slack is never used at the optimum
static const double BigM = 1e2;

// the minimum shipment on every x of the instance that has one
static const double min_ship = 0.05;

using array_type = boost::multi_array< ColVariable , 2 >;

/*--------------------------------------------------------------------------*/
/*-------------------------------- CLASSES ---------------------------------*/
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
/*--------------------------- BLOCK BUILDERS -------------------------------*/
/*--------------------------------------------------------------------------*/

// add to block the second stage of one scenario s ( the Variable x[ s ] and
// its slack, the rows they satisfy and the Constraint that couples them to
// the master Variable y ) and its cost terms to obj. With nsub scenarios this
// gives a 2-stage Benders structure with nsub subproblems coupled through y.
// With x_min > 0 each x has that lower bound, a minimum shipment, which a
// feasibility cut has to count through the multipliers of the columns. With
// x_int the x are integer, which makes the scenario a mixed-integer problem

static void add_second_stage( AbstractBlock * block ,
                              std::vector< ColVariable > * y , int s ,
                              bool with_slack , LinearFunction * obj ,
                              double x_min = 0 , bool x_int = false )
{
 const std::string t = std::to_string( s );
 boost::array< array_type::index , 2 > shape = { M , N };
 auto x = new array_type( shape );
 for( auto p = x->data() ; p < x->data() + x->num_elements() ; ++p ) {
  p->is_positive( true );
  if( x_int )
   p->is_integer( true );
  }
 block->add_static_variable( * x , "x" + t );
 owned( block->get_static_variable_groups() , x );

 if( x_min > 0 ) {
  auto lb = new std::vector< LBConstraint >( M * N );
  for( int k = 0 ; k < M * N ; ++k ) {
   ( * lb )[ k ].set_variable( x->data() + k , eNoMod );
   ( * lb )[ k ].set_lhs( x_min , eNoMod );
   }
  block->add_static_constraint( * lb , "x_min" + t );
  owned( block->get_static_constraint_groups() , lb );
  }

 std::vector< ColVariable > * sl = nullptr;
 if( with_slack ) {
  sl = new std::vector< ColVariable >( N );
  for( auto & v : * sl ) v.is_positive( true );
  block->add_static_variable( * sl , "s" + t );
  owned( block->get_static_variable_groups() , sl );
  }

 auto dem = new std::vector< FRowConstraint >( N );
 for( int j = 0 ; j < N ; ++j ) {
  auto f = new LinearFunction();
  for( int i = 0 ; i < M ; ++i )
   f->add_variable( & ( * x )[ i ][ j ] , 1 );
  if( with_slack )
   f->add_variable( & ( * sl )[ j ] , 1 );
  ( * dem )[ j ].set_function( f );
  ( * dem )[ j ].set_both( 1 );
  }
 block->add_static_constraint( * dem , "demand" + t );
 owned( block->get_static_constraint_groups() , dem );

 // the capacity Constraint couple the master y into the scenario
 auto cap = new std::vector< FRowConstraint >( M );
 for( int i = 0 ; i < M ; ++i ) {
  auto f = new LinearFunction();
  for( int j = 0 ; j < N ; ++j )
   f->add_variable( & ( * x )[ i ][ j ] , demand[ j ] );
  f->add_variable( & ( * y )[ i ] , - capacity[ i ] );
  ( * cap )[ i ].set_function( f );
  ( * cap )[ i ].set_lhs( - Inf< double >() );
  ( * cap )[ i ].set_rhs( 0 );
  }
 block->add_static_constraint( * cap , "capacity" + t );
 owned( block->get_static_constraint_groups() , cap );

 for( int i = 0 ; i < M ; ++i )
  for( int j = 0 ; j < N ; ++j )
   obj->add_variable( & ( * x )[ i ][ j ] , cost[ i ][ j ] );
 if( with_slack )
  for( int j = 0 ; j < N ; ++j )
   obj->add_variable( & ( * sl )[ j ] , BigM );
 }

/*--------------------------------------------------------------------------*/

// allocate and configure the master Variable y

static std::vector< ColVariable > * make_y( bool set_start ,
					    bool integer = false )
{
 auto y = new std::vector< ColVariable >( M );
 for( auto & y_i : * y ) {
  y_i.is_unitary( true );
  y_i.is_positive( true );
  if( integer )
   y_i.is_integer( true );
  if( set_start )
   y_i.set_value( 0.3 );  // start where the capacity Constraint bind non-
                          // degenerately, so the first Benders cut is
                          // informative
  }
 return( y );
 }

/*--------------------------------------------------------------------------*/

/* The Constraint of the first stage alone, the kind that ties the design of
 * consecutive periods: a ramp between consecutive y, and a minimum on their
 * sum that the starting point of make_y() violates, so that the method has
 * to leave it. Both are binding at the optimum. */

static const double ramp = 0.2;
static const double min_total = 1.6;

static void add_first_stage_rows( AbstractBlock * block ,
				  std::vector< ColVariable > * y )
{
 auto rows = new std::vector< FRowConstraint >( M );
 for( int i = 1 ; i < M ; ++i ) {
  auto f = new LinearFunction();
  f->add_variable( & ( * y )[ i ] , 1 );
  f->add_variable( & ( * y )[ i - 1 ] , -1 );
  ( * rows )[ i - 1 ].set_function( f );
  ( * rows )[ i - 1 ].set_lhs( - ramp );
  ( * rows )[ i - 1 ].set_rhs( ramp );
  }

 auto f = new LinearFunction();
 for( int i = 0 ; i < M ; ++i )
  f->add_variable( & ( * y )[ i ] , 1 );
 rows->back().set_function( f );
 rows->back().set_lhs( min_total );
 rows->back().set_rhs( Inf< double >() );

 block->add_static_constraint( * rows , "first_stage" );
 owned( block->get_static_constraint_groups() , rows );
 }

/*--------------------------------------------------------------------------*/

// the monolithic LP: y and all scenarios' x in a single Block (the reference
// model). With with_slack == false the demand can only be served through x, so
// the problem becomes infeasible for small y (used to exercise feasibility
// cuts)

static AbstractBlock * build_monolithic( bool with_slack = true ,
					 int nsub = 1 ,
					 bool integer = false ,
					 bool first_stage = false ,
					 double x_min = 0 ,
					 bool x_int = false )
{
 auto block = new OwnBlock();
 auto y = make_y( false , integer );
 block->add_static_variable( * y , "y" );
 owned( block->get_static_variable_groups() , y );
 if( first_stage )
  add_first_stage_rows( block , y );

 auto f = new LinearFunction();
 for( int i = 0 ; i < M ; ++i )
  f->add_variable( & ( * y )[ i ] , fixed_cost[ i ] );
 for( int s = 0 ; s < nsub ; ++s )
  add_second_stage( block , y , s , with_slack , f , x_min , x_int );

 auto obj = new FRealObjective( block , f );
 obj->set_sense( Objective::eMin );
 block->set_objective( obj );

 return( block );
 }

/*--------------------------------------------------------------------------*/

// the structured model: master Block with y, one nested sub-Block per scenario
// whose capacity Constraint couple y (the structure BendersDecompositionSolver
// expects, with nsub subproblems)

static AbstractBlock * build_structured( bool with_slack = true ,
					 int nsub = 1 ,
					 bool integer = false ,
					 bool first_stage = false ,
					 double x_min = 0 ,
					 bool x_int = false )
{
 auto root = new OwnBlock();
 auto y = make_y( true , integer );
 root->add_static_variable( * y , "y" );
 owned( root->get_static_variable_groups() , y );
 if( first_stage )
  add_first_stage_rows( root , y );

 auto df = new LinearFunction();
 for( int i = 0 ; i < M ; ++i )
  df->add_variable( & ( * y )[ i ] , fixed_cost[ i ] );
 auto robj = new FRealObjective( root , df );
 robj->set_sense( Objective::eMin );
 root->set_objective( robj );

 for( int s = 0 ; s < nsub ; ++s ) {
  auto sub = new OwnBlock( root );
  auto sf = new LinearFunction();
  add_second_stage( sub , y , s , with_slack , sf , x_min , x_int );
  auto sobj = new FRealObjective( sub , sf );
  sobj->set_sense( Objective::eMin );
  sub->set_objective( sobj );
  root->add_nested_Block( sub );
  }

 return( root );
 }

/*--------------------------------------------------------------------------*/

/* The same instance, with each scenario built as a tree: the second-stage
 * Variable that one first-stage Variable couples, and their cost, live in a
 * sub-Block of the scenario, which keeps the rows and the coupling
 * Constraint. This is the
 * shape a subproblem has whenever it is a model of its own rather than a bare
 * set of rows, and the Objective it is evaluated with is then the sum of
 * those of the Block it is made of; the separation problems that replicate it
 * have to reckon with all of them, which is what this instance checks. */

static AbstractBlock * build_nested( int nsub = 1 , double sigma = 1 )
{
 auto root = new OwnBlock();
 auto y = make_y( true , false );
 root->add_static_variable( * y , "y" );
 owned( root->get_static_variable_groups() , y );

 auto df = new LinearFunction();
 for( int i = 0 ; i < M ; ++i )
  df->add_variable( & ( * y )[ i ] , fixed_cost[ i ] );
 auto robj = new FRealObjective( root , df );
 robj->set_sense( Objective::eMin );
 root->set_objective( robj );

 for( int s = 0 ; s < nsub ; ++s ) {
  const std::string t = std::to_string( s );
  auto sub = new OwnBlock( root );

  // one sub-Block per first-stage Variable, carrying the second-stage
  // Variable it couples and their cost
  std::vector< std::vector< ColVariable > * > x( M );

  for( int i = 0 ; i < M ; ++i ) {
   auto loc = new OwnBlock( sub );
   x[ i ] = new std::vector< ColVariable >( N );
   for( auto & v : * x[ i ] )
    v.is_positive( true );
   loc->add_static_variable( * x[ i ] , "x" + t + "_" + std::to_string( i ) );
   owned( loc->get_static_variable_groups() , x[ i ] );
   if( sigma != 1 )
    loc->set_constraints_weight( sigma , eNoMod );

   auto lf = new LinearFunction();
   for( int j = 0 ; j < N ; ++j )
    lf->add_variable( & ( * x[ i ] )[ j ] , cost[ i ][ j ] );
   auto lobj = new FRealObjective( loc , lf );
   lobj->set_sense( Objective::eMin );
   loc->set_objective( lobj );

   sub->add_nested_Block( loc );
   }

  auto sl = new std::vector< ColVariable >( N );
  for( auto & v : * sl )
   v.is_positive( true );
  sub->add_static_variable( * sl , "s" + t );
  owned( sub->get_static_variable_groups() , sl );

  auto dem = new std::vector< FRowConstraint >( N );
  for( int j = 0 ; j < N ; ++j ) {
   auto f = new LinearFunction();
   for( int i = 0 ; i < M ; ++i )
    f->add_variable( & ( * x[ i ] )[ j ] , 1 / sigma );
   f->add_variable( & ( * sl )[ j ] , 1 );
   ( * dem )[ j ].set_function( f );
   ( * dem )[ j ].set_both( 1 );
   }
  sub->add_static_constraint( * dem , "demand" + t );
  owned( sub->get_static_constraint_groups() , dem );

  auto cap = new std::vector< FRowConstraint >( M );
  for( int i = 0 ; i < M ; ++i ) {
   auto f = new LinearFunction();
   for( int j = 0 ; j < N ; ++j )
    f->add_variable( & ( * x[ i ] )[ j ] , demand[ j ] / sigma );
   f->add_variable( & ( * y )[ i ] , - capacity[ i ] );
   ( * cap )[ i ].set_function( f );
   ( * cap )[ i ].set_lhs( - Inf< double >() );
   ( * cap )[ i ].set_rhs( 0 );
   }
  sub->add_static_constraint( * cap , "capacity" + t );
  owned( sub->get_static_constraint_groups() , cap );

  // the scenario itself only pays the slacks, the cost of the second stage
  // being in the Block it is made of
  auto sf = new LinearFunction();
  for( int j = 0 ; j < N ; ++j )
   sf->add_variable( & ( * sl )[ j ] , BigM );
  auto sobj = new FRealObjective( sub , sf );
  sobj->set_sense( Objective::eMin );
  sub->set_objective( sobj );

  root->add_nested_Block( sub );
  }

 return( root );
 }

/*--------------------------------------------------------------------------*/

// a sparse instance: each second-stage row is written over two first-stage
// Variable only, so that an infeasible subproblem has more than one way of
// being so, i.e., its dual has more than one extreme ray, and the coupling
// row i is written multiplied by row_scale[ i ] when scaled is true

static AbstractBlock * build_sparse( unsigned seed , bool scaled ,
				     int nsub = 4 )
{
 const int m = 6 , n = 12;
 std::mt19937 g( seed );
 std::uniform_real_distribution< double > u( 0 , 1 );

 std::vector< double > fc( m ) , cp( m ) , scale( m , 1 );
 std::vector< std::vector< double > > cs( m , std::vector< double >( n ) );
 std::vector< std::vector< int > > arc( m , std::vector< int >( n , 0 ) );
 for( int i = 0 ; i < m ; ++i ) {
  fc[ i ] = 5 + 10 * u( g );
  cp[ i ] = 3 + 4 * u( g );
  }
 for( int j = 0 ; j < n ; ++j ) {
  const int a = g() % m;
  int b = g() % m;
  if( b == a )
   b = ( a + 1 ) % m;
  arc[ a ][ j ] = arc[ b ][ j ] = 1;
  for( int i = 0 ; i < m ; ++i )
   cs[ i ][ j ] = 1 + 5 * u( g );
  }
 std::vector< std::vector< double > > dm( nsub , std::vector< double >( n ) );
 for( auto & d : dm )
  for( auto & dj : d )
   dj = 1 + 2 * u( g );
 if( scaled ) {
  std::uniform_real_distribution< double > e( -2 , 2 );
  for( auto & k : scale )
   k = std::pow( 10 , e( g ) );
  }

 auto root = new OwnBlock();
 auto y = new std::vector< ColVariable >( m );
 for( auto & yi : * y ) {
  yi.is_unitary( true );
  yi.is_positive( true );
  }
 root->add_static_variable( * y , "y" );
 owned( root->get_static_variable_groups() , y );
 auto df = new LinearFunction();
 for( int i = 0 ; i < m ; ++i )
  df->add_variable( & ( * y )[ i ] , fc[ i ] );
 auto robj = new FRealObjective( root , df );
 robj->set_sense( Objective::eMin );
 root->set_objective( robj );

 for( int s = 0 ; s < nsub ; ++s ) {
  auto sub = new OwnBlock( root );
  boost::array< array_type::index , 2 > shape = { m , n };
  auto x = new array_type( shape );
  for( auto q = x->data() ; q < x->data() + x->num_elements() ; ++q )
   q->is_positive( true );
  sub->add_static_variable( * x , "x" );
  owned( sub->get_static_variable_groups() , x );

  auto dem = new std::vector< FRowConstraint >( n );
  for( int j = 0 ; j < n ; ++j ) {
   auto f = new LinearFunction();
   for( int i = 0 ; i < m ; ++i )
    if( arc[ i ][ j ] )
     f->add_variable( & ( * x )[ i ][ j ] , 1 );
   ( * dem )[ j ].set_function( f );
   ( * dem )[ j ].set_both( dm[ s ][ j ] );
   }
  sub->add_static_constraint( * dem , "demand" );
  owned( sub->get_static_constraint_groups() , dem );

  auto cap = new std::vector< FRowConstraint >( m );
  for( int i = 0 ; i < m ; ++i ) {
   auto f = new LinearFunction();
   for( int j = 0 ; j < n ; ++j )
    if( arc[ i ][ j ] )
     f->add_variable( & ( * x )[ i ][ j ] , scale[ i ] );
   f->add_variable( & ( * y )[ i ] , - scale[ i ] * cp[ i ] );
   ( * cap )[ i ].set_function( f );
   ( * cap )[ i ].set_lhs( - Inf< double >() );
   ( * cap )[ i ].set_rhs( 0 );
   }
  sub->add_static_constraint( * cap , "capacity" );
  owned( sub->get_static_constraint_groups() , cap );

  auto sf = new LinearFunction();
  for( int i = 0 ; i < m ; ++i )
   for( int j = 0 ; j < n ; ++j )
    if( arc[ i ][ j ] )
     sf->add_variable( & ( * x )[ i ][ j ] , cs[ i ][ j ] );
  auto sobj = new FRealObjective( sub , sf );
  sobj->set_sense( Objective::eMin );
  sub->set_objective( sobj );
  root->add_nested_Block( sub );
  }

 return( root );
 }

/*--------------------------------------------------------------------------*/

/* An instance whose master has an optimal face of more than one point: one
 * first-stage Variable z in [ 0 , 1 ] at no cost and one subproblem, whose
 * value is v( z ) = K max{ 1 , 1 + d ( 3 - 10 z ) , 1 + d ( 10 z - 5 ) ,
 * 8 - 30 z , 30 z - 16 } with d tiny, i.e., the epigraph s of rows of z and
 * s. The cuts of the two pieces of slope d are where the value of the model
 * changes by less than dblRelAcc and by more than dblCutTol, hence the loop
 * has the optimum K to dblRelAcc some rounds before no cut is violated, and
 * it has to stop there: v_lb gives that value. */

static const double flat_K = 1e4;
static const double flat_d = 1e-7;

static AbstractBlock * build_flat( void )
{
 auto root = new OwnBlock();
 auto z = new std::vector< ColVariable >( 1 );
 ( * z )[ 0 ].is_unitary( true );
 ( * z )[ 0 ].is_positive( true );
 root->add_static_variable( * z , "z" );
 owned( root->get_static_variable_groups() , z );

 auto df = new LinearFunction();
 df->add_variable( & ( * z )[ 0 ] , 0 );
 auto robj = new FRealObjective( root , df );
 robj->set_sense( Objective::eMin );
 root->set_objective( robj );

 auto sub = new OwnBlock( root );
 auto s = new std::vector< ColVariable >( 1 );
 ( * s )[ 0 ].is_positive( true );
 sub->add_static_variable( * s , "s" );
 owned( sub->get_static_variable_groups() , s );

 // the rows s + a z >= b, one per piece of v
 const double K = flat_K , d = flat_d;
 const double a[] = { 0 , 10 * K * d , - 10 * K * d , 30 * K , - 30 * K };
 const double b[] = { K , K * ( 1 + 3 * d ) , K * ( 1 - 5 * d ) , 8 * K ,
		      - 16 * K };
 auto rows = new std::vector< FRowConstraint >( 5 );
 for( int i = 0 ; i < 5 ; ++i ) {
  auto f = new LinearFunction();
  f->add_variable( & ( * s )[ 0 ] , 1 );
  if( a[ i ] )
   f->add_variable( & ( * z )[ 0 ] , a[ i ] );
  ( * rows )[ i ].set_function( f );
  ( * rows )[ i ].set_lhs( b[ i ] );
  ( * rows )[ i ].set_rhs( Inf< double >() );
  }
 sub->add_static_constraint( * rows , "pieces" );
 owned( sub->get_static_constraint_groups() , rows );

 auto sf = new LinearFunction();
 sf->add_variable( & ( * s )[ 0 ] , 1 );
 auto sobj = new FRealObjective( sub , sf );
 sobj->set_sense( Objective::eMin );
 sub->set_objective( sobj );
 root->add_nested_Block( sub );

 return( root );
 }

/*--------------------------------------------------------------------------*/
/*------------------------------ SOLVING -----------------------------------*/
/*--------------------------------------------------------------------------*/

// configure block from the BlockSolverConfig file, solve it and return the
// lower bound; no Solver parameter is ever set in code, everything comes from
// the configuration file

static double solve_from_config( AbstractBlock * block ,
				 const std::string & fn ,
				 int & status , long * iters = nullptr ,
				 long * cuts = nullptr )
{
 auto cfg = Configuration::deserialize( fn );
 auto bsc = dynamic_cast< BlockSolverConfig * >( cfg );
 if( ! bsc ) {
  std::cerr << "Error: " << fn << " is not a BlockSolverConfig" << std::endl;
  std::exit( 1 );
  }
 /* Whatever goes wrong, from the configuration being refused onwards, the
  * Block is given back what the Solver had taken from it before the error
  * travels on, so that the caller can go on using the Block. */

 auto give_back = [ & ]() { bsc->clear(); bsc->apply( block ); delete bsc; };

 double lb;
 Solver * solver;
 try {
  bsc->apply( block );
  solver = block->get_registered_solvers().front();
  status = solver->compute( false );
  lb = solver->get_lb();
  }
 catch( ... ) { give_back(); throw; }

 if( iters )
  *iters = solver->get_elapsed_iterations();
 if( cuts )
  if( auto bds = dynamic_cast< BendersDecompositionSolver * >( solver ) )
   *cuts = bds->get_num_cuts();
 /* Reading the bound is all that was needed: the Solver is un-registered
  * and deleted by applying the cleared BlockSolverConfig, which is what
  * gives the Block back whatever the Solver had taken from it. */

 give_back();
 return( lb );
 }

/*--------------------------------------------------------------------------*/

// as solve_from_config(), for a BlockSolverConfig that attaches more than
// one Solver to the Block, i.e., a battery: each of them is computed in
// turn, in the order of the BlockSolverConfig, and its lower bound, its
// status and its number of cuts (and of rounds, if iters is given) are
// pushed back in lb, status and cuts (and iters)

static void solve_all_from_config( AbstractBlock * block ,
				   const std::string & fn ,
				   std::vector< double > & lb ,
				   std::vector< int > & status ,
				   std::vector< long > & cuts ,
				   std::vector< long > * iters = nullptr )
{
 auto cfg = Configuration::deserialize( fn );
 auto bsc = dynamic_cast< BlockSolverConfig * >( cfg );
 if( ! bsc ) {
  std::cerr << "Error: " << fn << " is not a BlockSolverConfig" << std::endl;
  std::exit( 1 );
  }

 auto give_back = [ & ]() { bsc->clear(); bsc->apply( block ); delete bsc; };

 try {
  bsc->apply( block );
  for( auto solver : block->get_registered_solvers() ) {
   status.push_back( solver->compute( false ) );
   lb.push_back( solver->get_lb() );
   auto bds = dynamic_cast< BendersDecompositionSolver * >( solver );
   cuts.push_back( bds ? bds->get_num_cuts() : 0 );
   if( iters )
    iters->push_back( solver->get_elapsed_iterations() );
   }
  }
 catch( ... ) { give_back(); throw; }

 give_back();
 }

/*--------------------------------------------------------------------------*/
/*--------------------------------- MAIN -----------------------------------*/
/*--------------------------------------------------------------------------*/

int main( void )
{
 // link anchor: reference a symbol of the BendersDecompositionSolver library
 // so the linker does not drop it ( the test uses the solver only through
 // configuration files, hence would otherwise reference no symbol of it, and
 // the library's self-registration in the Solver factory would be lost )
 delete new BendersDecompositionSolver();

 // ----- reference: solve the monolithic LP with a :MILPSolver ------------ #
 auto mono = build_monolithic();
 {
  auto c = Configuration::deserialize( "BDSSCfg.txt" );
  auto bsc = dynamic_cast< BlockSolverConfig * >( c );
  if( ! bsc ) { std::cerr << "BDSSCfg.txt not a BlockSolverConfig\n";
                return( 1 ); }
  bsc->apply( mono );
  bsc->clear();
  delete bsc;
  }
 auto ref_solver = mono->get_registered_solvers().front();
 ref_solver->compute( false );
 const double ref = ref_solver->get_lb();

 // ----- Benders, convex regime, configured entirely from file ------------ #
 auto root = build_structured();
 int st = 0;
 const double ben = solve_from_config( root , "BSPar-BDS.txt" , st );
 std::cout << "Benders(convex) status = " << st << "   lb = " << ben
           << std::endl;

 // ----- Benders, Kelley master ( multi-cut ), from file ------------------ #
 auto root2 = build_structured();
 int st2;
 const double ben2 = solve_from_config( root2 , "BSPar-BDS-MILP.txt" , st2 );
 std::cout << "Benders(Kelley,multi) status = " << st2 << "   lb = " << ben2
           << std::endl;

 // ----- Benders, Kelley master ( single-cut ), from file ----------------- #
 auto root3 = build_structured();
 int st3;
 const double ben3 = solve_from_config( root3 , "BSPar-BDS-Single.txt" ,
					st3 );
 std::cout << "Benders(Kelley,single) status = " << st3 << "   lb = " << ben3
           << std::endl;

 // ----- multi-subproblem ( 2 scenarios ): >1 BendersBFunction ------------ #
 // two second-stage scenarios coupled through y: BDS builds one
 // BendersBFunction per scenario, so multi-cut uses two epigraph Variable and
 // single-cut one; all must match the 2-scenario monolithic optimum
 auto mono2 = build_monolithic( true , 2 );
 int dummy;
 const double ref2 = solve_from_config( mono2 , "BDSSCfg.txt" , dummy );
 auto root_c2 = build_structured( true , 2 );
 const double ben_c2 = solve_from_config( root_c2 , "BSPar-BDS.txt" ,
					  dummy );
 auto root_m2 = build_structured( true , 2 );
 const double ben_m2 = solve_from_config( root_m2 , "BSPar-BDS-MILP.txt" ,
					  dummy );
 auto root_s2 = build_structured( true , 2 );
 const double ben_s2 = solve_from_config( root_s2 ,
					  "BSPar-BDS-Single.txt" , dummy );
 std::cout << "2-scenario: ref = " << ref2 << "   convex = " << ben_c2
           << "   Kelley-multi = " << ben_m2 << "   Kelley-single = " << ben_s2
           << std::endl;

 /* ----- how many cuts each variant of the Kelley master takes ------------ #
  *
  * The three of them describe the same problem and have to end at the same
  * value: what changes is how many cuts are needed to get there, which is the
  * figure to compare, the number of rounds saying little when one round adds
  * one cut and another adds one per subproblem. */

 bool ok_t = true;
 { auto root_m = build_structured( true , 4 );
   auto root_s = build_structured( true , 4 );
   auto root_p = build_structured( true , 4 );
   int st_m , st_s , st_p;
   long it_m = 0 , it_s = 0 , it_p = 0 , ct_m = 0 , ct_s = 0 , ct_p = 0;

   const double v_m = solve_from_config( root_m , "BSPar-BDS-MILP.txt" ,
					 st_m , & it_m , & ct_m );

   /* The subproblems of a round evaluated by threads: the cuts are added in
    * the order of the subproblems whatever the order the threads finish in,
    * hence the master, and with it every round, is the one of the sequential
    * run, which is what is asserted. */

   auto root_t = build_structured( true , 4 );
   int st_t;
   long it_t = 0 , ct_t = 0;
   const double v_t = solve_from_config( root_t , "BSPar-BDS-Par.txt" ,
					 st_t , & it_t , & ct_t );
   ok_t = ( v_t == v_m ) && ( it_t == it_m ) && ( ct_t == ct_m );
   std::cout << "4-scenario Kelley master, 4 threads: " << v_t << " ( " << it_t
             << " rounds , " << ct_t << " cuts )"
             << ( ok_t ? "   -> OK" : "   -> FAIL" ) << std::endl;
   delete root_t;
   const double v_s = solve_from_config( root_s ,
					 "BSPar-BDS-Single.txt" ,
					 st_s , & it_s , & ct_s );
   const double v_p = solve_from_config( root_p ,
					 "BSPar-BDS-Pareto.txt" ,
					 st_p , & it_p , & ct_p );

   // the three describe the same problem
   const bool ok_v = ( std::abs( v_s - v_m ) <=
                       1e-6 * std::max( 1.0 , std::abs( v_m ) ) ) &&
                     ( std::abs( v_p - v_m ) <=
                       1e-6 * std::max( 1.0 , std::abs( v_m ) ) );
   ok_t = ok_t && ok_v;
   std::cout << "4-scenario master: multi = " << v_m << " ( " << it_m
             << " rounds , " << ct_m << " cuts ) , single = " << v_s << " ( "
             << it_s << " rounds , " << ct_s << " cuts ) , Pareto = " << v_p
             << " ( " << it_p << " rounds , " << ct_p << " cuts )"
             << ( ok_v ? "   -> OK" : "   -> FAIL" ) << std::endl;
   delete root_p;
   delete root_s;
   delete root_m;
   }

 // ----- feasibility cuts: no-slack instance, Kelley master --------------- #
 // without the slack the subproblem is infeasible for small y, so the solver
 // must generate Benders feasibility cuts out of the Farkas certificate of the
 // subproblem: whether there is one depends on how the subproblem Solver is
 // configured [see BDSSCfg.txt], hence the case is only checked if it does
 // provide it, and is skipped, rather than failed, if it does not
 const double tol = 1e-5;
 auto rel = []( double a , double b ) {
  return( std::abs( a - b )
	  / std::max( 1.0 , std::max( std::abs( a ) , std::abs( b ) ) ) );
  };
 /* ----- the master says what is master and what is complicating --------- #
  *
  * The same four-scenario problem, with the first scenario kept in the master
  * instead of being projected out and the complicating Variable named one by
  * one: which sub-Block are subproblems and which Variable are complicating
  * is a choice, and a different choice describes the very same problem, hence
  * the optimum has to be the one of the extensive form. What changes is the
  * work: one subproblem fewer to evaluate, and a larger master. */

 bool ok_k = true;
 { auto mono_k = build_monolithic( true , 4 );
   int st_rk;
   const double ref_k = solve_from_config( mono_k , "BDSSCfg.txt" , st_rk );
   auto root_k = build_structured( true , 4 );
   int st_k;
   long it_k = 0 , ct_k = 0;
   const double v_k = solve_from_config( root_k , "BSPar-BDS-Keep.txt" ,
					 st_k , & it_k , & ct_k );
   ok_k = ( rel( ref_k , v_k ) <= tol );
   std::cout << "4-scenario, first one kept in the master: " << v_k << " ( "
             << it_k << " rounds , " << ct_k << " cuts )   ref = " << ref_k
             << ( ok_k ? "   -> OK" : "   -> FAIL" ) << std::endl;
   delete root_k;
   delete mono_k;
   }

 /* ----- the constraints weight in the subproblems --------------------- #
  *
  * The four-scenario problem with the scenarios built as trees, each
  * second-stage Variable in a sub-Block of weight 2.5 [see
  * Block::set_constraints_weight()] and its coefficients in the rows of the
  * scenario, which are outside that sub-Block, written divided by 2.5
  * [see build_nested()]: the optimum is that of the extensive form only if
  * the weights are applied, by the Solver of the subproblems. */

 bool ok_cw = true;
 { auto mono_w = build_monolithic( true , 4 );
   int st_rw;
   const double ref_w = solve_from_config( mono_w , "BDSSCfg.txt" , st_rw );
   auto root_w = build_nested( 4 , 2.5 );
   int st_w;
   const double v_w = solve_from_config( root_w , "BSPar-BDS-MILP.txt" ,
					 st_w );
   ok_cw = ( rel( ref_w , v_w ) <= tol );
   std::cout << "4-scenario, second stage of weight 2.5: " << v_w
             << "   ref = " << ref_w << ( ok_cw ? "   -> OK" : "   -> FAIL" )
             << std::endl;
   delete root_w;
   delete mono_w;
   }

 // the root with an Objective of weight 3, as when the Block of the
 // BendersDecompositionSolver is a sub-Block: the master is the problem
 // times the weight and the value functions are in the scale of the
 // problem, hence the bound is the one of the problem, with the master of
 // Kelley and with its trust region, whose serious steps compare values of the
 // problem
 bool ok_rw = true;
 for( const char * cfg : { "BSPar-BDS-MILP.txt" , "BSPar-BDS-TR.txt" } ) {
  auto root_rw = build_structured();
  root_rw->set_objective_weight( 3 );
  int st_rw;
  const double v_rw = solve_from_config( root_rw , cfg , st_rw );
  const bool ok_c = ( rel( ref , v_rw ) <= tol );
  ok_rw = ok_rw && ok_c;
  std::cout << "root of weight 3, " << cfg << ": " << v_rw << "   ref = "
            << ref << ( ok_c ? "   -> OK" : "   -> FAIL" ) << std::endl;
  delete root_rw;
  }

 auto mono_ns = build_monolithic( false );
 int st_ns_ref;
 const double ref_ns = solve_from_config( mono_ns , "BDSSCfg.txt" ,
					  st_ns_ref );
 auto root_ns = build_structured( false );
 auto root_nn = build_structured( false );
 bool ok_ns = true;
 try {
  int st_ns , st_nn;
  long ct_ns = 0 , ct_nn = 0;
  const double ben_ns = solve_from_config( root_ns , "BSPar-BDS-MILP.txt" ,
					   st_ns , nullptr , & ct_ns );

  /* The very same run with the feasibility cuts normalized: they describe the
   * same half-spaces, so the optimum cannot change. */

  const double ben_nn = solve_from_config( root_nn ,
					   "BSPar-BDS-Norm.txt" ,
					   st_nn , nullptr , & ct_nn );

  /* And with the cut of the phase one in place of the certificate: another
   * cut, hence another number of them, for the same optimum. */

  auto root_p1 = build_structured( false );
  int st_p1;
  long ct_p1 = 0;
  const double ben_p1 = solve_from_config( root_p1 ,
					   "BSPar-BDS-Phase1.txt" ,
					   st_p1 , nullptr , & ct_p1 );
  ok_ns = ( rel( ref_ns , ben_ns ) <= tol ) &&
          ( rel( ref_ns , ben_nn ) <= tol ) &&
          ( rel( ref_ns , ben_p1 ) <= tol );
  std::cout << "Benders(Kelley,feas-cuts,no-slack) = " << ben_ns
            << " ( " << ct_ns << " cuts )   normalized = " << ben_nn
            << " ( " << ct_nn << " cuts )   phase one = " << ben_p1
            << " ( " << ct_p1 << " cuts )   ref = " << ref_ns
            << ( ok_ns ? "   -> OK" : "   -> FAIL" ) << std::endl;
  delete root_p1;

  /* The same on four scenarios, where the master can starve several
   * subproblems at once and the two ways of cutting it away can be told
   * apart by how many rounds and how many cuts they take. */

  auto mono4 = build_monolithic( false , 4 );
  int st_r4;
  const double ref4 = solve_from_config( mono4 , "BDSSCfg.txt" , st_r4 );
  auto root_f4 = build_structured( false , 4 );
  auto root_14 = build_structured( false , 4 );
  int st_f4 , st_14;
  long it_f4 = 0 , it_14 = 0 , ct_f4 = 0 , ct_14 = 0;
  const double v_f4 = solve_from_config( root_f4 , "BSPar-BDS-MILP.txt" ,
					 st_f4 , & it_f4 , & ct_f4 );
  const double v_14 = solve_from_config( root_14 ,
					 "BSPar-BDS-Phase1.txt" ,
					 st_14 , & it_14 , & ct_14 );
  ok_ns = ok_ns && ( rel( ref4 , v_f4 ) <= tol ) &&
                   ( rel( ref4 , v_14 ) <= tol );

  /* And with subproblems solved by DAQP, which gives no certificate: the
   * phase one does without it, as long as its cut cuts the incumbent, and
   * the run is not to stop on the certificate it does not need. Without
   * DAQP in the build the case is skipped, and said so. */

  if( ! Solver::has_Solver( "DAQPMILPSolver" ) )
   std::cout << "4-scenario, phase one with no certificate: skipped, "
                "DAQPMILPSolver is not in this build" << std::endl;
  else {
   auto root_d4 = build_structured( false , 4 );
   int st_d4;
   long ct_d4 = 0;
   bool ok_d4 = false;
   double v_d4 = 0;
   try {
    v_d4 = solve_from_config( root_d4 , "BSPar-BDS-Phase1-DAQP.txt" ,
                              st_d4 , nullptr , & ct_d4 );
    ok_d4 = ( rel( ref4 , v_d4 ) <= tol );
    }
   catch( const std::exception & e ) {
    std::cout << "4-scenario, phase one with no certificate: " << e.what()
              << std::endl;
    }
   std::cout << "4-scenario, phase one with no certificate: " << v_d4
             << " ( " << ct_d4 << " cuts )   ref = " << ref4
             << ( ok_d4 ? "   -> OK" : "   -> FAIL" ) << std::endl;
   ok_ns = ok_ns && ok_d4;
   delete root_d4;
   }

  /* The same with the subproblems evaluated by threads, where some of them
   * are infeasible and their certificates are read inside the threads: the
   * run has to be the sequential one, round by round. */

  auto root_ft4 = build_structured( false , 4 );
  int st_ft4;
  long it_ft4 = 0 , ct_ft4 = 0;
  const double v_ft4 = solve_from_config( root_ft4 ,
					  "BSPar-BDS-Par.txt" ,
					  st_ft4 , & it_ft4 , & ct_ft4 );
  const bool ok_ft = ( v_ft4 == v_f4 ) && ( it_ft4 == it_f4 ) &&
                     ( ct_ft4 == ct_f4 );
  std::cout << "4-scenario, no slack, 4 threads: " << v_ft4 << " ( "
            << it_ft4 << " rounds , " << ct_ft4 << " cuts )"
            << ( ok_ft ? "   -> OK" : "   -> FAIL" ) << std::endl;
  ok_ns = ok_ns && ok_ft;
  delete root_ft4;
  /* The unified cut on the same instance, which is where it has something to
   * do: the subproblems are infeasible at some x, and the one cut it
   * separates is a feasibility cut there and an optimality cut elsewhere,
   * without the two mechanisms the other two runs need. */

  auto root_u4 = build_structured( false , 4 );
  int st_u4;
  long it_u4 = 0 , ct_u4 = 0;
  const double v_u4 = solve_from_config( root_u4 ,
					 "BSPar-BDS-Unified.txt" ,
					 st_u4 , & it_u4 , & ct_u4 );
  ok_ns = ok_ns && ( rel( ref4 , v_u4 ) <= tol );
  delete root_u4;

  /* The same cut normalized on its own coefficients rather than on the
   * slacks, which is the deepest one: here there is nothing to set, the
   * separation problem measuring how far the incumbent is from the epigraph
   * instead of how much the rows are violated. */

  auto root_d4 = build_structured( false , 4 );
  int st_d4;
  long it_d4 = 0 , ct_d4 = 0;
  const double v_d4 = solve_from_config( root_d4 ,
					 "BSPar-BDS-Deepest.txt" ,
					 st_d4 , & it_d4 , & ct_d4 );
  ok_ns = ok_ns && ( rel( ref4 , v_d4 ) <= tol );
  delete root_d4;

  /* The same cut with the normalization written as the literature writes it,
   * one equation over the multipliers in place of a bound on each of them,
   * and with the weights of the static cut of Brandenberg and Stursberg. */

  auto root_s4 = build_structured( false , 4 );
  int st_s4;
  long it_s4 = 0 , ct_s4 = 0;
  const double v_s4 = solve_from_config( root_s4 ,
					 "BSPar-BDS-Static.txt" ,
					 st_s4 , & it_s4 , & ct_s4 );
  ok_ns = ok_ns && ( rel( ref4 , v_s4 ) <= tol );
  delete root_s4;

  /* The same static cut, the vertex of its degenerate separation problem
   * being chosen by the perturbation of Sherali and Lunday [see
   * cut_strengthening_type]. */

  auto root_l4 = build_structured( false , 4 );
  int st_l4;
  long it_l4 = 0 , ct_l4 = 0;
  const double v_l4 = solve_from_config( root_l4 ,
					 "BSPar-BDS-StaticSL.txt" ,
					 st_l4 , & it_l4 , & ct_l4 );
  ok_ns = ok_ns && ( rel( ref4 , v_l4 ) <= tol );
  delete root_l4;

  std::cout << "4-scenario, no slack: ref = " << ref4 << "   Farkas = "
            << v_f4 << " ( " << it_f4 << " rounds , " << ct_f4
            << " cuts )   phase one = " << v_14 << " ( " << it_14
            << " rounds , " << ct_14 << " cuts )   unified = " << v_u4
            << " ( " << it_u4 << " rounds , " << ct_u4 << " cuts )"
            << "   deepest = " << v_d4 << " ( " << it_d4 << " rounds , "
            << ct_d4 << " cuts )   static = " << v_s4 << " ( " << it_s4
            << " rounds , " << ct_s4
            << " cuts )   static and Sherali-Lunday = "
            << v_l4 << " ( " << it_l4 << " rounds , " << ct_l4 << " cuts )"
            << std::endl;
  delete root_f4;
  delete root_14;

  /* The phase one on the sparse instance, whose infeasible subproblems have
   * more than one extreme ray, hence where the normalization decides which
   * cut is taken: with the slacks costing one, writing the coupling rows
   * with factors between 1/100 and 100 changes the cuts, while with the
   * slacks of each row costing the inverse of its norm it does not, the
   * problem being the same. What is asserted is the optimum everywhere and
   * the invariance of the weighted run; the unit costs are printed only. */

  auto mono_sp = build_sparse( 4 , false );
  int st_sp;
  const double ref_sp = solve_from_config( mono_sp , "BDSSCfg.txt" , st_sp );
  delete mono_sp;

  struct { const char * cfg; bool scaled; double v; long it , ct; int st; }
   sp[] = {
   { "BSPar-BDS-Phase1.txt" , false , 0 , 0 , 0 , 0 } ,
   { "BSPar-BDS-Phase1.txt" , true , 0 , 0 , 0 , 0 } ,
   { "BSPar-BDS-Phase1Norm.txt" , false , 0 , 0 , 0 , 0 } ,
   { "BSPar-BDS-Phase1Norm.txt" , true , 0 , 0 , 0 , 0 } };
  for( auto & r : sp ) {
   auto root = build_sparse( 4 , r.scaled );
   r.v = solve_from_config( root , r.cfg , r.st , & r.it , & r.ct );
   delete root;
   }
  const bool ok_w = ( rel( ref_sp , sp[ 0 ].v ) <= tol ) &&
                    ( rel( ref_sp , sp[ 1 ].v ) <= tol ) &&
                    ( rel( ref_sp , sp[ 2 ].v ) <= tol ) &&
                    ( rel( ref_sp , sp[ 3 ].v ) <= tol ) &&
                    ( sp[ 2 ].it == sp[ 3 ].it ) &&
                    ( sp[ 2 ].ct == sp[ 3 ].ct );
  ok_ns = ok_ns && ok_w;
  std::cout << "sparse, phase one: ref = " << ref_sp << "   unit costs = "
            << sp[ 0 ].v << " ( " << sp[ 0 ].it << " rounds ) , rows "
            << "scaled = " << sp[ 1 ].v << " ( " << sp[ 1 ].it
            << " rounds )   row-norm costs = " << sp[ 2 ].v << " ( "
            << sp[ 2 ].it << " rounds ) , rows scaled = " << sp[ 3 ].v
            << " ( " << sp[ 3 ].it << " rounds )   status " << sp[ 0 ].st
            << " " << sp[ 1 ].st << " " << sp[ 2 ].st << " " << sp[ 3 ].st
            << ( ok_w ? "   -> OK" : "   -> FAIL" ) << std::endl;
  delete mono4;
  }
 catch( const std::exception & e ) {
  std::cout << "Benders(Kelley,feas-cuts,no-slack): skipped, the subproblem "
               "Solver gives no certificate - " << e.what() << std::endl;
  }

 /* ----- the same infeasibility, cut away combinatorially ---------------- #
  *
  * With the complicating Variable binary an infeasible subproblem can be cut
  * away by simply forbidding the assignment, which asks nothing of the
  * subproblem Solver: in the MILP regime, and in the convex one with a master
  * Solver that keeps the Variable integer, the runs describe the same
  * problem, hence they have to end at the same value, and what the no-good
  * cut costs is visible in how many cuts it takes to get there. */

 bool ok_ng = true;
 { auto mono_b = build_monolithic( false , 1 , true );
   int st_ref_b;

   /* The reference is the monolithic problem with the y binary, so it has to
    * be solved as the MILP it is: BDSSCfg.txt relaxes the integrality. */

   const double ref_b = solve_from_config( mono_b , "BDSMCfg-MILP.txt" ,
					   st_ref_b );
   auto root_f = build_structured( false , 1 , true );
   auto root_g = build_structured( false , 1 , true );
   int st_f;
   long ct_f = 0;
   const double v_f = solve_from_config( root_f , "BSPar-BDS-MILP.txt" ,
					 st_f , nullptr , & ct_f );
   std::vector< double > v_g;
   std::vector< int > st_g;
   std::vector< long > ct_g;
   solve_all_from_config( root_g , "BSPar-BDS-NoGood.txt" , v_g , st_g ,
			  ct_g );
   ok_ng = ( rel( ref_b , v_f ) <= tol ) && ( v_g.size() == 2 );
   for( auto v : v_g )
    ok_ng = ok_ng && ( rel( ref_b , v ) <= tol );
   std::cout << "binary master, no slack: ref = " << ref_b << "   Farkas = "
             << v_f << " ( " << ct_f << " cuts )";
   if( v_g.size() == 2 )
    std::cout << "   no-good MILP = " << v_g[ 0 ] << " ( " << ct_g[ 0 ]
	      << " cuts )   no-good convex = " << v_g[ 1 ];
   std::cout << ( ok_ng ? "   -> OK" : "   -> FAIL" ) << std::endl;

   /* The no-good cut is valid at the binary points only: a master Solver
    * that treats the y as continuous is refused at the first point it asks
    * for that is not binary, rather than led to a wrong value. */

   auto root_c = build_structured( false , 1 , true );
   bool refused = false;
   try {
    int st_c;
    const double v_c = solve_from_config( root_c ,
					  "BSPar-BDS-NoGood-Cont.txt" ,
					  st_c );
    std::cout << "no-good, continuous master: status = " << st_c
	      << "   lb = " << v_c << ", not refused   -> FAIL" << std::endl;
    }
   catch( const std::logic_error & e ) {
    refused = true;
    std::cout << "no-good, continuous master: refused - " << e.what()
	      << "   -> OK" << std::endl;
    }
   ok_ng = ok_ng && refused;

   delete root_c;
   delete root_f;
   delete root_g;
   delete mono_b;
   }

 /* ----- mixed-integer subproblems --------------------------------------- #
  *
  * With the x integer each subproblem is a mixed-integer problem, which its
  * Solver solves as such, and of which it gives no dual solution: with the
  * y binary the optimality cut is that of the integer L-shaped method and
  * the feasibility cut the no-good one, in both regimes, and both have to
  * end at the optimum of the monolithic problem. */

 bool ok_is = true;
 { auto mono_i = build_monolithic( false , 2 , true , false , 0 , true );
   int st_ref_i;
   const double ref_i = solve_from_config( mono_i , "BDSMCfg-MILP.txt" ,
					   st_ref_i );
   auto root_i = build_structured( false , 2 , true , false , 0 , true );
   std::vector< double > v_i;
   std::vector< int > st_i;
   std::vector< long > ct_i;
   solve_all_from_config( root_i , "BSPar-BDS-IntSub.txt" , v_i , st_i ,
			  ct_i );
   ok_is = ( v_i.size() == 2 );
   for( auto v : v_i )
    ok_is = ok_is && ( rel( ref_i , v ) <= tol );
   std::cout << "mixed-integer subproblems: ref = " << ref_i;
   if( v_i.size() == 2 )
    std::cout << "   convex = " << v_i[ 0 ] << "   MILP = " << v_i[ 1 ]
	      << " ( " << ct_i[ 1 ] << " cuts )";
   std::cout << ( ok_is ? "   -> OK" : "   -> FAIL" ) << std::endl;
   delete root_i;
   delete mono_i;
   }

 /* ----- the unified cut ------------------------------------------------- #
  *
  * One cut for feasibility and optimality, separated by the phase one with
  * the epigraph inequality among the rows that carry a slack: it has to end
  * at the same optimum as the ordinary cuts, on the flat instance and on the
  * one whose scenario is a tree, where the cost the epigraph inequality
  * bounds is the sum of those of three sub-Block. */

 bool ok_u = true;
 { auto root_u = build_structured( true , 2 );
   int st_u;
   long it_u = 0 , ct_u = 0;
   const double v_u = solve_from_config( root_u ,
					 "BSPar-BDS-Unified.txt" ,
					 st_u , & it_u , & ct_u );
   delete root_u;

   auto mono_n = build_nested( 2 );
   int st_n;
   const double ref_n = solve_from_config( mono_n , "BDSSCfg.txt" , st_n );

   auto root_n = build_nested( 2 );
   int st_nu;
   long it_nu = 0 , ct_nu = 0;
   const double v_nu = solve_from_config( root_n ,
					  "BSPar-BDS-Unified.txt" ,
					  st_nu , & it_nu , & ct_nu );
   delete root_n;

   auto root_nm = build_nested( 2 );
   int st_nm;
   const double v_nm = solve_from_config( root_nm , "BSPar-BDS-MILP.txt" ,
					  st_nm );
   delete root_nm;
   delete mono_n;

   ok_u = ( rel( ref2 , v_u ) <= tol ) && ( rel( ref_n , v_nu ) <= tol ) &&
          ( rel( ref_n , v_nm ) <= tol );

   std::cout << "unified: flat = " << v_u << " ( " << it_u << " rounds , "
             << ct_u << " cuts , ref " << ref2 << " )   nested = " << v_nu
             << " ( " << it_nu << " rounds , " << ct_nu << " cuts , ref "
             << ref_n << " , ordinary " << v_nm << " )"
             << ( ok_u ? "   -> OK" : "   -> FAIL" ) << std::endl;
   }

 /* ----- the Block given back ------------------------------------------- #
  *
  * With the reformulation undone at the end of every compute() the Block is
  * a problem of its own in between two of them, which is what lets another
  * Solver be attached to it: the same Block is therefore solved again, by a
  * :MILPSolver reading the whole tree, i.e., the extensive form, and the two
  * have to agree. Were the complicating Variable not given back to the
  * Constraint they were taken out of, the second solve would be of a problem
  * in which the subproblems are free of the master, hence of a relaxation. */

 bool ok_r = true;
 { auto root_r = build_structured( true , 2 );
   int st_r;
   long it_r = 0 , ct_r = 0;
   const double v_r = solve_from_config( root_r ,
					 "BSPar-BDS-Restore.txt" ,
					 st_r , & it_r , & ct_r );

   int st_a;
   const double v_a = solve_from_config( root_r , "BDSSCfg.txt" , st_a );
   delete root_r;

   ok_r = ( rel( ref2 , v_r ) <= tol ) && ( rel( ref2 , v_a ) <= tol );

   std::cout << "Block given back: Benders = " << v_r << " ( " << it_r
             << " rounds , " << ct_r << " cuts )   the same Block then = "
             << v_a << "   ref = " << ref2
             << ( ok_r ? "   -> OK" : "   -> FAIL" ) << std::endl;

   /* The same, with the two Solver registered together rather than one after
    * the other, which is what a BlockSolverConfig of a cross-check does: each
    * of them is computed twice, in both orders, since what one does to the
    * Block the other has to see, or not see, whenever it is asked. */

   auto root_x = build_structured( true , 2 );
   auto cfg = Configuration::deserialize( "BSPar-BDS-Cross.txt" );
   auto bsc = dynamic_cast< BlockSolverConfig * >( cfg );
   if( ! bsc ) {
    delete cfg;
    std::cerr << "BSPar-BDS-Cross.txt is not a BlockSolverConfig"
              << std::endl;
    std::exit( 1 );
    }

   bsc->apply( root_x );
   auto & slvrs = root_x->get_registered_solvers();
   auto sb = slvrs.front();
   auto sm = slvrs.back();

   sb->compute( false );
   const double x_b1 = sb->get_lb();
   sm->compute( false );
   const double x_m1 = sm->get_lb();
   sb->compute( false );
   const double x_b2 = sb->get_lb();
   sm->compute( false );
   const double x_m2 = sm->get_lb();

   bsc->clear();
   bsc->apply( root_x );
   delete bsc;
   delete root_x;

   const bool ok_x = ( rel( ref2 , x_b1 ) <= tol ) &&
                     ( rel( ref2 , x_m1 ) <= tol ) &&
                     ( rel( ref2 , x_b2 ) <= tol ) &&
                     ( rel( ref2 , x_m2 ) <= tol );
   ok_r = ok_r && ok_x;

   std::cout << "the two together: Benders = " << x_b1 << " , " << x_b2
             << "   :MILPSolver = " << x_m1 << " , " << x_m2 << "   ref = "
             << ref2 << ( ok_x ? "   -> OK" : "   -> FAIL" ) << std::endl;
   }

 /* ----- Constraint of the first stage ----------------------------------- #
  *
  * The rows of add_first_stage_rows() on y: in the convex regime the
  * BundleSolver hands them to its master problem, which has them as rows in
  * the primal form (BSPar-BDS-Primal.txt, and the cutting-plane method of
  * Kelley of BSPar-BDS-MILP.txt) and as multipliers in the dual one
  * (BSPar-BDS.txt). The optimum has to be the one of the monolithic model,
  * which the rows change. */

 bool ok_lc;
 { auto mono_lc = build_monolithic( true , 2 , false , true );
   int st_lc;
   const double ref_lc = solve_from_config( mono_lc , "BDSSCfg.txt" , st_lc );

   auto root_p = build_structured( true , 2 , false , true );
   long it_p = 0;
   const double v_p = solve_from_config( root_p , "BSPar-BDS-Primal.txt" ,
					 st_lc , & it_p );

   auto root_m = build_structured( true , 2 , false , true );
   const double v_m = solve_from_config( root_m , "BSPar-BDS-MILP.txt" ,
					 st_lc );

   auto root_d = build_structured( true , 2 , false , true );
   long it_d = 0;
   const double v_d = solve_from_config( root_d , "BSPar-BDS.txt" , st_lc ,
					 & it_d );

   ok_lc = ( rel( ref_lc , v_p ) <= tol ) && ( rel( ref_lc , v_m ) <= tol ) &&
           ( rel( ref_lc , v_d ) <= tol ) && ( rel( ref_lc , ref2 ) > tol );

   std::cout << "first-stage rows: ref = " << ref_lc << " ( " << ref2
             << " without )   convex-primal = " << v_p << " ( " << it_p
             << " iterations )   convex-dual = " << v_d << " ( " << it_d
             << " iterations )   Kelley-multi = " << v_m
             << ( ok_lc ? "   -> OK" : "   -> FAIL" ) << std::endl;

   delete root_d;
   delete root_m;
   delete root_p;
   delete mono_lc;
   }

 /* The feasibility cuts again, with a minimum shipment on every x: the
  * certificate of an infeasible subproblem counts that lower bound through
  * the multipliers of the columns, which are - A' y, and a cut with the
  * costs in them cuts the optimum away. */

 bool ok_xm = false;
 { auto mono_xm = build_monolithic( false , 4 , false , false , min_ship );
   auto root_xm = build_structured( false , 4 , false , false , min_ship );
   try {
    int st_xm;
    long ct_xm = 0;
    const double ref_xm = solve_from_config( mono_xm , "BDSSCfg.txt" ,
					     st_xm );
    const double v_xm = solve_from_config( root_xm , "BSPar-BDS-MILP.txt" ,
					   st_xm , nullptr , & ct_xm );
    ok_xm = rel( ref_xm , v_xm ) <= tol;
    std::cout << "Benders(Kelley,feas-cuts,min-shipment) = " << v_xm
              << " ( " << ct_xm << " cuts )   ref = " << ref_xm
              << ( ok_xm ? "   -> OK" : "   -> FAIL" ) << std::endl;
    }
   catch( const std::exception & e ) {
    std::cout << "Benders(Kelley,feas-cuts,min-shipment) threw: " << e.what()
              << "   -> FAIL" << std::endl;
    }
   delete root_xm;
   delete mono_xm;
   }

 /* ----- the Block of the Solver inside a larger one ---------------------- #
  *
  * In the MILP regime (B) is grafted into the master of the Solver, while it
  * stays a sub-Block of its father: a Solver attached to the father has to be
  * told of the changes of (B) as long as the master is there, and not of
  * those of the master (the cuts), and again once the Solver has gone, when
  * (B) is back under its father alone. */

 bool ok_up = false;
 { auto top = new AbstractBlock();
   auto root_up = build_structured( false , 4 );
   top->add_nested_Block( root_up );
   FakeSolver fs;
   top->register_Solver( & fs );

   // whether a Modification is of root_up or of a Block below it
   const auto of_root = [ root_up ]( const Modification * mod ,
                                     auto && self ) -> bool {
    if( auto gm = dynamic_cast< const GroupModification * >( mod ) ) {
     for( const auto & sm : gm->sub_Modifications() )
      if( ! self( sm.get() , self ) )
       return( false );
     return( true );
     }
    for( auto b = mod->get_Block() ; b ; b = b->get_f_Block() )
     if( b == root_up )
      return( true );
    return( false );
    };

   // how many Modification fs has been told of since the last call, -1 if
   // one of them is not of root_up
   const auto heard = [ & fs , & of_root ]() -> int {
    auto lck = fs.scoped_lock_Modification_list();
    auto & mods = fs.get_Modification_list();
    int n = 0;
    for( const auto & mod : mods )
     if( of_root( mod.get() , of_root ) )
      ++n;
     else
      n = -1;
    mods.clear();
    return( n );
    };

   auto obj_up = static_cast< FRealObjective * >( root_up->get_objective() );
   auto cost = static_cast< LinearFunction * >( obj_up->get_function() );

   auto bsc = dynamic_cast< BlockSolverConfig * >(
                Configuration::deserialize( "BSPar-BDS-Deepest.txt" ) );
   bsc->apply( root_up );
   auto slv = root_up->get_registered_solvers().front();
   heard();
   slv->compute( false );
   const int h_cmp = heard();         // no cut of the master
   cost->modify_coefficient( 0 , fixed_cost[ 0 ] + 1 );
   const int h_att = heard();         // the change, with the master there
   bsc->clear();
   bsc->apply( root_up );
   delete bsc;
   heard();
   cost->modify_coefficient( 0 , fixed_cost[ 0 ] );
   const int h_off = heard();         // the change, the Solver gone

   ok_up = ( h_cmp >= 0 ) && ( h_att > 0 ) && ( h_off > 0 );
   std::cout << "Modification of (B) heard above it: compute() " << h_cmp
             << " , attached " << h_att << " , detached " << h_off
             << ( ok_up ? "   -> OK" : "   -> FAIL" ) << std::endl;

   top->unregister_Solver( & fs );
   delete top;
   }

 /* ----- (B) taken from the master by whoever holds it --------------------- #
  *
  * A Solver of the father of (B) may give (B) back to its own father in
  * between two compute(), as LagrangianDualSolver does with its components:
  * the master dismantled meanwhile, here by the Solver being detached, has
  * to leave (B) where it is, rather than give it to the father (B) had when
  * it was grafted. */

 bool ok_mv = false;
 { auto top = new AbstractBlock();
   auto away = new AbstractBlock();
   auto root_mv = build_structured( false , 4 );
   top->add_nested_Block( root_mv );

   auto bsc = dynamic_cast< BlockSolverConfig * >(
                Configuration::deserialize( "BSPar-BDS-Deepest.txt" ) );
   bsc->apply( root_mv );
   const bool grafted = ( root_mv->get_f_Block() != top );
   root_mv->set_f_Block( away );
   bsc->clear();
   bsc->apply( root_mv );
   delete bsc;

   ok_mv = grafted && ( root_mv->get_f_Block() == away );
   std::cout << "(B) taken from the master before it is dismantled: "
             << ( grafted ? "grafted" : "not grafted" ) << " , "
             << ( root_mv->get_f_Block() == away ? "left where it is"
                  : "moved" )
             << ( ok_mv ? "   -> OK" : "   -> FAIL" ) << std::endl;

   root_mv->set_f_Block( top );
   delete away;
   delete top;
   }

 /* The master of build_flat() has an optimal face of more than one point,
  * and the cuts of the pieces of slope d change its value by less than
  * dblRelAcc: the loop of the ordinary cuts has to stop at the round where
  * the master value comes within dblRelAcc of the best upper bound (the
  * third or the fourth), rather than going on until no cut is violated,
  * which takes 6, and the z it gives back in the Block has to be one of
  * value K. The loop of the unified cuts has an upper bound only from the
  * rounds where their separation finds nothing, hence here it stops where
  * no cut is violated, and only its value is checked. */

 bool ok_gap = true;
 {
  auto root_g = build_flat();
  std::vector< double > v_g;
  std::vector< int > st_g;
  std::vector< long > ct_g , it_g;
  solve_all_from_config( root_g , "BSPar-BDS-Gap.txt" , v_g , st_g , ct_g ,
			 & it_g );
  for( std::size_t i = 0 ; i < v_g.size() ; ++i ) {
   const bool ok_i = ( st_g[ i ] == Solver::kOK ) &&
                     ( rel( flat_K , v_g[ i ] ) <= tol ) &&
                     ( i || ( it_g[ i ] <= 4 ) );
   ok_gap = ok_gap && ok_i;
   std::cout << "flat master, " << ( i ? "unified" : "ordinary" )
             << " cuts: status " << st_g[ i ] << "   lb = " << v_g[ i ]
             << " ( " << it_g[ i ] << " rounds , " << ct_g[ i ]
             << " cuts )   ref = " << flat_K
             << ( ok_i ? "   -> OK" : "   -> FAIL" ) << std::endl;
   }
  ok_gap = ok_gap && ( v_g.size() == 2 );
  delete root_g;

  // the z the ordinary cuts leave in the Block, which is given back to it
  auto root_z = build_flat();
  int st_z;
  solve_from_config( root_z , "BSPar-BDS-Gap.txt" , st_z );
  const double z =
   root_z->get_static_variable_v< ColVariable >( "z" )->front().get_value();
  const double vz = flat_K * std::max( { 1.0 , 1 + flat_d * ( 3 - 10 * z ) ,
					 1 + flat_d * ( 10 * z - 5 ) ,
					 8 - 30 * z , 30 * z - 16 } );
  const bool ok_z = ( rel( flat_K , vz ) <= tol );
  ok_gap = ok_gap && ok_z;
  std::cout << "flat master, solution: z = " << z << "   v( z ) = " << vz
            << ( ok_z ? "   -> OK" : "   -> FAIL" ) << std::endl;
  delete root_z;
  }

 /* The reformulation makes each subproblem the inner Block of its
  * BendersBFunction, which changes its father: it has to be done under the
  * lock of (B). Attached to a (B) that this thread holds on behalf of
  * another owner, a Solver with all its parameters at their default, which
  * keeps its reformulation and attaches no Solver to the subproblems (which
  * would lock them), cannot lock it, and set_Block() has to refuse (B),
  * leaving the father of the subproblems as it is and the Solver not
  * registered. */

 bool ok_lk = false;
 {
  auto root_l = build_structured( true , 2 );
  const auto sub0 = root_l->get_nested_Block( 0 );
  auto slv = Solver::new_Solver( "BendersDecompositionSolver" );
  const int owner = 0;
  bool refused = false , kept = false;
  if( root_l->lock( & owner ) ) {
   try {
    root_l->register_Solver( slv );
    }
   catch( const std::runtime_error & ) { refused = true; }
   kept = ( sub0->get_f_Block() == root_l );
   ok_lk = refused && kept && root_l->get_registered_solvers().empty();
   root_l->unlock( & owner );
   }
  if( ! refused )
   root_l->unregister_Solver( slv );
  std::cout << "(B) locked by another owner: the Block is "
            << ( refused ? "refused" : "taken" ) << " , father "
            << ( kept ? "kept" : "changed" )
            << ( ok_lk ? "   -> OK" : "   -> FAIL" ) << std::endl;
  delete slv;
  delete root_l;
  }

 /* An exception in the middle of the reformulation leaves (B) as it was: the
  * second subproblem has no sense, which build_BendersBFunction() refuses
  * once the first one has been made the inner Block of its BendersBFunction
  * and its rows have lost the x. set_Block() has to give the first one back
  * its father and its x, and leave the Solver not registered and deletable;
  * the terms of the rows of each subproblem are counted before and after. */

 bool ok_th = false;
 {
  auto root_t = build_structured( true , 2 );
  root_t->get_nested_Block( 1 )->get_objective()->set_sense(
						 Objective::eUndef , eNoMod );
  auto terms = [ & ]( void ) {
   std::vector< Index > n;
   for( Index k = 0 ; k < 2 ; ++k ) {
    Index t = 0;
    root_t->get_nested_Block( k )->for_each_constraint_group(
     [ & t ]( const BaseGroup & group ) {
      group.for_each_as< FRowConstraint >( [ & t ]( FRowConstraint & c ) {
	t += c.get_function()->get_num_active_var(); } ); } );
    n.push_back( t );
    }
   return( n );
   };
  const auto before = terms();
  auto slv = Solver::new_Solver( "BendersDecompositionSolver" );
  bool refused = false;
  try {
   root_t->register_Solver( slv );
   }
  catch( const std::invalid_argument & ) { refused = true; }
  const bool kept = ( root_t->get_nested_Block( 0 )->get_f_Block() == root_t )
	         && ( root_t->get_nested_Block( 1 )->get_f_Block() == root_t );
  ok_th = refused && kept && ( terms() == before ) &&
          root_t->get_registered_solvers().empty();
  std::cout << "reformulation that throws: the Block is "
            << ( refused ? "refused" : "taken" ) << " , fathers "
            << ( kept ? "kept" : "changed" ) << " , rows "
            << ( terms() == before ? "kept" : "changed" )
            << ( ok_th ? "   -> OK" : "   -> FAIL" ) << std::endl;
  if( ! refused )
   root_t->unregister_Solver( slv );
  delete slv;
  delete root_t;
  }

 // ----- compare ( optimality-cut cases, the supported ones ) ------------- #
 const double err = rel( ref , ben );
 const double err2 = rel( ref , ben2 );
 const double err3 = rel( ref , ben3 );
 const bool ok1 = ( err <= tol ) && ( err2 <= tol ) && ( err3 <= tol );
 std::cout << "1-scenario: monolithic = " << ref
           << "   convex = " << ben << " (err " << err << ")"
           << "   Kelley-multi = " << ben2 << " (err " << err2 << ")"
           << "   Kelley-single = " << ben3 << " (err " << err3 << ")"
           << ( ok1 ? "   -> OK" : "   -> FAIL" ) << std::endl;

 const bool ok2 = ( rel( ref2 , ben_c2 ) <= tol )
	       && ( rel( ref2 , ben_m2 ) <= tol )
	       && ( rel( ref2 , ben_s2 ) <= tol );
 std::cout << "2-scenario: " << ( ok2 ? "-> OK" : "-> FAIL" ) << std::endl;

 const bool ok = ok1 && ok2 && ok_ns && ok_ng && ok_is && ok_k && ok_cw &&
                ok_rw && ok_u && ok_r && ok_t && ok_lc && ok_xm && ok_up &&
                ok_mv && ok_gap && ok_lk && ok_th;

 delete root_s2;
 delete root_m2;
 delete root_c2;
 delete mono2;
 delete root_nn;
 delete root_ns;
 delete mono_ns;
 delete root3;
 delete root2;
 delete root;
 mono->unregister_Solvers();  // the cleared BDSSCfg.txt was not applied
 delete mono;

 return( ok ? 0 : 1 );
 }

/*--------------------------------------------------------------------------*/
/*-------------------------- End File test_bds.cpp -------------------------*/
/*--------------------------------------------------------------------------*/
