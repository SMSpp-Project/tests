/*--------------------------------------------------------------------------*/
/*-------------------------- File test.cpp ---------------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * Main for testing the parameters of ThinComputeInterface on the static type
 * of the :Solver of the modules.
 *
 * A class that redefines some of the set_par() or get_*_par() of its base
 * hides all the others, by index and by name, when it is the static type of
 * the call: then set_par( "intMaxIter" , 5 ) does not compile, and a double
 * given to a class that only redefines the int version is converted to int.
 * Each class below has to have all of them, as ThinComputeInterface; this is
 * checked at compile time, and then on objects, where intMaxIter is set by
 * name and dblRelAcc by index, and an int and a double parameter that the
 * :Solver keeps by itself are read back.
 *
 * Its return value is 0 if all the checks pass, 1 otherwise.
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

#include "BendersDecompositionSolver.h"
#include "BundleSolver.h"
#include "LagrangianDualRelaxationSolver.h"
#include "LagrangianDualSolver.h"
#include "MILPRelaxationSolver.h"
#include "MILPSolver.h"
#include "PrimalProximalHeur.h"

#include <concepts>
#include <iostream>
#include <string>
#include <vector>

/*--------------------------------------------------------------------------*/
/*-------------------------------- USING -----------------------------------*/
/*--------------------------------------------------------------------------*/

using namespace SMSpp_di_unipi_it;

using idx_type = Solver::idx_type;
using vint = std::vector< int >;
using vdbl = std::vector< double >;
using vstr = std::vector< std::string >;

/*--------------------------------------------------------------------------*/
/*------------------------- THE OVERLOADS THERE ----------------------------*/
/*--------------------------------------------------------------------------*/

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

static_assert( has_all_pars< BundleSolver > );
static_assert( has_all_pars< MILPSolver > );
static_assert( has_all_pars< MILPRelaxationSolver > );
static_assert( has_all_pars< LagrangianDualSolver > );
static_assert( has_all_pars< PrimalProximalHeur > );
static_assert( has_all_pars< LagrangianDualRelaxationSolver > );
static_assert( has_all_pars< BendersDecompositionSolver > );

/*--------------------------------------------------------------------------*/
/*---------------------------- ON OBJECTS ----------------------------------*/
/*--------------------------------------------------------------------------*/

static int n_failures = 0;

static void expect( bool ok , const std::string & what )
{
 if( ! ok ) {
  std::cout << "FAILED: " << what << std::endl;
  ++n_failures;
  }
 }

/*--------------------------------------------------------------------------*/
/* intMaxIter by name and dblRelAcc by index, as one writes them, and then
 * an int parameter set by name and a double one set by index that T keeps
 * by itself, read back by index and by name; \p dbl is Inf if T keeps none
 * of the double parameters without a Block. */

template< class T >
static void check( T & s , const std::string & who ,
		   const std::string & name , int value ,
		   idx_type dbl = Inf< idx_type >() )
{
 expect( s.set_par( "intMaxIter" , 5 ) , who + ": intMaxIter unknown" );
 s.set_par( Solver::dblRelAcc , 1e-7 );

 expect( s.set_par( name , value ) , who + ": " + name + " unknown" );
 expect( s.get_int_par( s.int_par_str2idx( name ) ) == value ,
	 who + ": " + name + " is not read back" );
 if( dbl < Inf< idx_type >() ) {
  s.set_par( dbl , 1e-7 );
  expect( s.get_dbl_par( s.dbl_par_idx2str( dbl ) ) == 1e-7 ,
	  who + ": " + s.dbl_par_idx2str( dbl ) + " is not read back" );
  }
 std::cout << who << ": done" << std::endl;
 }

/*--------------------------------------------------------------------------*/

int main( void )
{
 BundleSolver bs;
 check( bs , "BundleSolver" , "intMaxIter" , 5 , Solver::dblRelAcc );

 MILPSolver ms;
 check( ms , "MILPSolver" , "intRelaxIntVars" , 1 , MILPSolver::dblKKTTol );

 LagrangianDualSolver lds;
 check( lds , "LagrangianDualSolver" , "int_LDSlv_NNMult" , 1 );

 BendersDecompositionSolver bds;
 check( bds , "BendersDecompositionSolver" , "int_BDSlv_MaxRounds" , 5 ,
	Solver::dblRelAcc );

 if( n_failures ) {
  std::cout << n_failures << " check(s) failed" << std::endl;
  return( 1 );
  }
 return( 0 );
 }

/*--------------------------------------------------------------------------*/
/*------------------------- End File test.cpp ------------------------------*/
/*--------------------------------------------------------------------------*/
