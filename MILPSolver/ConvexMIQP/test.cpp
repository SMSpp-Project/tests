/*--------------------------------------------------------------------------*/
/*-------------------------- File test.cpp ---------------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * Main for testing the :MILPSolver on convex Mixed-Integer Quadratic
 * Programs.
 *
 * A random instance of
 *
 *     min { x' Q x + c' x : A x <= b , x_i integer for i < n1 }
 *
 * is generated from a seed as in section 4 of "A Feasible Active Set Method
 * with Reoptimization for Convex Quadratic Mixed-Integer Programming", SIAM
 * J. Optim. 26(3), 2016: Q = sum_i l_i v_i v_i' with the n eigenvalues l_i
 * uniform in [ 0 , 1 ] and the v_i orthonormalized out of n vectors with
 * entries uniform in [ -1 , 1 ], c uniform in [ -1 , 1 ], and either (a)
 * A and b uniform in [ -1 , 1 ] or (b) A uniform in [ 0 , 1 ] and b_i half
 * the sum of the row. It is built as an AbstractBlock, with a QuadFunction
 * in a FRealObjective and a LinearFunction in each FRowConstraint, a
 * BlockSolverConfig registers to it the Solver to be compared, and
 * SolveAll() cross-checks them against one another. The solution each
 * Solver writes is then checked on the data: it has to satisfy the rows,
 * the bounds and the integrality, and its value has to be the one the
 * Solver declares. The number of nodes of each :MILPSolver is printed.
 *
 * On top of the instances of the paper, the options give those that the
 * paper does not have: equality rows, ranged rows, bounds on the integer
 * and on the continuous variables, binary variables, a maximization (of
 * the negated objective, i.e., the same problem), and two kinds of
 * infeasible instances, one with an infeasible continuous relaxation and
 * one whose relaxation is feasible but which has no integer solution.
 * They also give a singular Q, some of whose eigenvalues are 0 with the
 * eigenvectors supported on the integer variables, on all of them or on
 * the continuous ones, or Q = 0. With -r the instance is one that the
 * FASTQPAMILPSolver refuses, since it is singular on unbounded variables
 * that it cannot shift: each of them must then return kError, and the
 * other Solver are not run. With -P R the rows are integer knapsacks with
 * a planted solution: their coefficients are integers uniform in
 * [ 1 , R ] and their sides those of a random point x* (integer in the
 * bounds of the integer variables, 0 on the continuous ones), so that the
 * instance is feasible while the rounding of a solution of the relaxation
 * seldom satisfies its equality rows.
 *
 * For each BranchAndXSolver, the nodes it has evaluated and the sources of
 * its true solutions are printed [see print_incumbent_sources() in
 * common_utils.h], the batteries checking them.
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

#include <algorithm>
#include <cmath>
#include <iostream>
#include <map>
#include <random>

#include "AbstractBlock.h"

#include "common_utils.h"

#include "FRealObjective.h"

#include "FRowConstraint.h"

#include "LinearFunction.h"

#include "MILPSolver.h"

#include "OneVarConstraint.h"

#include "QuadFunction.h"

/*--------------------------------------------------------------------------*/
/*-------------------------------- USING -----------------------------------*/
/*--------------------------------------------------------------------------*/

using namespace std;

using namespace SMSpp_di_unipi_it;

/*--------------------------------------------------------------------------*/
/*-------------------------------- TYPES -----------------------------------*/
/*--------------------------------------------------------------------------*/

using Index = Block::Index;

using coeff_pair = LinearFunction::coeff_pair;
using v_coeff_pair = LinearFunction::v_coeff_pair;

using coeff_triple = DQuadFunction::coeff_triple;
using v_coeff_triple = DQuadFunction::v_coeff_triple;

using off_diag_term = QuadFunction::off_diag_term;
using v_off_diag_term = QuadFunction::v_off_diag_term;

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

static constexpr double INF = Inf< double >();

static constexpr double TOL = 1e-5;  // of the comparisons of values

static constexpr double FTOL = 1e-5;  // of the feasibility of a solution

/*--------------------------------------------------------------------------*/
/*------------------------------- GLOBALS ----------------------------------*/
/*--------------------------------------------------------------------------*/

