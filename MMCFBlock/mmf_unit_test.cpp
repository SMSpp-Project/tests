/*--------------------------------------------------------------------------*/
/*------------------------- File mmf_unit_test.cpp -------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * Tester of how MMCFMaxMinSolver keeps its parameters: every set_par() and
 * get_*_par() of Solver is in view, by index and by name; each parameter
 * of the inexact Newton method has its default and its index, set_par( idx
 * , v ) giving back v from get_*_par( idx ) (a double with a value that a
 * conversion to int would lose), and its name; set_par() rejects the
 * values outside the range of each. A Solver out of the factory, with no
 * Block, no instance and no configuration file: the values in the code
 * are the data of the test.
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
#include <concepts>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

// the SMS++ classes from the C++20 modules if SMSPP_TESTS_IMPORT is defined
// [see SMSpp_TESTS_IMPORT in CMakeLists.txt of the tests], else from the
// headers
#ifdef SMSPP_TESTS_IMPORT
import smspp;
import smspp.mmcfblock;
#else
#include "MMCFMaxMinSolver.h"
#endif

/*--------------------------------------------------------------------------*/

using namespace std;
using namespace SMSpp_di_unipi_it;

using MMS = MMCFMaxMinSolver;
using idx_type = Solver::idx_type;

#define RED( x )   "\x1B[31m" #x "\033[0m"
#define GREEN( x ) "\x1B[32m" #x "\033[0m"

static int failed = 0;

/*--------------------------------------------------------------------------*/

static void check( bool ok , const std::string & what )
{
 cout << ( ok ? GREEN( ok ) : RED( KO ) ) << "   " << what << endl;
 if( ! ok )
  ++failed;
 }

/*--------------------------------------------------------------------------*/
/* A class that redefines some of the set_par() or get_*_par() of its base
 * hides all the others, by index and by name, and a double may then be
 * converted to the int of the version it redefines: MMCFMaxMinSolver has
 * all of them. */

using vint = std::vector< int >;
using vdbl = std::vector< double >;
using vstr = std::vector< std::string >;

template< class T , class V >
concept has_set_par = requires {
 static_cast< void ( T::* )( idx_type , V ) >( & T::set_par );
 static_cast< bool ( T::* )( const std::string & , V ) >( & T::set_par );
 };

template< class T >
concept has_get_par = requires( const T & t , idx_type i ,
                                const std::string & n ) {
 { t.get_int_par( i ) } -> std::same_as< int >;
 { t.get_int_par( n ) } -> std::same_as< int >;
 { t.get_dbl_par( i ) } -> std::same_as< double >;
 { t.get_dbl_par( n ) } -> std::same_as< double >;
 { t.get_str_par( n ) } -> std::same_as< const std::string & >;
 { t.get_vint_par( n ) } -> std::same_as< const vint & >;
 { t.get_vdbl_par( n ) } -> std::same_as< const vdbl & >;
 { t.get_vstr_par( n ) } -> std::same_as< const vstr & >;
 };

template< class T >
concept has_all_pars =
 has_set_par< T , int > && has_set_par< T , double > &&
 has_set_par< T , std::string && > &&
 has_set_par< T , const std::string & > &&
 has_set_par< T , vint && > && has_set_par< T , const vint & > &&
 has_set_par< T , vdbl && > && has_set_par< T , const vdbl & > &&
 has_set_par< T , vstr && > && has_set_par< T , const vstr & > &&
 has_get_par< T >;

static_assert( has_all_pars< MMS > );

/*--------------------------------------------------------------------------*/

/// true if set_par( idx , v ) throws std::invalid_argument, leaving the old

template< class V , class G >
static bool rejects( MMS & s , idx_type idx , V v , G get )
{
 const auto old = get();
 try {
  s.set_par( idx , v );
  }
 catch( const std::invalid_argument & ) {
  return( get() == old );
  }
 return( false );
 }

/*--------------------------------------------------------------------------*/

