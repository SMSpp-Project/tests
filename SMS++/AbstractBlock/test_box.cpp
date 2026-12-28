/*--------------------------------------------------------------------------*/
/*------------------------ File test_box.cpp -------------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * Main for testing LagrangianDualSolver with BoxSolver
 *
 * A "very simple structured" AbstractBlock is constructed, formed of k
 * sub-AbstractBlock with n variables each, only box constraints and
 * separable Objective (FRealObjective with a LinearFunction or DQuadFunction
 * inside). m linking constraints are constructed in the father, which has no
 * Variable and no Objective of its own. Two different Solver are registered
 * to the AbstractBlock via a BlockSolverConfig, one of which is assumed to be
 * a LagrangianDualSolver using BoxSolver to solve the sub-AbstractBlock. The
 * AbstractBlock is solved by the Solver(s) and the results are compared.
 * The AbstractBlock is repeatedly randomly modified and re-solved several
 * times.
 *
 * \author Antonio Frangioni \n
 *         Dipartimento di Informatica \n
 *         Universita' di Pisa \n
 *
 * \author Luca Mencarelli \n
 *         Dipartimento di Informatica \n
 *         Universita' di Pisa \n
 *
 * \copyright &copy; by Antonio Frangioni, Luca Mencarelli
 */
/*--------------------------------------------------------------------------*/
/*-------------------------------- MACROS ----------------------------------*/
/*--------------------------------------------------------------------------*/

#define LOG_LEVEL 0
// 0 = only pass/fail
// 1 = result of each test
// 2 = + solver log

#if( LOG_LEVEL >= 1 )
 #define LOG1( x ) cout << x
 #define CLOG1( y , x ) if( y ) cout << x

 #if( LOG_LEVEL >= 2 )
  #define LOG_ON_COUT 1
  // if nonzero, the 2nd Solver (LagrangianDualSolver) log is sent on cout
  // rather than on a file
 #endif
#else
 #define LOG1( x )
 #define CLOG1( y , x )
#endif

/*--------------------------------------------------------------------------*/
// if nonzero, the 1st Solver attached to the AbstractBlock is detached
// and re-attached to it at all iterations

#define DETACH_1ST 0

// if nonzero, the 2nd Solver attached to the AbstractBlock is detached and
// re-attached to it at all iterations

#define DETACH_2ND 0

/*--------------------------------------------------------------------------*/
// if nonzero, the AbstractBlock is not solved at every round of changes, but
// only every SKIP_BEAT + 1 rounds. this allows changes to accumulate, and
// therefore puts more pressure on the Modification handling of the Solver
// (in case this tries to do "smart" things rather than dumbly processing
// each one in turn)
//
// note that the number of rounds of changes is them multiplied by
// SKIP_BEAT + 1, so that the input parameter still dictates the number of
// Block solutions

#define SKIP_BEAT 0

/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include <sstream>

#include <chrono>
#include <random>

// the SMS++ classes from the C++20 modules if SMSPP_TESTS_IMPORT is defined
// [see SMSpp_TESTS_IMPORT in CMakeLists.txt of the tests], else from the
// headers
#ifdef SMSPP_TESTS_IMPORT
#include <cmath>
#include "common_utils.h"
import smspp;
#else
#include "AbstractBlock.h"

#include <cmath>

#include "common_utils.h"

#include "FRealObjective.h"

#include "FRowConstraint.h"

#include "DQuadFunction.h"

#include "LinearFunction.h"

#include "OneVarConstraint.h"
#endif

/*--------------------------------------------------------------------------*/
/*-------------------------------- USING -----------------------------------*/
/*--------------------------------------------------------------------------*/

using namespace std;

using namespace SMSpp_di_unipi_it;

/*--------------------------------------------------------------------------*/
/*-------------------------------- TYPES -----------------------------------*/
/*--------------------------------------------------------------------------*/

using Index = Block::Index;
using c_Index = Block::c_Index;

using Range = Block::Range;
using c_Range = Block::c_Range;

using Subset = Block::Subset;
using c_Subset = Block::c_Subset;

using FunctionValue = Function::FunctionValue;
using c_FunctionValue = Function::c_FunctionValue;
using Vec_FunctionValue = LinearFunction::Vec_FunctionValue;

using RHSValue = RowConstraint::RHSValue;

using coeff_pair = LinearFunction::coeff_pair;
using v_coeff_pair = LinearFunction::v_coeff_pair;