// the options of the instance

Index n = 20;           // number of variables (-n)
double pint = 0.5;      // fraction of the integer ones (-i)
Index m = 1;            // number of rows of the paper (-m)
int type = 0;           // 0: rows of type (a), 1: rows of type (b) (-t)
Index neq = 0;          // how many of the rows are equalities (-q)
Index nrng = 0;         // how many of the rows are ranged (-w)
double ubnd = 0;        // bound of the integer variables, 0 = none (-u)
bool binary = false;    // whether the integer variables are binary (-b)
double cbnd = 0;        // bound of the continuous ones, 0 = none (-o)
bool maximize = false;  // whether the negated objective is maximized (-x)
int infeas = 0;         // 1: infeasible relaxation, 2: no integer point (-z)
Index nker = 0;         // number of zero eigenvalues of Q (-k)
int kwhere = 0;         // 0: kernel on the integer variables, 1: on all of
                        // them, 2: on the continuous ones, 3: Q = 0 (-K)
bool refused = false;   // whether FASTQPAMILPSolver must refuse it (-r)
int planted = 0;        // the rows integer, with a planted solution, of
                        // coefficients in [ 1 , planted ], 0 = no (-P)
long int seed = 0;      // seed of the random generator (-e)

// the instance

Index n1;                      // number of integer variables
vector< double > Q;            // the Hessian / 2, n x n, row-major
vector< double > cv;           // the linear term
vector< vector< double > > A;  // the rows
vector< double > lhs , rhs;     // their sides
vector< double > xlb , xub;     // the bounds of the variables

std::mt19937 rg;  // base random generator

/*--------------------------------------------------------------------------*/
/*------------------------------ FUNCTIONS ---------------------------------*/
/*--------------------------------------------------------------------------*/

// the data of section 4 of the paper, then the rows of the edge cases

