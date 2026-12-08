/*--------------------------------------------------------------------------*/
/*------------------------ File planning_sddp_gen.cpp ----------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 *
 * Writes a multistage planning task as an SDDPBlock: the plan of a task
 * (the output.sas of Fast Downward) is split into S stages of h steps, the
 * last one of l steps, the costs of the operators being random and
 * independent from a stage to the next. The problem of a stage is the
 * PlanningBlock of the task over its steps [see
 * PlanningBlock::set_future_cost()], with no goal but at the last stage,
 * and its state is the one-hot encoding of the values of the variables:
 * the BendersBFunction of the stage writes it, with the coefficients -1,
 * into both sides of the flow conservation rows of the nodes of step 0,
 * and the future cost is a PolyhedralFunction of the final state, i.e., of
 * the flows into the sink at the last step.
 *
 *   planning_sddp_gen -i <task.sas> -o <output.nc4> [-S <stages>]
 *                     [-H <steps>] [-l <last>] [-n <scenarios>]
 *                     [-v <variation>] [-s <seed>] [-c] [-g <penalty>]
 *
 * In each of the n scenarios, the cost of each operator at each stage but
 * the first, which is known, is its cost times a multiplier drawn uniformly
 * in [ 1 - v , 1 + v ], and the scenarios have the same probability; with v = 0 the problem is
 * deterministic. The initial state is that of the task, and the admissible
 * state of each stage is that state, the goal applied at the last one.
 * With -c each stage copies its state [see PlanningBlock::set_state_copy()]:
 * the BendersBFunction writes it, with the coefficients 1, into the rows
 * z = x of the copy, which a LagrangianDualSolver relaxes to give the
 * Lagrangian cuts of SDDiP. With -g the goal of the last stage is soft,
 * each variable that misses it costing the penalty [see
 * PlanningBlock::set_goal_penalty()], so that every stage has a solution
 * from any state, which SDDP needs when the last stage is too short to
 * reach the goal from some of the states before it.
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

#include <fstream>
#include <iostream>
#include <random>
#include <string>
#include <vector>

#include <getopt.h>

#include <AbstractPath.h>
#include <BendersBlock.h>
#include <BendersBFunction.h>
#include <PlanningBlock.h>

/*--------------------------------------------------------------------------*/

using namespace SMSpp_di_unipi_it;

using Index = Block::Index;

/*--------------------------------------------------------------------------*/

namespace {

void usage( const char * exe )
{
 std::cerr << "usage: " << exe << " -i <task.sas> -o <output.nc4>"
           << " [-S <stages>] [-H <steps>] [-l <last>] [-n <scenarios>]"
           << " [-v <variation>] [-s <seed>] [-c] [-g <penalty>]"
           << std::endl;
 exit( 1 );
 }

}  // end( namespace )

/*--------------------------------------------------------------------------*/

