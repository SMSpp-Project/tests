/*--------------------------------------------------------------------------*/
/*------------------------ File cross_check_test.cpp -----------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * Unit test of the verdict of cross_check() [see common_utils.h] on readings
 * written by hand, i.e., with no Block and no Solver: each case is what some
 * Solver could return, and the verdict the testers have to give on it.
 *
 * The cases are those of the infinite bounds, which no comparison of
 * cross_check() looks at: a Solver that says it has a solution and returns
 * no finite bound on the side it is read on, such as a relaxation ending at
 * [ -inf , inf ], fails whatever its tolerance, while a heuristic returning
 * ( -inf , ub ] or a relaxation returning [ lb , inf ) passes, and so do a
 * Solver that is not a relaxation and stopped on a limit having found
 * nothing, and a relaxation with no bound when all the others say that the
 * problem is infeasible. Then those of the accuracy of a kOK, which is
 * claimed on the value alone: a relaxation whose interval is wider than
 * its tolerance, or a Solver of a minimization problem whose lower bound is
 * further than that from its value, passes, while a value further than that
 * from the best opposite bound, or a relaxation whose two ends contradict
 * each other, fails.
 *
 * \author Donato Meoli \n
 *         Dipartimento di Informatica \n
 *         Universita' di Pisa \n
 *
 * \copyright &copy; by Donato Meoli
 */
/*--------------------------------------------------------------------------*/
/*----------------------------- INCLUDES -----------------------------------*/
/*--------------------------------------------------------------------------*/

#include "common_utils.h"

#ifdef SMSPP_TESTS_IMPORT
import smspp;
#else
#include "Solver.h"
#endif

/*--------------------------------------------------------------------------*/
/*-------------------------------- USING -----------------------------------*/
/*--------------------------------------------------------------------------*/

using namespace SMSpp_di_unipi_it;

/*--------------------------------------------------------------------------*/
/*------------------------------ FUNCTIONS ---------------------------------*/
/*--------------------------------------------------------------------------*/

namespace {

constexpr double INF = std::numeric_limits< double >::infinity();
constexpr double NaN = std::numeric_limits< double >::quiet_NaN();

bool all_passed = true;

/*--------------------------------------------------------------------------*/
// one Solver, as cross_check() takes it

struct Case {
 SolverReading rd;
 bool hs = true;
 int status = Solver::kOK;
 };

// a relaxation of a minimization problem, i.e., bounding it from below

SolverReading relaxation( double lb , double ub , double eps = NaN )
{
 SolverReading r{ lb , ub , eps };
 r.valid = SolverReading::kLower;
 return( r );
 }

// a Solver of a problem of sense @p s

SolverReading of_sense( double lb , double ub , SolverReading::Sense s ,
                        double eps = NaN )
{
 SolverReading r{ lb , ub , eps };
 r.sense = s;
 return( r );
 }

/*--------------------------------------------------------------------------*/
// cross_check() of @p cs against @p ref, whose verdict has to be @p expected

void expect( const std::string & what , const std::vector< Case > & cs ,
             double ref , const std::string & expected )
{
 std::vector< SolverReading > rd;
 std::vector< bool > hs;
 std::vector< int > status;
 for( const auto & c : cs ) {
  rd.push_back( c.rd );
  hs.push_back( c.hs );
  status.push_back( c.status );
  }

 std::string verdict;
 double diff;
 const bool ok = cross_check( rd , hs , status , ref , 1e-5 , verdict ,
                              diff );
 const bool right = ( verdict == expected ) &&
                    ( ok == ( expected != "KO" ) );
 std::cout << what << ": " << verdict << ( right ? " -> OK" : " -> Error" )
           << std::endl;
 all_passed &= right;
 }

/*--------------------------------------------------------------------------*/

void check( const std::string & what , bool ok )
{
 std::cout << what << ( ok ? " -> OK" : " -> Error" ) << std::endl;
 all_passed &= ok;
 }

}  // end( anonymous namespace )

/*--------------------------------------------------------------------------*/
/*--------------------------------- MAIN -----------------------------------*/
/*--------------------------------------------------------------------------*/