static void generate( void )
{
 n1 = Index( std::round( pint * n ) );
 n1 = std::min( n1 , n );

 // Q = sum_i l_i v_i v_i', the v_i orthonormalized by Gram-Schmidt; the
 // first nker are zero outside the support of the kernel, and their l_i
 // are 0
 vector< vector< double > > V( n , vector< double >( n ) );
 for( auto & v : V )
  for( auto & e : v )
   e = rnd( rg );
 const Index kb = ( kwhere == 2 ) ? n1 : 0;
 const Index ke = ( kwhere == 0 ) ? n1 : n;
 for( Index i = 0 ; i < std::min( nker , n ) ; ++i )
  for( Index j = 0 ; j < n ; ++j )
   if( ( j < kb ) || ( j >= ke ) )
    V[ i ][ j ] = 0;
 for( Index i = 0 ; i < n ; ++i ) {
  for( Index k = 0 ; k < i ; ++k ) {
   double d = 0;
   for( Index j = 0 ; j < n ; ++j )
    d += V[ i ][ j ] * V[ k ][ j ];
   for( Index j = 0 ; j < n ; ++j )
    V[ i ][ j ] -= d * V[ k ][ j ];
   }
  double nn = 0;
  for( auto e : V[ i ] )
   nn += e * e;
  nn = std::sqrt( nn );
  for( auto & e : V[ i ] )
   e /= nn;
  }

 Q.assign( n * n , 0 );
 for( Index i = 0 ; i < n ; ++i ) {
  double li = pos( rg );
  if( ( i < nker ) || ( kwhere == 3 ) )
   li = 0;
  for( Index r = 0 ; r < n ; ++r )
   for( Index s = 0 ; s < n ; ++s )
    Q[ r * n + s ] += li * V[ i ][ r ] * V[ i ][ s ];
  }

 cv.resize( n );
 for( auto & e : cv )
  e = rnd( rg );

 A.assign( m , vector< double >( n ) );
 lhs.assign( m , -INF );
 rhs.resize( m );
 for( Index i = 0 ; i < m ; ++i ) {
  if( type == 0 ) {
   for( auto & e : A[ i ] )
    e = rnd( rg );
   rhs[ i ] = rnd( rg );
   }
  else {
   double s = 0;
   for( auto & e : A[ i ] )
    s += ( e = pos( rg ) );
   rhs[ i ] = s / 2;
   }
  }

 // the first neq rows are equalities, the last nrng ones are ranged
 for( Index i = 0 ; i < std::min( neq , m ) ; ++i )
  lhs[ i ] = rhs[ i ];
 for( Index i = m - std::min( nrng , m ) ; i < m ; ++i )
  if( lhs[ i ] == -INF )
   lhs[ i ] = rhs[ i ] - 1;

 // the bounds
 xlb.assign( n , -INF );
 xub.assign( n , INF );
 for( Index j = 0 ; j < n ; ++j )
  if( j < n1 ) {
   if( binary ) {
    xlb[ j ] = 0;
    xub[ j ] = 1;
    }
   else if( ubnd > 0 ) {
    xlb[ j ] = -ubnd;
    xub[ j ] = ubnd;
    }
   }
  else if( cbnd > 0 ) {
   xlb[ j ] = -cbnd;
   xub[ j ] = cbnd;
   }

 // the integer knapsacks with a planted solution x*: integer coefficients
 // and the sides of x*, the ranged rows keeping their width
 if( planted > 0 ) {
  std::uniform_int_distribution< int > coef( 1 , planted );
  vector< double > xs( n , 0 );
  for( Index j = 0 ; j < n1 ; ++j )
   xs[ j ] = std::uniform_int_distribution< int >(
		  int( xlb[ j ] ) , int( xub[ j ] ) )( rg );
  for( Index i = 0 ; i < m ; ++i ) {
   double ax = 0;
   for( Index j = 0 ; j < n ; ++j )
    ax += ( A[ i ][ j ] = coef( rg ) ) * xs[ j ];
   const double w = ( lhs[ i ] > -INF ) ? rhs[ i ] - lhs[ i ] : INF;
   rhs[ i ] = ax;
   lhs[ i ] = ( w < INF ) ? ax - w : -INF;
   }
  }

 // the infeasible instances
 if( infeas == 1 ) {  // a' x <= -1 and a' x >= 1
  vector< double > a( n );
  for( auto & e : a )
   e = rnd( rg );
  A.push_back( a );
  lhs.push_back( -INF );
  rhs.push_back( -1 );
  A.push_back( a );
  lhs.push_back( 1 );
  rhs.push_back( INF );
  }
 if( infeas == 2 ) {  // 2 x_0 - 2 x_1 = 1 on two integer variables
  vector< double > a( n , 0 );
  a[ 0 ] = 2;
  a[ 1 ] = -2;
  A.push_back( a );
  lhs.push_back( 1 );
  rhs.push_back( 1 );
  }
 }

/*--------------------------------------------------------------------------*/

// the AbstractBlock of the instance