using coeff_triple = DQuadFunction::coeff_triple;
using v_coeff_triple = DQuadFunction::v_coeff_triple;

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
/*------------------------------- CONSTANTS --------------------------------*/
/*--------------------------------------------------------------------------*/

const char *const logF = "log.txt";

static constexpr FunctionValue INF = Inf< RHSValue >();

/*--------------------------------------------------------------------------*/
/*------------------------------- GLOBALS ----------------------------------*/
/*--------------------------------------------------------------------------*/

AbstractBlock * TestBlock;  // the AbstractBlock that is solved
Index nvar = 10;            // number of variables
Index & wchg = round_opts.wchg;  // parameters of what is done

bool minobj;                // whether min or max
bool isquad;                // whether lin or quad

std::mt19937 rg;            // base random generator
double cpert = 0;           // size of the perturbation of the costs

// the linear costs of each sub-Block, as the tester has set them: those
// in the Objective are not, the LagBFunction writing its Lagrangian costs
// there
std::vector< std::vector< FunctionValue > > LinC;
std::uniform_real_distribution<> dis( 0.0 , 1.0 );

/*--------------------------------------------------------------------------*/
/*------------------------------ FUNCTIONS ---------------------------------*/
/*--------------------------------------------------------------------------*/

static void set_bounds( BoxConstraint & b )
{
 // the upper bound is taken in [ 0 , 2 ] and the lower bound in [ -2 , 0 ]
 // so that they do not contrast, 0 is always feasible and it never is
 // unbounded

 b.set_lhs( - 2 * dis( rg ) );
 b.set_rhs( 2 * dis( rg ) );
 }

/*--------------------------------------------------------------------------*/

static void set_bounds( ColVariable & x , BoxConstraint & b )
{
 b.set_variable( & x );
 set_bounds( b );
 }

/*--------------------------------------------------------------------------*/

static void set_lin_c( FunctionValue & b )
{
 b = 2 * dis( rg ) - 1;
 }

/*--------------------------------------------------------------------------*/

static void set_quad_c( FunctionValue & a )
{
 // rationale: if bounded at all, the variable are in [ -2 , 2 ] with a
 // b taken in [ -1 , 1 ], i.e., abs( b ) = 0.5, and the stationary point
 // has the form - b / ( 2 * a ); with a = 1/8 one gets 2 in average,
 // which means that the stationary point is surely outside of the
 // interval, thus a is taken between 1/4 and 1/16 (with the right sign,
 // and if nonzero which is 60% of the times)

 a = 0;
 if( dis( rg ) < 0.60 ) {
  a = dis( rg ) * 0.1875 + 0.0625;
  if( ! minobj )
   a = -a;
  }
 }

/*--------------------------------------------------------------------------*/

static void set_quad( ColVariable & x , coeff_triple & t )
{
 std::get< 0 >( t ) = & x;
 set_lin_c( std::get< 1 >( t ) );
 set_quad_c( std::get< 2 >( t ) );
 }
 
/*--------------------------------------------------------------------------*/

static void set_lin( ColVariable & x , coeff_pair & p )
{
 p.first = & x;
 set_lin_c( p.second );
 }

/*--------------------------------------------------------------------------*/

static AbstractBlock * construct_son( void )
{
 auto BoxBlock = new OwnBlock();

 // construct the Variable
 auto x = new std::vector< ColVariable >( nvar );

 // set the Variable in the BoxBlock
 BoxBlock->add_static_variable( *x , "x" );
 owned( BoxBlock->get_static_variable_groups() , x );

 // construct the OneVarConstraint
 auto box = new std::vector< BoxConstraint >( nvar );

 auto boxit = box->begin();
 for( auto & xi : *x )
  set_bounds( xi , *(boxit++) );

 // set the OneVarConstraint in the BoxBlock
 BoxBlock->add_static_constraint( *box , "box" );
 owned( BoxBlock->get_static_constraint_groups() , box );

 // construct the Objective
 auto obj = new FRealObjective();
 Function *f;
 auto & lc = LinC.emplace_back( nvar );
 if( isquad ) {  // quadratic objective
  v_coeff_triple vt( nvar );
  auto vit = vt.begin();
  for( auto & xi : *x )
   set_quad( xi , *(vit++) );
  for( Index i = 0 ; i < nvar ; ++i )
   lc[ i ] = std::get< 1 >( vt[ i ] );

  f = new DQuadFunction( std::move( vt ) );
  }
 else {          // linear objective
  v_coeff_pair vp( nvar );
  auto vit = vp.begin();
  for( auto & xi : *x )
   set_lin( xi , *(vit++) );
  for( Index i = 0 ; i < nvar ; ++i )
   lc[ i ] = vp[ i ].second;

  f = new LinearFunction( std::move( vp ) );
  }

 obj->set_function( f );
 obj->set_sense( minobj ? Objective::eMin : Objective::eMax , eNoMod );
  
 // set the Objective in the AbstractBlock
 BoxBlock->set_objective( obj );

 //!! check the AbstractBlock
 BoxBlock->is_correct();

 // with wchg & 128 the Objective of the sub-Block has a weight in [ 0.1 , 10 ]
 // [see Block::set_objective_weight()], which the :MILPSolver applies and the
 // LagrangianDualSolver through its LagBFunction, while the BoxSolver of the
 // sub-Block does not see it
 if( wchg & 128 )
  BoxBlock->set_objective_weight( std::pow( 10.0 , 2 * dis( rg ) - 1 ) );

 return( BoxBlock );
 }

