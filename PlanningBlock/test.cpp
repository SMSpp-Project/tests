/*--------------------------------------------------------------------------*/
/*-------------------------- File test.cpp ---------------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * Main for testing PlanningBlock.
 *
 * A planning task in the format of the file output.sas of Fast Downward is
 * loaded into a PlanningBlock, whose structure the BlockConfig of -B gives
 * [see PlanningBlock::set_structure()], a BlockSolverConfig is applied that
 * registers to it the Solver to be compared, and SolveAll() cross-checks
 * them against one another and, if given with -r, against the optimum of
 * the instance. The Solver are typically a :MILPSolver on the abstract
 * representation of the whole tree and a LagrangianDualSolver relaxing the
 * rows that link the MCFBlock of the state variables and the AbstractBlock
 * of the operators: on the continuous relaxation the two solve the same
 * problem, since the sub-Block have the integrality property, while on the
 * integer problem the Lagrangian dual is a relaxation, which -R declares.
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

#include "common_utils.h"

#include "PlanningBlock.h"

/*--------------------------------------------------------------------------*/
/*-------------------------------- USING -----------------------------------*/
/*--------------------------------------------------------------------------*/

using namespace SMSpp_di_unipi_it;

/*--------------------------------------------------------------------------*/
/*--------------------------------- MAIN -----------------------------------*/
/*--------------------------------------------------------------------------*/
// all is done by load_solve_test() of common_utils, the options being those
// it handles (the instance positional, -S / -F / -B / -c / -p / -D / -v / -E
// / -R, and -r, the optimum of the instance)

int main( int argc , char ** argv )
{
 return( load_solve_test( argc , argv , "SMS++ PlanningBlock test.\n" ,
                          "PlanningBlock" ) );
 }

/*--------------------------------------------------------------------------*/
/*-------------------------- End File test.cpp -----------------------------*/
/*--------------------------------------------------------------------------*/