static AbstractBlock * build( void )
{
 auto AB = new OwnBlock();

 auto x = new std::vector< ColVariable >( n );
 for( Index j = 0 ; j < n1 ; ++j )
  ( *x )[ j ].is_integer( true , eNoMod );
 AB->add_static_variable( *x , "x" );
 owned( AB->get_static_variable_groups() , x );

 // the bounds, as BoxConstraint of the variables that have any
 Index nb = 0;
 for( Index j = 0 ; j < n ; ++j )
  if( ( xlb[ j ] > -INF ) || ( xub[ j ] < INF ) )
   ++nb;
 auto box = new std::vector< BoxConstraint >( nb );
 auto bit = box->begin();
 for( Index j = 0 ; j < n ; ++j )
  if( ( xlb[ j ] > -INF ) || ( xub[ j ] < INF ) ) {
   bit->set_variable( &( *x )[ j ] , eNoMod );
   bit->set_lhs( xlb[ j ] , eNoMod );
   bit->set_rhs( xub[ j ] , eNoMod );
   ++bit;
   }
 AB->add_static_constraint( *box , "box" );
 owned( AB->get_static_constraint_groups() , box );

 // the rows
 const Index mm = A.size();
 auto rows = new std::vector< FRowConstraint >( mm );
 for( Index i = 0 ; i < mm ; ++i ) {
  v_coeff_pair vp;
  for( Index j = 0 ; j < n ; ++j )
   if( A[ i ][ j ] != 0 )
    vp.push_back( coeff_pair( &( *x )[ j ] , A[ i ][ j ] ) );
  ( *rows )[ i ].set_function( new LinearFunction( std::move( vp ) ) ,
			       eNoMod );
  ( *rows )[ i ].set_lhs( lhs[ i ] , eNoMod );
  ( *rows )[ i ].set_rhs( rhs[ i ] , eNoMod );
  }
 AB->add_static_constraint( *rows , "rows" );
 owned( AB->get_static_constraint_groups() , rows );

 // the Objective: x' Q x + c' x is sum_j Q_jj x_j^2 + c_j x_j plus
 // sum_{i < j} 2 Q_ij x_i x_j, negated if maximized
 const double sgn = maximize ? -1 : 1;
 v_coeff_triple vt( n );
 for( Index j = 0 ; j < n ; ++j )
  vt[ j ] = coeff_triple( &( *x )[ j ] , sgn * cv[ j ] ,
			  sgn * Q[ j * n + j ] );
 v_off_diag_term nd;
 for( Index i = 0 ; i < n ; ++i )
  for( Index j = i + 1 ; j < n ; ++j )
   if( Q[ i * n + j ] != 0 )  // QuadFunction takes the lower triangle
    nd.push_back( off_diag_term( j , i , sgn * 2 * Q[ i * n + j ] ) );

 auto obj = new FRealObjective();
 obj->set_function( new QuadFunction( std::move( vt ) , std::move( nd ) ) );
 obj->set_sense( maximize ? Objective::eMax : Objective::eMin , eNoMod );
 AB->set_objective( obj );

 return( AB );
 }

/*--------------------------------------------------------------------------*/

// the violation of the solution x of the instance, what it is in where,
// and its value in val

static double violation( const vector< double > & x , double & val ,
			 string & where )
{
 double viol = 0;
 auto upd = [ & ]( double v , const string & w ) {
  if( v > viol ) {
   viol = v;
   where = w;
   }
  };

 for( Index j = 0 ; j < n ; ++j ) {
  upd( xlb[ j ] - x[ j ] , "the lower bound of x" + to_string( j ) );
  upd( x[ j ] - xub[ j ] , "the upper bound of x" + to_string( j ) );
  if( j < n1 )
   upd( std::abs( x[ j ] - std::round( x[ j ] ) ) ,
	"the integrality of x" + to_string( j ) );
  }

 for( Index i = 0 ; i < A.size() ; ++i ) {
  double ax = 0;
  for( Index j = 0 ; j < n ; ++j )
   ax += A[ i ][ j ] * x[ j ];
  const double sc =
    std::max( { 1.0 , std::abs( lhs[ i ] < -INF / 2 ? 0 : lhs[ i ] ) ,
		std::abs( rhs[ i ] > INF / 2 ? 0 : rhs[ i ] ) } );
  if( lhs[ i ] > -INF )
   upd( ( lhs[ i ] - ax ) / sc , "the lhs of row " + to_string( i ) );
  if( rhs[ i ] < INF )
   upd( ( ax - rhs[ i ] ) / sc , "the rhs of row " + to_string( i ) );
  }

 val = 0;
 for( Index i = 0 ; i < n ; ++i ) {
  double qx = 0;
  for( Index j = 0 ; j < n ; ++j )
   qx += Q[ i * n + j ] * x[ j ];
  val += x[ i ] * ( qx + cv[ i ] );
  }
 if( maximize )
  val = -val;

 return( viol );
 }

/*--------------------------------------------------------------------------*/