/*--------------------------------------------------------------------------*/

static FunctionValue get_coeff( void )
{
 // linking constraints coefficients are random in [ -1 , 1 ]
 return( 2 * dis( rg ) - 1 );
 }

/*--------------------------------------------------------------------------*/

static bool SolveBoth( void ) 
{
 try {
  // solve with the 1st Solver- - - - - - - - - - - - - - - - - - - - - - - -
  Solver * Slvr1 = TestBlock->get_registered_solvers().front();
  #if DETACH_1ST
   TestBlock->unregister_Solver( Slvr1 );
   TestBlock->register_Solver( Slvr1 , true );  // push it to the front
  #endif
  auto start1 = std::chrono::system_clock::now();
  int rtrn1st = Slvr1->compute( false );
  auto end1 = std::chrono::system_clock::now();
  double t1 = std::chrono::duration< double >( end1 - start1 ).count();
  bool hs1st = ( ( ( rtrn1st >= Solver::kOK ) && ( rtrn1st < Solver::kError )
                   && ( rtrn1st != Solver::kUnbounded )
                   && ( rtrn1st != Solver::kInfeasible ) )
                 || ( rtrn1st == Solver::kLowPrecision ) );
  double fo1st = hs1st ? Slvr1->get_var_value() : -INF;

  if( TestBlock->get_registered_solvers().size() == 1 ) {
   // single Solver: nothing to cross-check, just show its value (as before,
   // this always "passes")
   std::string tok0 = hs1st ? fmt_obj( fo1st )
                    : ( rtrn1st == Solver::kInfeasible ? "Unfeas"
                      : ( rtrn1st == Solver::kUnbounded ? "Unbounded"
                                                        : "Error!" ) );
   print_instance_line( { t1 } , { tok0 } ,
                        std::numeric_limits< double >::quiet_NaN() , "OK" );
   return( true );
   }

  // solve with the 2nd Solver- - - - - - - - - - - - - - - - - - - - - - - -
  Solver * Slvr2 = TestBlock->get_registered_solvers().back();
  #if DETACH_2ND
   TestBlock->unregister_Solver( Slvr2 );
   TestBlock->register_Solver( Slvr2 );  // push it to the back
  #endif
  auto start2 = std::chrono::system_clock::now();
  int rtrn2nd = Slvr2->compute( false );
  auto end2 = std::chrono::system_clock::now();
  double t2 = std::chrono::duration< double >( end2 - start2 ).count();

  bool hs2nd = ( ( ( rtrn2nd >= Solver::kOK ) && ( rtrn2nd < Solver::kError )
                   && ( rtrn2nd != Solver::kUnbounded )
                   && ( rtrn2nd != Solver::kInfeasible ) )
                 || ( rtrn2nd == Solver::kLowPrecision ) );
  // double fo2nd = hs2nd ? Slvr2->get_var_value() : -INF;
  /* we assume the 2nd solver to be a Lagrangian-based one, which may mean
   * two different cases:
   * - it solves a relaxation, which may mean it may have issues in
   *   producing accurate primal solutions but it should be able to produce
   *   accurate dual ones: hence, use the dual bound as the reference value
   *   (lower bound if you minimise, upper bound if you maximise)
   * - it is a Lagrangian heuristic, which means use the primal value as
   *   the reference value (upper bound if you minimise, lower bound if you
   *   maximise) which can be arbitrarily worse (larger if you minimize,
   *   smaller if you maximise) than the optimal value) */
  // read Solver 2 on the relevant side: for a Lagrangian bound (no flag) the
  // dual side (get_lb if minimising, get_ub if maximising); for a Lagrangian
  // heuristic ( wchg & 32 ) the WRONG side (get_ub if minimising, get_lb if
  // maximising). The cross-check below applies the matching reading kind.
  double fo2nd = -INF;
  if( hs2nd )
   fo2nd = ( wchg & 32 ) ? ( minobj ? Slvr2->get_ub() : Slvr2->get_lb() )
                         : ( minobj ? Slvr2->get_lb() : Slvr2->get_ub() );

  // build the readings (Solver 1 exact; Solver 2 either an exact-agreeing
  // Lagrangian bound or a one-sided Lagrangian heuristic) and defer the
  // verdict + uniform line to common_utils; semantics unchanged
  std::vector< SolverReading > rd( 2 );
  std::vector< bool > hs{ hs1st , hs2nd };
  std::vector< int > status{ rtrn1st , rtrn2nd };
  if( hs1st )
   rd[ 0 ] = SolverReading::exact( fo1st , eps_of( 0 , Slvr1 ) );
  if( hs2nd ) {
   if( ! ( wchg & 32 ) )
    rd[ 1 ] = SolverReading::exact( fo2nd , eps_of( 1 , Slvr2 ) );
   else {
    // the Lagrangian heuristic bounds z* on one side only, and claims
    // nothing about how tight that bound is unless -E says otherwise
    const double e = eps_of( 1 , nullptr , Inf< double >() );
    rd[ 1 ] = minobj ? SolverReading::upper_bound( fo2nd , e )
                     : SolverReading::lower_bound( fo2nd , e );
    }
   }
  const double tol = ( wchg & 32 ) ? 1e-4 : 1e-5;

  std::string verdict;
  double diff;
  bool ok = cross_check( rd , hs , status ,
                         std::numeric_limits< double >::quiet_NaN() ,
                         tol , verdict , diff );

  auto tok = []( bool h , int rtrn , const SolverReading & r ) -> std::string {
   if( h )                               return( reading_token( r ) );
   if( rtrn == Solver::kInfeasible )     return( "Unfeas" );
   if( rtrn == Solver::kUnbounded )      return( "Unbounded" );
   return( "Error!" );
   };
  print_instance_line(
   { t1 , t2 } ,
   { tok( hs1st , rtrn1st , rd[ 0 ] ) ,
     // the iterations of the call, which say what re-optimization is worth
     tok( hs2nd , rtrn2nd , rd[ 1 ] ) + " #" +
     std::to_string( Slvr2->get_elapsed_iterations() ) } ,
   std::numeric_limits< double >::quiet_NaN() , verdict );
  return( ok );
  }
 catch( exception &e ) {
  cerr << e.what() << endl;
  exit( 1 );
  }
 catch(...) {
  cerr << "Error: unknown exception thrown" << endl;
  exit( 1 );
  }
 }