int main( void )
{
 auto s = dynamic_cast< MMS * >( Solver::new_Solver( "MMCFMaxMinSolver" ) );
 if( ! s ) {
  cerr << "Error: no MMCFMaxMinSolver in the factory" << endl;
  return( 1 );
  }

 // the int parameters: name, default 0, a value by index
 struct IntPar { const char * name; idx_type idx; int v; };
 const IntPar ints[] = {
  { "intNewtonArchive" , MMS::intNewtonArchive , 64 } ,
  { "intNewtonRetry" , MMS::intNewtonRetry , 2 } ,
  { "intNewtonBisect" , MMS::intNewtonBisect , 8 } ,
  { "intNewtonClose" , MMS::intNewtonClose , 2 } ,
  { "intNewtonCut" , MMS::intNewtonCut , 1 } };
 for( const auto & p : ints ) {
  const std::string n( p.name );
  check( s->int_par_str2idx( n ) == p.idx , n + " has its index" );
  check( s->int_par_idx2str( p.idx ) == n , n + " has its name" );
  check( ( s->get_dflt_int_par( p.idx ) == 0 ) &&
         ( s->get_int_par( p.idx ) == 0 ) , n + " is 0 by default" );
  s->set_par( p.idx , p.v );
  check( s->get_int_par( p.idx ) == p.v , n + " set by index" );
  check( rejects( *s , p.idx , -1 ,
                  [ & ]() { return( s->get_int_par( p.idx ) ); } ) ,
         n + " rejects -1" );
  }
 check( rejects( *s , MMS::intNewtonClose , 3 ,
                 [ & ]() { return( s->get_int_par( MMS::intNewtonClose ) ); }
                 ) , "intNewtonClose rejects 3" );
 check( rejects( *s , MMS::intNewtonCut , 2 ,
                 [ & ]() { return( s->get_int_par( MMS::intNewtonCut ) ); } ) ,
        "intNewtonCut rejects 2" );
 check( s->get_int_par( MMS::intSearch ) == 0 ,
        "intSearch is not touched" );

 // the double parameters: name, default 0, 0.5 by index
 struct DblPar { const char * name; idx_type idx; };
 const DblPar dbls[] = { { "dblNewtonAcc" , MMS::dblNewtonAcc } ,
                         { "dblNewtonSigma" , MMS::dblNewtonSigma } };
 const double nan = std::numeric_limits< double >::quiet_NaN();
 for( const auto & p : dbls ) {
  const std::string n( p.name );
  check( s->dbl_par_str2idx( n ) == p.idx , n + " has its index" );
  check( s->dbl_par_idx2str( p.idx ) == n , n + " has its name" );
  check( ( s->get_dflt_dbl_par( p.idx ) == 0 ) &&
         ( s->get_dbl_par( p.idx ) == 0 ) , n + " is 0 by default" );
  s->set_par( p.idx , 0.5 );
  check( s->get_dbl_par( p.idx ) == 0.5 , n + " set to 0.5 by index" );
  auto get = [ & ]() { return( s->get_dbl_par( p.idx ) ); };
  check( rejects( *s , p.idx , -0.5 , get ) , n + " rejects -0.5" );
  check( rejects( *s , p.idx , nan , get ) , n + " rejects NaN" );
  }
 check( rejects( *s , MMS::dblNewtonSigma , 1.0 ,
                 [ & ]() { return( s->get_dbl_par( MMS::dblNewtonSigma ) ); }
                 ) , "dblNewtonSigma rejects 1" );
 check( ( s->get_dbl_par( MMS::dblFreezeTol ) == 1e-6 ) &&
        ( s->get_dbl_par( MMS::dblLevelTol ) == 1e-6 ) ,
        "dblFreezeTol and dblLevelTol are not touched" );

 // the string parameter: name, default "", a file that is not there
 const std::string fb( "strFallbackBSC" );
 check( s->str_par_str2idx( fb ) == MMS::strFallbackBSC , fb +
        " has its index" );
 check( s->str_par_idx2str( MMS::strFallbackBSC ) == fb , fb +
        " has its name" );
 check( s->get_dflt_str_par( MMS::strFallbackBSC ).empty() &&
        s->get_str_par( MMS::strFallbackBSC ).empty() , fb +
        " is empty by default" );
 check( s->str_par_str2idx( "strInnerBSC" ) == MMS::strInnerBSC ,
        "strInnerBSC keeps its index" );
 s->set_par( MMS::strFallbackBSC , std::string() );
 check( s->get_str_par( MMS::strFallbackBSC ).empty() , fb +
        " set to empty by index" );

 // max_level() of intSearch 2 needs strFallbackBSC
 s->set_par( MMS::intSearch , 2 );
 bool logic = false;
 try {
  s->max_level( {} , {} );
  }
 catch( const std::logic_error & ) {
  logic = true;
  }
 check( logic , "max_level() with intSearch 2 and no strFallbackBSC "
        "throws" );
 s->set_par( MMS::intSearch , 0 );
 check( std::isnan( s->max_level( {} , {} ) ) ,
        "max_level() with no Block is NaN" );

 delete s;

 if( failed ) {
  cout << "MMCFMaxMin_unit_test: " << failed << " check(s) failed" << endl;
  return( 1 );
  }
 cout << "MMCFMaxMin_unit_test: all checks passed" << endl;
 return( 0 );
 }

/*--------------------------------------------------------------------------*/
/*---------------------- End File mmf_unit_test.cpp ------------------------*/
/*--------------------------------------------------------------------------*/