static bool process_specific_arg( int opt )
{
 switch( opt ) {
  case( 'n' ):
   Str2Sthg( optarg , n );
   return( true );
  case( 'i' ):
   Str2Sthg( optarg , pint );
   return( true );
  case( 'm' ):
   Str2Sthg( optarg , m );
   return( true );
  case( 't' ):
   Str2Sthg( optarg , type );
   return( true );
  case( 'q' ):
   Str2Sthg( optarg , neq );
   return( true );
  case( 'w' ):
   Str2Sthg( optarg , nrng );
   return( true );
  case( 'u' ):
   Str2Sthg( optarg , ubnd );
   return( true );
  case( 'b' ):
   binary = true;
   return( true );
  case( 'o' ):
   Str2Sthg( optarg , cbnd );
   return( true );
  case( 'x' ):
   maximize = true;
   return( true );
  case( 'z' ):
   Str2Sthg( optarg , infeas );
   return( true );
  case( 'e' ):
   Str2Sthg( optarg , seed );
   return( true );
  case( 'k' ):
   Str2Sthg( optarg , nker );
   return( true );
  case( 'K' ):
   Str2Sthg( optarg , kwhere );
   return( true );
  case( 'r' ):
   refused = true;
   return( true );
  case( 'P' ):
   Str2Sthg( optarg , planted );
   return( true );
  default:
   return( false );
  }
 }

/*--------------------------------------------------------------------------*/

