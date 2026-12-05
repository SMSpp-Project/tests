/*--------------------------------------------------------------------------*/
/*-------------------------- File test.cpp ---------------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * Main for testing GeneralizedAssignmentBlock.
 *
 * An instance of the Generalized Assignment Problem is loaded into a
 * GeneralizedAssignmentBlock, a BlockSolverConfig is applied that registers
 * to it the Solver to be compared, and SolveAll() cross-checks them against
 * one another and, if given with -r, against the optimum of the instance.
 * The Solver are typically a :MILPSolver on the abstract representation of
 * the whole tree and a LagrangianDualSolver relaxing the constraints that
 * link the BinaryKnapsackBlock sub-Block, whose sub-problems are solved by
 * a Solver of BinaryKnapsackBlock; the Lagrangian dual of this integer
 * problem is a relaxation, which -R declares. With -K the Solver are then
 * computed again after each of a sequence of random changes of the costs and
 * of the capacities, made in the BinaryKnapsackBlock of the agents.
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
#include <iostream>

#include "common_utils.h"

#include "GeneralizedAssignmentBlock.h"

/*--------------------------------------------------------------------------*/
/*-------------------------------- USING -----------------------------------*/
/*--------------------------------------------------------------------------*/

using namespace SMSpp_di_unipi_it;

/*--------------------------------------------------------------------------*/
/*------------------------------ FUNCTIONS ---------------------------------*/
/*--------------------------------------------------------------------------*/
// one step of -K: one to three changes, each of the cost of a job for an
// agent (c, by up to 20%) or of the capacity of an agent (b, from -5% to
// +20%), rounded since the data are integer; the costs are the profits of
// the BinaryKnapsackBlock of the agent and the capacity is its own, while
// get_Costs() keeps those loaded, so that c is only for the Solver that
// read the costs in the sub-Block

static std::string gab_step( Block * block , std::mt19937 & rg )
{
 const auto gab = static_cast< GeneralizedAssignmentBlock * >( block );
 std::string kinds;
 for( char c : std::string( "cb" ) )
  if( modseq_allows( c ) )
   kinds += c;
 if( kinds.empty() )
  return( " nothing" );

 using Index = Block::Index;
 std::uniform_int_distribution< int > nchg( 1 , 3 );
 std::uniform_int_distribution< std::size_t > kind( 0 , kinds.size() - 1 );
 std::uniform_int_distribution< Index > agent( 0 , gab->get_NAgents() - 1 );
 std::uniform_int_distribution< Index > job( 0 , gab->get_NJobs() - 1 );
 std::uniform_real_distribution<> cf( -0.2 , 0.2 );
 std::uniform_real_distribution<> bf( -0.05 , 0.2 );

 std::ostringstream what;
 for( int h = nchg( rg ) ; h-- ; ) {
  const char c = kinds[ kind( rg ) ];
  const Index i = agent( rg );
  const auto bkb = gab->get_knapsack( i );
  if( c == 'c' ) {
   const Index j = job( rg );
   const double p = std::round( bkb->get_Profit( j ) * ( 1 + cf( rg ) ) );
   bkb->chg_profits( Block::MF_dbl_sp( & p , 1 ) , Block::Range( j , j + 1 ) );
   what << " c[" << i << "," << j << "]=" << p;
   }
  else {
   const double b = std::round( bkb->get_Capacity() * ( 1 + bf( rg ) ) );
   bkb->chg_capacity( b );
   what << " b[" << i << "]=" << b;
   }
  }
 return( what.str() );
 }

/*--------------------------------------------------------------------------*/
/*--------------------------------- MAIN -----------------------------------*/
/*--------------------------------------------------------------------------*/
// all is done by load_solve_test() of common_utils, the options being those
// it handles (the instance positional, -S / -F / -B / -c / -p / -D / -v / -E
// / -R, -r, the optimum of the instance, and -K, made by gab_step())

int main( int argc , char ** argv )
{
 return( load_solve_test( argc , argv ,
                          "SMS++ GeneralizedAssignmentBlock test.\n" ,
                          "GeneralizedAssignmentBlock" , false , 1e-6 ,
                          gab_step ,
                          "                                    c costs, "
                          "b capacities\n" ) );
 }

/*--------------------------------------------------------------------------*/
/*-------------------------- End File test.cpp -----------------------------*/
/*--------------------------------------------------------------------------*/