/*--------------------------------------------------------------------------*/

// test-specific command-line knobs, set by process_specific_arg(); the
// standard parameter (-S BlockSolverConfig) is handled centrally by
// common_utils. This tester GENERATES its own Block from the seed, so it
// takes no instance positional (filename_optional = true).
// (nvar and wchg are declared as globals above.)
long int & seed = round_opts.seed;
Index nson = 2;
double dens = 0.1;
double & p_change = round_opts.p_change;
Index & n_change = round_opts.n_change;
Index & n_repeat = round_opts.n_repeat;

/*--------------------------------------------------------------------------*/

static bool process_specific_arg( int opt )
{
 if( process_round_option( opt ) )
  return( true );
 switch( opt ) {
  case( 'N' ): Str2Sthg( optarg , nvar );      return( true );
  case( 's' ): Str2Sthg( optarg , nson );      return( true );
  case( 'd' ): Str2Sthg( optarg , dens );      return( true );
  case( 'P' ): Str2Sthg( optarg , cpert );     return( true );
  default:                                     return( false );
  }
 }

/*--------------------------------------------------------------------------*/

int main( int argc , char **argv )
{
 // override the default terminate handler to print the exception message
 std::set_terminate( smspp_terminate );

 // reading command line parameters - - - - - - - - - - - - - - - - - - - - -
 // - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
 // the standard parameter (-S) is parsed by common_utils; the test only
 // appends its own knobs and reads no instance file (it generates one)

 assert( SKIP_BEAT >= 0 );

 docopt_desc = "SMS++ LagrangianDualSolver-on-AbstractBlock test.\n";
 filename_optional = true;
 // no BlockConfig is read here, and no Solver is read as a
 // relaxation: no -B, -F or -R
 override_short_opt( 'B' );
 override_short_opt( 'F' );
 override_short_opt( 'R' );
 round_opts = { 0 , 15 , 40 , 10 , 0.5 };
 add_round_options(
  "                                    1 bounds, 2 obj coeffs, "
  "4 linking constraints,\n"
  "                                    8 linking lhs/rhs, "
  "16 force quadratic obj,\n"
  "                                    32 Lagrangian heuristic "
  "(one-sided bound),\n"
  "                                    64 a linking constraint is added\n"
  "                                    or removed, 128 weights on the\n"
  "                                    Objective of the sub-Blocks\n" );
 short_opts += "N:s:d:P:";
 const std::vector< option > my_opts = {
   { "nvar" , required_argument , nullptr , 'N' } ,
   { "nson" , required_argument , nullptr , 's' } ,
   { "dens" , required_argument , nullptr , 'd' } ,
   { "cpert" , required_argument , nullptr , 'P' } };
 long_opts.insert( std::prev( long_opts.end() ) ,
                   my_opts.begin() , my_opts.end() );
 help += "  -N, --nvar <n>                  number of variables [10]\n"
         "  -s, --nson <n>                  number of sub-Blocks [2]\n"
         "  -d, --dens <x>                  constraints as fraction of "
         "nvar*nson [0.1]\n"
         "  -P, --cpert <x>                 with x > 0, a cost moves by x "
         "times a value\n"
         "                                  in [ -1 , 1 ] rather than taking "
         "it [0]\n";

 process_args( argc , argv , process_specific_arg );

 // the BlockSolverConfig (-S) must be provided explicitly: the test never
 // falls back to a hardcoded default Configuration
 require_solver_config();

 if( nvar < 1 ) {
  cout << "error: nvar too small";
  exit( 1 );
  }

 if( nson < 1 ) {
  cout << "error: nson too small";
  exit( 1 );
  }

 Index m = std::max( Index( ( nvar * nson ) * dens ) , Index( 1 ) );

 rg.seed( seed );  // seed the pseudo-random number generator

 // constructing the data of the problem- - - - - - - - - - - - - - - - - - -
 // - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
 // choosing whether min or max: toss a(n unbiased, two-sided) coin
 minobj = ( dis( rg ) < 0.5 );
 // choosing whether lin or quad: toss a(n unbiased, two-sided) coin
 // unless one is forced with a quadratic term
 isquad = ( wchg & 16 ) ? true : ( dis( rg ) < 0.5 );

 #if( LOG_LEVEL >= 1 )
  if( minobj ) cout << "min"; else cout << "max";
  cout << " ~ ";
  if( isquad ) cout << "quad"; else cout << "lin";
  cout << " ~ ";
 #endif
 
 // construction and loading of the objects - - - - - - - - - - - - - - - - -
 // - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

 {
  // ensure all original pointers go out of scope immediately after that
  // the construction has finished

  TestBlock = new OwnBlock();

  // the weight of the root, which no Solver attached to it sees
  if( wchg & 128 )
   TestBlock->set_objective_weight( 1 + dis( rg ) );

  // create the sub-Block and add them
  for( Index k = 0 ; k++ < nson ; )
   TestBlock->add_nested_Block( construct_son() );

  // create m the linking constraints
  auto link = new std::vector< FRowConstraint >( m );

   // each constraint will have at least one and at most 25% of the
   // ColVariable in each son
  Index ps = std::max( Index( 1 ) , nvar / 4 );
  
  for( Index i = 0 ; i < m ; ++i ) {
   LinearFunction::v_coeff_pair vp( ps * nson );
   auto vpit = vp.begin();

   for( Index k = 0 ; k < nson ; ++k ) {
    auto son = TestBlock->get_nested_Block( k );
    auto x = son->get_static_variable_v< ColVariable >( "x" );
    Subset nms( GenerateRand( nvar , ps , rg ) );
    for( auto nm : nms )
     *(vpit++) = coeff_pair( & (*x)[ nm ] , get_coeff() );
    }

   (*link)[ i ].set_function( new LinearFunction( std::move( vp ) ) );

   if( dis( rg ) <= 0.33 ) {   // in 33% of the cases a <= constraint
    (*link)[ i ].set_rhs( dis( rg ) );     // ... with rhs in [ 0 , 1 ]
    (*link)[ i ].set_lhs( -INF );          // ... and lhs = -INF
     }
   else
    if( dis( rg ) <= 0.33 ) {  // in other 33% of the cases a >= constraint
     (*link)[ i ].set_lhs( - dis( rg ) );  // ... with lhs in [ -1 , 0 ]
     (*link)[ i ].set_rhs( INF );          // ... and rhs = INF
     }
    else                       // in all other cases a == 0 constraint
     (*link)[ i ].set_both( 0 );
   }

  // set the linking constraints in the TestBlock
  TestBlock->add_static_constraint( *link , "link" );
  owned( TestBlock->get_static_constraint_groups() , link );

  // the linking constraints that are not there to begin with: the ones
  // the changes of wchg & 64 grow and shrink. A constraint that is born
  // after the Solver is attached is the case the Lagrangian dual has to
  // answer by giving every component one more multiplier
  auto dlink = new std::list< FRowConstraint >();
  TestBlock->add_dynamic_constraint( *dlink , "dlink" );
  owned( TestBlock->get_dynamic_constraint_groups() , dlink );

  //!! add an empty Objective; this should not be necessary, but
  //!! MILPSolver currently fails to properly set the sense if the
  //!! root Block does not have an Objective, even if empty
  auto obj = new FRealObjective();
  obj->set_function( new LinearFunction() );
  obj->set_sense( minobj ? Objective::eMin : Objective::eMax , eNoMod );
  TestBlock->set_objective( obj );
  }

 // attach the Solver(s) to the Block - - - - - - - - - - - - - - - - - - - -
 // - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
 // do this by reading an appropriate BlockSolverConfig from file and
 // apply() it to the TestBlock; note that the BlockSolverConfig is
 // clear()-ed and kept to do the cleanup at the end.
 // BSC may be a plain BlockSolverConfig or a meta-config
 // SimpleConfiguration< std::map< std::string , Configuration * > >;
 // s_config_Block() dispatches on the runtime type and clears the config(s)
 // for final cleanup.

 Configuration * bsc = Configuration::deserialize( sconf_file );
 if( ! bsc ) {
  cerr << "Error: cannot load BSC from " << sconf_file << endl;
  exit( 1 );
  }
 s_config_Block( TestBlock , bsc , sconf_file );
 apply_solver_verbosity( TestBlock );  // -v drives Solver::intLogVerb

 if( TestBlock->get_registered_solvers().empty() ) {
  cout << endl << "no Solver registered to the Block!" << endl;
  exit( 1 );
  }

 // open log-file - - - - - - - - - - -  - - - - - - - - - - - - - - - - - -
 //- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

 #if( LOG_LEVEL >= 2 )
  #if( LOG_ON_COUT )
   ( ( TestBlock->get_registered_solvers() ).back() )->set_log( &cout );
  #else
   ofstream LOGFile( logF , ofstream::out );
   if( ! LOGFile.is_open() )
    cerr << "Warning: cannot open log file """ << logF << """" << endl;
   else {
    LOGFile.setf( ios::scientific, ios::floatfield );
    LOGFile << setprecision( 10 );
    ( ( TestBlock->get_registered_solvers() ).back() )->set_log( &LOGFile );
    }
  #endif
 #endif

 // first solver call - - - - - - - - - - - - - - - - - - - - - - - - - - - - 
 // - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

 LOG1( "First call: " );

 bool AllPassed = SolveBoth();
 
 // main loop - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
 // - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
 // now, for n_repeat times:
 // - up to n_change bounds are changed
 // - up to n_change objective coefficients are changed
 // - up to n_change linking constraint are changed
 //
 // then the two Solver are called to re-solve the BoxBlock

 for( Index rep = 0 ; rep < n_repeat * ( SKIP_BEAT + 1 ) ; ) {
  // select the specific sub-Block to change
  auto BoxBlock = TestBlock->get_nested_Block( rep % nson );
  LOG1( rep << " - BB[" << rep % nson << "]: " );

  // change bounds- - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

  if( ( wchg & 1 ) && ( dis( rg ) <= p_change ) )
   if( Index tochange = min( nvar , Index( dis( rg ) * n_change ) ) ) {
    LOG1( "changed " << tochange << " bounds - " );

    auto box = BoxBlock->get_static_constraint_v< BoxConstraint >( "box" );
    assert( box );
    const double prob = double( tochange ) / double( nvar );

    for( auto & bi : *box )
     if( dis( rg ) <= prob ) {
      set_bounds( bi );
      if( ! --tochange )
       break;
      }
    }

  // change coefficients- - - - - - - - - - - - - - - - - - - - - - - - - - -

  if( ( wchg & 2 ) && ( dis( rg ) <= p_change ) )
   if( Index tochange = min( nvar , Index( dis( rg ) * n_change ) ) ) {
    LOG1( "changed " << tochange << " obj coeffs" );

    Vec_FunctionValue NC( tochange );
    for( auto & nc : NC )
     set_lin_c( nc );

    auto obj = static_cast< FRealObjective * >( BoxBlock->get_objective() );

    // with cpert > 0 the cost i moves by cpert times the value in [ -1 , 1 ]
    // drawn for it, otherwise it takes that value
    auto & lc = LinC[ rep % nson ];
    auto perturb = [ & ]( Index k , Index i ) {
     if( cpert > 0 )
      NC[ k ] = lc[ i ] + cpert * NC[ k ];
     lc[ i ] = NC[ k ];
     };

    if( dis( rg ) <= 0.5 ) {  // in 50% of the cases do a ranged change
     LOG1( "(r) - " );

     Index strt = dis( rg ) * ( nvar - tochange );
     Index stp = strt + tochange;
     for( Index k = 0 ; k < tochange ; ++k )
      perturb( k , strt + k );

     if( isquad ) {  // quadratic objective
      auto qf = static_cast< DQuadFunction * >( obj->get_function() );

      /*!!
      Vec_FunctionValue NQC( tochange );
      for( auto & nqc : NQC )
       set_quad_c( nqc );

      if( tochange == 1 )
       qf->modify_term( strt , NQC.front() , NC.front() );
      else
       qf->modify_terms( NQC.begin() , NC.begin() , Range( strt , stp ) );
       !!*/
      if( tochange == 1 )
       qf->modify_linear_coefficient( strt , NC.front() );
      else
       qf->modify_linear_coefficients( std::move( NC ) , Range( strt , stp ) );
      }
     else {          // linear objective
      auto lf = static_cast< LinearFunction * >( obj->get_function() );

      if( tochange == 1 )
       lf->modify_coefficient( strt , NC.front() );
      else
       lf->modify_coefficients( std::move( NC ) , Range( strt , stp ) );
      }
     }
    else {  // in the other 50% of the cases, do a sparse change
     LOG1( "(s) - " );
     Subset nms( GenerateRand( nvar , tochange , rg ) );
     for( Index k = 0 ; k < tochange ; ++k )
      perturb( k , nms[ k ] );

     if( isquad ) {  // quadratic objective
      auto qf = static_cast< DQuadFunction * >( obj->get_function() );

      /*!!
      Vec_FunctionValue NQC( tochange );
      for( auto & nqc : NQC )
       set_quad_c( nqc );

      if( tochange == 1 )
       qf->modify_term( nms.front() , NQC.front() , NC.front() );
      else
       qf->modify_terms( NQC.begin() , NC.begin() , std::move( nms ) );
       !!*/

      if( tochange == 1 )
       qf->modify_linear_coefficient( nms.front() , NC.front() );
      else
       qf->modify_linear_coefficients( std::move( NC ) , std::move( nms ) );
      }
     else {          // linear objective
      auto lf = static_cast< LinearFunction * >( obj->get_function() );

      if( tochange == 1 )
       lf->modify_coefficient( nms.front() , NC.front() );
      else
       lf->modify_coefficients( std::move( NC ) , std::move( nms ) );
      }
     }
    }

  // change linking constraints - - - - - - - - - - - - - - - - - - - - - - -

  if( ( wchg & 4 ) && ( dis( rg ) <= p_change ) )
   if( Index tochange = min( m , Index( dis( rg ) * n_change ) ) ) {
    LOG1( "changed " << tochange << " constraints - " );

   auto link = TestBlock->get_static_constraint_v< FRowConstraint >( "link" );
   Subset nms( GenerateRand( m , tochange , rg ) );
   for( auto nm : nms ) {
    auto lf = static_cast< LinearFunction * >( (*link)[ nm ].get_function() );
    Index av = lf->get_num_active_var();
    Index tcn = std::max( Index( 1 ) , Index( dis( rg ) * av ) );
    Vec_FunctionValue NC( tcn );
    for( auto & nc : NC )
     nc = get_coeff();

    if( dis( rg ) <= 0.5 ) {  // in 50% of the cases do a ranged change
     Index strt = dis( rg ) * ( av - tcn );
     Index stp = strt + tcn;

     if( tcn == 1 )
       lf->modify_coefficient( strt , NC.front() );
     else
       lf->modify_coefficients( std::move( NC ) , Range( strt , stp ) );
     }
    else {  // in the other 50% of the cases, do a sparse change
     Subset nmsn( GenerateRand( av , tcn , rg ) );

     if( tcn == 1 )
      lf->modify_coefficient( nmsn.front() , NC.front() );
     else
      lf->modify_coefficients( std::move( NC ) , std::move( nmsn ) );
     }
    }
   }

  // change linking lhs/rhs - - - - - - - - - - - - - - - - - - - - - - - - -

  if( ( wchg & 8 ) && ( dis( rg ) <= p_change ) )
   if( Index tochange = min( m , Index( dis( rg ) * n_change ) ) ) {
    LOG1( "changed " << tochange << " lhs/rhs - " );

    double prob = double( tochange ) / double( m );
    auto link = TestBlock->get_static_constraint_v< FRowConstraint >( "link"
								      );
   for( auto & li : *link ) {
    if( dis( rg ) > prob )
     continue;

    auto lhs = li.get_lhs();
    auto rhs = li.get_rhs();
    if( lhs == rhs )
     continue;

    if( lhs == -INF )
     li.set_rhs( dis( rg ) );
    else
     li.set_lhs( - dis( rg ) );

    if( ! --tochange )
     break;
    }
   }

  // grow or shrink the linking constraints - - - - - - - - - - - - - - - -

  if( ( wchg & 64 ) && ( dis( rg ) <= p_change ) ) {
   auto dlink = TestBlock->get_dynamic_constraint< FRowConstraint >( "dlink" );

   if( dlink && ( ! dlink->empty() ) && ( dis( rg ) <= 0.33 ) ) {
    LOG1( "removed a linking constraint - " );
    TestBlock->remove_dynamic_constraint( *dlink , dlink->begin() );
    }
   else
    if( dlink ) {
     LOG1( "added a linking constraint - " );

     // one more constraint over the same share of the variables of each
     // son the static ones are posed on
     Index ps = std::max( Index( 1 ) , nvar / 4 );
     LinearFunction::v_coeff_pair vp( ps * nson );
     auto vpit = vp.begin();
     for( Index k = 0 ; k < nson ; ++k ) {
      auto son = TestBlock->get_nested_Block( k );
      auto x = son->get_static_variable_v< ColVariable >( "x" );
      Subset nms( GenerateRand( nvar , ps , rg ) );
      for( auto nm : nms )
       *(vpit++) = coeff_pair( & (*x)[ nm ] , get_coeff() );
      }

     std::list< FRowConstraint > nc( 1 );
     nc.front().set_function( new LinearFunction( std::move( vp ) ) );
     nc.front().set_both( 0 );   // an == 0 constraint, as the static ones are
     TestBlock->add_dynamic_constraints( *dlink , nc );
     }
   }

  // finally, re-solve the problems- - - - - - - - - - - - - - - - - - - - -
  // ... every SKIP_BEAT + 1 rounds

  if( ! ( ++rep % ( SKIP_BEAT + 1 ) ) )
   AllPassed &= SolveBoth();
  #if( LOG_LEVEL >= 1 )
  else
   cout << endl;
  #endif

  }  // end( main loop )- - - - - - - - - - - - - - - - - - - - - - - - - - -
     // - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
 if( AllPassed )
  cout << GREEN( All tests passed!! ) << endl;
 else
  cout << RED( Shit happened!! ) << endl;
 
 // destroy the Block - - - - - - - - - - - - - - - - - - - - - - - - - - - -
 // - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

 // apply() the clear()-ed BlockSolverConfig (or meta-config) to cleanup Solver
 s_config_Block( TestBlock , bsc );

 // then delete the BlockSolverConfig
 delete( bsc );

 // finally the AbstractBlock can be deleted
 delete( TestBlock );

 // terminate - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
 // - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

 return( AllPassed ? 0 : 1 );

 }  // end( main )

/*--------------------------------------------------------------------------*/
/*---------------------- End File test_box.cpp -----------------------------*/
/*--------------------------------------------------------------------------*/