int main( int argc , char ** argv )
{
 std::set_terminate( smspp_terminate );

 // reading command line parameters - - - - - - - - - - - - - - - - - - - - -

 docopt_desc = "SMS++ tester of the :MILPSolver on convex MIQPs.\n";
 filename_optional = true;
 // no BlockConfig is read here, so neither -B nor -F
 override_short_opt( 'B' );
 override_short_opt( 'F' );
 short_opts += "n:i:m:t:q:w:u:bo:xz:e:k:K:rP:";
 const std::vector< option > my_opts = {
  { "nvar" , required_argument , nullptr , 'n' } ,
  { "intfrac" , required_argument , nullptr , 'i' } ,
  { "nrows" , required_argument , nullptr , 'm' } ,
  { "type" , required_argument , nullptr , 't' } ,
  { "equalities" , required_argument , nullptr , 'q' } ,
  { "ranged" , required_argument , nullptr , 'w' } ,
  { "intbound" , required_argument , nullptr , 'u' } ,
  { "binary" , no_argument , nullptr , 'b' } ,
  { "contbound" , required_argument , nullptr , 'o' } ,
  { "maximize" , no_argument , nullptr , 'x' } ,
  { "infeasible" , required_argument , nullptr , 'z' } ,
  { "seed" , required_argument , nullptr , 'e' } ,
  { "kernel" , required_argument , nullptr , 'k' } ,
  { "kernelon" , required_argument , nullptr , 'K' } ,
  { "refused" , no_argument , nullptr , 'r' } ,
  { "planted" , required_argument , nullptr , 'P' }
  };
 long_opts.insert( std::prev( long_opts.end() ) , my_opts.begin() ,
		   my_opts.end() );
 help +=
   "  -n, --nvar <n>                  number of variables [20]\n"
   "  -i, --intfrac <p>               fraction of integer variables [0.5]\n"
   "  -m, --nrows <m>                 number of rows [1]\n"
   "  -t, --type <t>                  0: A, b in [-1, 1], 1: A in [0, 1]\n"
   "                                  and b half the rows [0]\n"
   "  -q, --equalities <k>            the first k rows are equalities [0]\n"
   "  -w, --ranged <k>                the last k rows are ranged [0]\n"
   "  -u, --intbound <u>              integer variables in [-u, u], 0 for\n"
   "                                  none [0]\n"
   "  -b, --binary                    integer variables binary\n"
   "  -o, --contbound <u>             continuous variables in [-u, u], 0\n"
   "                                  for none [0]\n"
   "  -x, --maximize                  maximize the negated objective\n"
   "  -z, --infeasible <k>            1: infeasible relaxation, 2: no\n"
   "                                  integer solution [0]\n"
   "  -e, --seed <s>                  seed of the random generator [0]\n"
   "  -k, --kernel <k>                k eigenvalues of Q are 0 [0]\n"
   "  -K, --kernelon <w>              their eigenvectors on 0: the integer\n"
   "                                  variables, 1: all, 2: the continuous\n"
   "                                  ones; 3: Q = 0 [0]\n"
   "  -r, --refused                   FASTQPAMILPSolver must refuse it\n"
   "  -P, --planted <R>               the rows integer, coefficients in\n"
   "                                  [1, R], sides of a planted integer\n"
   "                                  point, 0 for none [0]\n";

 process_args( argc , argv , process_specific_arg );
 require_solver_config();

 if( ( n < 2 ) || ( pint < 0 ) || ( pint > 1 ) ) {
  cerr << "error: n must be at least 2 and the fraction in [ 0 , 1 ]" << endl;
  return( 1 );
  }

 if( ( planted < 0 ) || ( ( planted > 0 ) && ( pint > 0 ) &&
			  ( ( ubnd <= 0 ) && ( ! binary ) ) ) ) {
  cerr << "error: -P needs R >= 0 and bounded integer variables" << endl;
  return( 1 );
  }

 rg.seed( seed );
 generate();

 // the support of the kernel must have room for it
 const Index ksup = ( kwhere == 0 ) ? n1 : ( kwhere == 2 ) ? n - n1 : n;
 if( ( kwhere < 0 ) || ( kwhere > 3 ) ||
     ( ( kwhere < 3 ) && ( nker > ksup ) ) ) {
  cerr << "error: -K must be in 0 ... 3, and -k at most the variables it says"
       << endl;
  return( 1 );
  }

 if( ( infeas == 2 ) && ( ( n1 < 2 ) || ( ( ubnd <= 0 ) && ( ! binary ) ) ) ) {
  cerr << "error: -z 2 needs two bounded integer variables" << endl;
  return( 1 );
  }

 cout << "n = " << n << ", n1 = " << n1 << ", m = " << A.size() << ", type "
      << ( type == 0 ? "a" : "b" ) << ", seed " << seed
      << ( maximize ? ", max" : ", min" ) << endl;

 auto block = build();

 // attach the Solver - - - - - - - - - - - - - - - - - - - - - - - - - - - -

 Configuration * bsc = Configuration::deserialize( sconf_file );
 if( ! bsc ) {
  cerr << "Error: cannot load BSC from " << sconf_file << endl;
  return( 1 );
  }
 s_config_Block( block , bsc , sconf_file );

 if( block->get_registered_solvers().empty() ) {
  delete bsc;
  delete block;
  return( 77 );
  }

 apply_solver_verbosity( block );

 // an instance to be refused: each FASTQPAMILPSolver must return kError,
 // and nothing is compared
 if( refused ) {
  bool ok = true;
  for( auto s : block->get_registered_solvers() ) {
   if( s->classname() != "FASTQPAMILPSolver" )
    continue;
   const int st = s->compute( false );
   cout << "  " << s->classname();
   if( st == Solver::kError )
    cout << " refuses it" << endl;
   else {
    cout << " does not refuse it: status " << st << endl;
    ok = false;
    }
   }
  if( ok )
   cout << GREEN( All tests passed!! ) << endl;
  else
   cout << RED( Shit happened!! ) << endl;
  s_config_Block( block , bsc );
  delete bsc;
  delete block;
  return( ok ? 0 : 1 );
  }

 // solve and cross-check - - - - - - - - - - - - - - - - - - - - - - - - - -
 // each Solver is read by its bounds, and the solution it writes is checked
 // on the data of the instance

 bool solutions_ok = true;
 std::map< std::size_t , long > nodes;
 auto classify = [ & ]( Solver * s , std::size_t k ) {
  auto reading = read_bounds( s , k );

  if( auto ms = dynamic_cast< MILPSolver * >( s ) )
   try {
    nodes[ k ] = ms->get_explored_nodes();
    }
   catch( std::exception & ) {
    }

  if( ! s->has_var_solution() )
   return( reading );

  // the solution written now, checked on the data of the instance, which
  // is the h-th one of the Solver: x and its value, if they are right
  const auto check = [ & ]( int h , vector< double > & x ,
			    double & dec ) -> bool {
   s->get_var_solution();
   auto xv = block->get_static_variable_v< ColVariable >( "x" );
   x.resize( n );
   for( Index j = 0 ; j < n ; ++j )
    x[ j ] = ( *xv )[ j ].get_value();
   double val;
   string where;
   const double viol = violation( x , val , where );
   dec = s->get_var_value();
   const string what = "Solver " + to_string( k ) + ( h ? ": its solution " +
		       to_string( h ) : string( ": its solution" ) );
   bool good = true;
   if( viol > FTOL ) {
    cout << what << " violates " << where << " by " << viol << endl;
    good = false;
    }
   if( std::abs( val - dec ) > TOL * std::max( 1.0 , std::abs( val ) ) ) {
    cout << what << " is worth " << val << ", not " << dec << endl;
    good = false;
    }
   return( good );
   };

  vector< double > x;
  double dec;
  if( ! check( 0 , x , dec ) )
   solutions_ok = false;

  // the others of a BranchAndXSolver with intMaxSol > 1 [see
  // Solver::new_var_solution()]: each one feasible and of the value given,
  // which the bound on its side says too, not better than the one before
  // it, within dblRAccSol and dblAAccSol of the bound on the other side
  // when they are finite, different from those before it, and at most
  // intMaxSol in all
  const int ms = s->get_int_par( Solver::intMaxSol );
  if( ( ms <= 1 ) || ( s->classname() != "BranchAndXSolver" ) )
   return( reading );
  const bool maxs = ( block->get_objective_sense() == Objective::eMax );
  const double bound = maxs ? s->get_ub() : s->get_lb();
  const double racc = s->get_dbl_par( Solver::dblRAccSol );
  const double aacc = s->get_dbl_par( Solver::dblAAccSol );
  vector< vector< double > > seen( 1 , x );
  double previous = dec;
  while( s->new_var_solution() ) {
   const int h = int( seen.size() );
   const string what = "Solver " + to_string( k ) + ": its solution " +
		       to_string( h );
   const double side = maxs ? s->get_lb() : s->get_ub();
   bool good = check( h , x , dec );
   const double tv = TOL * std::max( 1.0 , std::abs( dec ) );
   const double gap = maxs ? bound - dec : dec - bound;
   string err;
   if( std::abs( side - dec ) > tv )
    err = "has a bound " + to_string( side ) + " != its value";
   else if( maxs ? dec > previous + tv : dec < previous - tv )
    err = "is better than the one before it";
   else if( std::isfinite( bound ) && std::isfinite( aacc ) &&
	    ( gap > aacc + tv ) )
    err = "is beyond dblAAccSol of the bound";
   else if( std::isfinite( bound ) && std::isfinite( racc ) &&
	    ( gap > racc * std::max( { std::abs( dec ) , std::abs( bound ) ,
				       1.0 } ) + tv ) )
    err = "is beyond dblRAccSol of the bound";
   else if( std::find( seen.begin() , seen.end() , x ) != seen.end() )
    err = "repeats one before";
   else if( h >= ms )
    err = "is beyond intMaxSol";
   if( ! err.empty() ) {
    cout << what << " " << err << endl;
    good = false;
    }
   if( ! good ) {
    solutions_ok = false;
    break;
    }
   seen.push_back( x );
   previous = dec;
   }
  cout << "Solver " << k << ": " << seen.size() << " solutions" << endl;

  return( reading );
  };

 bool ok = SolveAll( block , classify ,
		     std::numeric_limits< double >::quiet_NaN() , TOL );

 cout << "nodes:";
 const auto & slvs = block->get_registered_solvers();
 std::size_t k = 0;
 for( auto s : slvs ) {
  cout << " " << s->classname() << " ";
  if( nodes.count( k ) )
   cout << nodes[ k ];
  else
   cout << "-";
  ++k;
  }
 cout << endl;

 // the sources of the true solutions of each BranchAndXSolver
 ok = print_incumbent_sources( block ) && ok;

 ok = ok && solutions_ok;
 if( ok )
  cout << GREEN( All tests passed!! ) << endl;
 else
  cout << RED( Shit happened!! ) << endl;

 // destroy objects - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

 s_config_Block( block , bsc );
 delete bsc;
 delete block;

 return( ok ? 0 : 1 );

 }  // end( main )

/*--------------------------------------------------------------------------*/
/*------------------------ End File test.cpp -------------------------------*/
/*--------------------------------------------------------------------------*/