int main( int argc , char ** argv )
{
 std::string input , output;
 int S = 3 , H = 3 , last = 8 , N = 1;
 double v = 0 , pen = 0;
 unsigned seed = 1;
 bool copy = false;
 int opt;
 while( ( opt = getopt( argc , argv , "i:o:S:H:l:n:v:s:cg:h" ) ) != -1 )
  switch( opt ) {
   case 'i': input = optarg; break;
   case 'o': output = optarg; break;
   case 'S': S = std::atoi( optarg ); break;
   case 'H': H = std::atoi( optarg ); break;
   case 'l': last = std::atoi( optarg ); break;
   case 'n': N = std::atoi( optarg ); break;
   case 'v': v = std::atof( optarg ); break;
   case 's': seed = std::atoi( optarg ); break;
   case 'c': copy = true; break;
   case 'g': pen = std::atof( optarg ); break;
   default: usage( argv[ 0 ] );
   }
 if( input.empty() || output.empty() || ( S < 1 ) || ( H < 1 ) ||
     ( last < 1 ) || ( N < 1 ) || ( v < 0 ) || ( v >= 1 ) || ( pen < 0 ) )
  usage( argv[ 0 ] );

 // the task, for its sizes and data - - - - - - - - - - - - - - - - - - - -

 const auto load = [ & ]( PlanningBlock & pb ) {
  std::ifstream in( input );
  if( ! in ) {
   std::cerr << "planning_sddp_gen: cannot open " << input << std::endl;
   exit( 1 );
   }
  pb.load( in );
  };
 PlanningBlock task;
 load( task );
 const Index nv = task.get_NVars();
 const Index no = task.get_NOps();
 const Index ns = task.get_state_size();

 // the one-hot encoding of a state
 const auto encode = [ & ]( const std::vector< Index > & s ) {
  std::vector< double > z;
  for( Index w = 0 ; w < nv ; ++w )
   for( Index d = 0 ; d < task.get_Domain( w ) ; ++d )
    z.push_back( s[ w ] == d ? 1 : 0 );
  return( z );
  };

 // the scenarios: the costs of all the operators, stage after stage - - - -

 // the multipliers from the bits of std::mt19937, whose sequence is fixed
 // by the standard, unlike that of the distributions
 std::mt19937 gen( seed );
 const auto mult = [ & ]() {
  return( 1 - v + 2 * v * ( double( gen() ) / 4294967296.0 ) );
  };
 std::vector< double > scen;
 for( int k = 0 ; k < N ; ++k )
  for( int t = 0 ; t < S ; ++t )
   for( Index o = 0 ; o < no ; ++o )
    scen.push_back( task.get_Op( o ).f_cost * ( t ? mult() : 1 ) );

 // the SDDPBlock- - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

 netCDF::NcFile f( output , netCDF::NcFile::replace );
 f.putAtt( "SMS++_file_type" , netCDF::NcInt() , 1 );
 auto g = f.addGroup( "SDDPBlock" );
 g.putAtt( "type" , "SDDPBlock" );

 g.addDim( "NumPolyhedralFunctionsPerStage" , 1 );
 g.addDim( "TimeHorizon" , S );
 auto dn = g.addDim( "NumberScenarios" , N );
 g.addDim( "SubScenarioSize" , no );
 auto dsc = g.addDim( "ScenarioSize" , no * S );
 auto drg = g.addDim( "NumberRandomDataGroups" , 1 );
 auto das = g.addDim( "AdmissibleStateSize" , ns * S );
 auto dis = g.addDim( "InitialStateSize" , ns );

 unsigned int srdg = no;
 g.addVar( "SizeRandomDataGroups" , netCDF::NcUint() , drg ).putVar( & srdg );
 g.addVar( "Scenarios" , netCDF::NcDouble() , { dn , dsc } ).putVar(
							       scen.data() );
 unsigned int ssize = ns;
 g.addVar( "StateSize" , netCDF::NcUint() ).putVar( & ssize );

 const auto init = encode( task.get_Init() );
 auto goal = task.get_Init();
 for( const auto & [ w , d ] : task.get_Goal() )
  goal[ w ] = d;
 std::vector< double > adm;
 for( int t = 0 ; t < S ; ++t ) {
  const auto z = ( t + 1 < S ) ? init : encode( goal );
  adm.insert( adm.end() , z.begin() , z.end() );
  }
 g.addVar( "AdmissibleState" , netCDF::NcDouble() , das ).putVar(
								adm.data() );
 g.addVar( "InitialState" , netCDF::NcDouble() , dis ).putVar(
							       init.data() );

 // the stages: a StochasticBlock with the BendersBlock of the stage and the
 // mapping of its sub-scenario onto the costs of the PlanningBlock
 for( int t = 0 ; t < S ; ++t ) {
  auto sg = g.addGroup( "StochasticBlock_" + std::to_string( t ) );
  sg.putAtt( "type" , "StochasticBlock" );

  auto pb = new PlanningBlock;
  load( *pb );
  if( t + 1 < S )  // the goal is that of the last stage
   pb->chg_goal( std::vector< int >( nv , -1 ) , Block::Range( 0 , nv ) );
  pb->set_future_cost();
  pb->set_state_copy( copy );
  pb->set_goal_penalty( pen );
  SimpleConfiguration< std::pair< int , double > > sc(
	   { PlanningBlock::kTimeExpanded , double( t + 1 < S ? H : last ) } );
  pb->set_structure( & sc );
  pb->generate_abstract_variables();
  pb->generate_abstract_constraints();
  pb->generate_objective();

  // one row of A per row of the state, the copy having none for the last
  // value of each variable
  BendersBlock bb( nullptr , ns );
  BendersBFunction::VarVector x;
  BendersBFunction::MultiVector A;
  BendersBFunction::ConstraintVector rows;
  Index i = 0;
  for( Index w = 0 ; w < nv ; ++w )
   for( Index d = 0 ; d < pb->get_Domain( w ) ; ++d , ++i ) {
    x.push_back( const_cast< ColVariable * >( & bb.get_variables()[ i ] ) );
    if( auto r = pb->get_state_row( w , d ) ) {
     A.emplace_back( ns , 0 );
     A.back()[ i ] = copy ? 1 : -1;
     rows.push_back( r );
     }
    }
  const auto nr = rows.size();
  auto bbf = new BendersBFunction( pb , std::move( x ) , std::move( A ) ,
				   BendersBFunction::RealVector( nr , 0 ) ,
				   std::move( rows ) ,
				   BendersBFunction::ConstraintSideVector(
				     nr , BendersBFunction::eBoth ) );
  bb.set_function( bbf , eNoMod );
  auto bg = sg.addGroup( "Block" );
  bb.serialize( bg );

  auto ndm = sg.addDim( "NumberDataMappings" , 1 );
  char dt = 'D' , cl = 'B';
  sg.addVar( "DataType" , netCDF::NcChar() , ndm ).putVar( & dt );
  sg.addVar( "Caller" , netCDF::NcChar() , ndm ).putVar( & cl );
  std::string fn = "PlanningBlock::chg_costs";
  sg.addVar( "FunctionName" , netCDF::NcString() , ndm ).putVar( { 0 } ,
								  fn );
  auto ssd = sg.addDim( "SetSizeDim" , 2 );
  std::vector< unsigned int > ss = { 0 , 0 };
  sg.addVar( "SetSize" , netCDF::NcUint() , ssd ).putVar( ss.data() );
  auto sed = sg.addDim( "SetElementsDim" , 4 );
  std::vector< unsigned int > se = { 0 , ( unsigned int ) no ,
				     0 , ( unsigned int ) no };
  sg.addVar( "SetElements" , netCDF::NcUint() , sed ).putVar( se.data() );

  // the path from the BendersBlock to the PlanningBlock, the inner Block of
  // the BendersBFunction in its Objective; that to the PolyhedralFunctionBlock
  // of the future cost is the same at every stage, and it is written once
  auto ap = sg.addGroup( "AbstractPath" );
  AbstractPath::serialize( { AbstractPath( pb , & bb ) } , ap );
  if( t == 0 ) {
   auto fp = g.addGroup( "AbstractPath" );
   AbstractPath::serialize( { AbstractPath( pb->get_future_cost_Block() ,
					    & bb ) } , fp );
   }
  }

 std::cout << output << ": " << nv << " variables, " << no << " operators, "
	   << S << " stages of " << H << " steps (the last of " << last
	   << "), " << N << " scenarios, state of " << ns << std::endl;
 return( 0 );
 }

/*--------------------------------------------------------------------------*/
/*---------------------- End File planning_sddp_gen.cpp --------------------*/
/*--------------------------------------------------------------------------*/