int main( void )
{
 const double z = 2.540638371e+9;
 const Case exact{ SolverReading::exact( z ) };

 // the relaxations - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
 expect( "relaxation [ lb , inf ) against the optimum" ,
         { exact , { relaxation( z - 1e3 , INF , INF ) } } , z , "OK(f)" );
 expect( "relaxation [ -inf , inf ] with eps = inf" ,
         { exact , { relaxation( -INF , INF , INF ) } } , z , "KO" );
 expect( "relaxation [ -inf , inf ] stopped by a limit" ,
         { exact , { relaxation( -INF , INF ) , true , Solver::kStopTime } } ,
         z , "KO" );
 expect( "relaxation [ -inf , ub ] of low precision" ,
         { exact , { relaxation( -INF , z * ( 1 + 1e-6 ) ) , true ,
                     Solver::kLowPrecision } } , z , "KO" );
 expect( "relaxation [ -inf , ub ] of a minimization problem" ,
         { exact , { relaxation( -INF , z ) } } , z , "KO" );
 expect( "relaxation [ inf , inf ] while having a solution" ,
         { exact , { relaxation( INF , INF ) } } , z , "KO" );
 expect( "relaxation [ -inf , inf ] alone, no reference" ,
         { { relaxation( -INF , INF , INF ) } } , NaN , "KO" );
 expect( "relaxation [ -inf , inf ] alone, against the reference" ,
         { { relaxation( -INF , INF , INF ) } } , z , "KO" );
 expect( "relaxation [ -inf , inf ] where the others say infeasible" ,
         { { SolverReading() , false , Solver::kInfeasible } ,
           { relaxation( -INF , INF ) } } , NaN , "OK(e)" );

 // the Solver bounding both sides - - - - - - - - - - - - - - - - - - - - -
 expect( "heuristic ( -inf , ub ] with eps = inf" ,
         { exact , { SolverReading::upper_bound( z * ( 1 + 1e-7 ) ) } } , z ,
         "OK(f)" );
 expect( "the whole line from a Solver claiming its dblRelAcc" ,
         { exact , { SolverReading() } } , z , "KO" );
 expect( "the whole line from a Solver stopped by a limit" ,
         { exact , { SolverReading{ -INF , INF , INF } , true ,
                     Solver::kStopTime } } , z , "OK(f)" );
 expect( "an optimum of -inf" ,
         { exact , { SolverReading::exact( -INF ) } } , z , "KO" );
 expect( "an optimum of +inf stopped by a limit" ,
         { exact , { SolverReading::exact( INF ) , true ,
                     Solver::kStopIter } } , z , "KO" );
 expect( "a lower bound of -inf, eps = inf" ,
         { exact , { SolverReading::lower_bound( -INF ) } } , z , "KO" );
 expect( "a lower bound of -inf alone, no reference" ,
         { { SolverReading::lower_bound( -INF ) } } , NaN , "KO" );
 expect( "an upper bound of -inf" ,
         { exact , { SolverReading::upper_bound( -INF ) } } , z , "KO" );

 // the accuracy of a kOK, on the value alone - - - - - - - - - - - - - - -
 const auto kMin = SolverReading::kMin , kMax = SolverReading::kMax;
 const double d = z * 1e-3;  // well beyond the tolerance of 1e-5
 expect( "relaxation [ lb , ub ] wider than its eps" ,
         { exact , { relaxation( z - d , z - d / 2 , 1e-6 ) } } , z ,
         "OK(f)" );
 expect( "relaxation [ lb , ub ] with lb > ub" ,
         { exact , { relaxation( z - d / 2 , z - d , 1e-6 ) } } , z , "KO" );
 expect( "minimization, lb further than eps from the value ub" ,
         { exact , { of_sense( z - d , z , kMin , 1e-6 ) } } , z , "OK(f)" );
 expect( "minimization, lb of -inf under the value ub" ,
         { exact , { of_sense( -INF , z , kMin , 1e-6 ) } } , z , "OK(f)" );
 expect( "minimization, the value ub further than eps from the optimum" ,
         { exact , { of_sense( z - d , z + d , kMin , 1e-6 ) } } , z ,
         "KO" );
 expect( "maximization, ub further than eps from the value lb" ,
         { exact , { of_sense( z , z + d , kMax , 1e-6 ) } } , z , "OK(f)" );
 expect( "maximization, the value lb further than eps from the optimum" ,
         { exact , { of_sense( z - d , z + d , kMax , 1e-6 ) } } , z ,
         "KO" );
 expect( "sense unknown, lb further than eps from ub" ,
         { exact , { SolverReading{ z - d , z , 1e-6 } } } , z , "KO" );

 // the comparisons of a value with another - - - - - - - - - - - - - - - - -
 check( "rel_close( z , z ( 1 + 1e-7 ) , 1e-5 )" ,
        rel_close( z , z * ( 1 + 1e-7 ) , 1e-5 ) );
 check( "! rel_close( -inf , z , 1e-5 )" , ! rel_close( -INF , z , 1e-5 ) );
 check( "! rel_close( z , inf , 1e-5 )" , ! rel_close( z , INF , 1e-5 ) );
 check( "! rel_close( inf , inf , 1e-5 )" , ! rel_close( INF , INF , 1e-5 ) );
 check( "! CheckRefValue( -inf , z )" , ! CheckRefValue( -INF , z ) );

 if( all_passed )
  std::cout << GREEN( All tests passed!! ) << std::endl;
 else
  std::cout << RED( Shit happened!! ) << std::endl;

 return( all_passed ? 0 : 1 );
 }

/*--------------------------------------------------------------------------*/
/*---------------------- End File cross_check_test.cpp ---------------------*/
/*--------------------------------------------------------------------------*/
