/*--------------------------------------------------------------------------*/
/*--------------------- File planning_stochastic_gen.cpp -------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 *
 * Writes a stochastic planning task as a TwoStageStochasticBlock or, with
 * -L, as a MultiStageStochasticBlock of three stages: the scenario sub-Block
 * is the PlanningBlock of a deterministic task (the output.sas of Fast
 * Downward), and the scenarios change, through the methods that
 * PlanningBlock registers in the methods factory, the costs of the
 * operators (mode c, PlanningBlock::chg_costs), their availability (mode f,
 * PlanningBlock::chg_available) and the initial state (mode i,
 * PlanningBlock::chg_init). The PlanningBlock has to have the structure
 * kTimeExpanded, with a horizon of at least the steps of the stages: -T
 * gives it that structure over T steps in the file, so that every copy read
 * back from it builds the same one, or else the BlockConfig of the run has
 * to give it. With no step in the first stage, -x gives it instead the
 * structure kStatic, i.e., the state equation of each scenario, which is
 * the second stage of the design (-d) that a Benders decomposition solves
 * as a linear program.
 *
 *   planning_stochastic_gen -i <task.sas> -o <output.nc4> [-m <modes>]
 *                           [-n <scenarios>] [-k <prefix>] [-d <design>]
 *                           [-L <outer>[,...] -K <second>[,...]]
 *                           [-T <horizon> | -x]
 *                           [-v <variation>] [-p <failure>] [-r <walk>]
 *                           [-s <seed>] [-g <penalty>]
 *
 * Two stages: the here-and-now decisions are the operators of the first k
 * steps, i.e., a prefix of the plan shared by the n scenarios, and, with
 * -d, the design Variable of the operators, whose design cost is d times
 * their cost [see PlanningBlock::set_design_costs()]. With -g the goal is
 * soft, each variable that misses it costing the penalty [see
 * PlanningBlock::set_goal_penalty()], so that every scenario has a solution
 * whatever the here-and-now decisions, as a Benders decomposition with no
 * feasibility cut needs.
 *
 * Three stages (-L): the uncertainty is revealed twice, first among L outer
 * scenarios and then among n inner ones for each of them, whose data
 * combine the two draws; the first stage is as above, the operators of the
 * first k steps (and the design Variable, with -d) being shared by all the
 * L * n leaves, and the second stage is the operators of the first K > k
 * steps, shared by the leaves of the same outer scenario. Each outer
 * scenario is a TwoStageStochasticBlock with its own leaves, i.e., the
 * "baked" format of MultiStageStochasticBlock. More stages are asked with
 * lists, e.g., -L 2,3 -K 3,5: 2 scenarios of the second stage, each with 3
 * of the third, each with n leaves, the second stage being the operators of
 * the first 3 steps and the third those of the first 5, i.e., each outer
 * scenario but the last level is a MultiStageStochasticBlock in turn.
 *
 * In a scenario (a leaf), the cost of each operator is its cost times a
 * multiplier drawn uniformly in [ 1 - v , 1 + v ], once per stage (mode
 * c), each operator fails, i.e., is disabled, with probability p at each
 * stage (mode f), and the initial state is the state reached from that of
 * the task by r operators drawn uniformly among the applicable ones, drawn
 * at the first revelation only (mode i); the modes are the letters of
 * <modes>, "c" by default, and the scenarios of a level have the same
 * probability. The data of the PlanningBlock do not depend on the step,
 * hence a cost revealed at the second stage weighs on the first steps of
 * the plan too, which is the same in expectation, while a failure forbids
 * the operator at every step, which is conservative. Of course, a scenario
 * may have no plan, and a prefix may not be applicable in all the
 * scenarios when the initial state changes.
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
#include <fstream>
#include <functional>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <vector>

#include <getopt.h>

#include <PlanningBlock.h>
#include <DiscreteScenarioSet.h>

/*--------------------------------------------------------------------------*/

using namespace SMSpp_di_unipi_it;

using Index = Block::Index;

/*--------------------------------------------------------------------------*/

namespace {

void usage( const char * exe )
{
 std::cerr << "usage: " << exe << " -i <task.sas> -o <output.nc4>"
           << " [-m <modes>] [-n <scenarios>] [-k <prefix>] [-d <design>]"
           << " [-L <outer>[,...] -K <second>[,...]] [-T <horizon> | -x]"
           << " [-v <variation>]"
           << " [-p <failure>]"
           << " [-r <walk>] [-s <seed>] [-g <penalty>]" << std::endl;
 exit( 1 );
 }

/*--------------------------------------------------------------------------*/
/// a node of an AbstractPath: its type, group, element and range

struct Node {
 char f_type;
 unsigned int f_group , f_element , f_range;
 };

using Path = std::vector< Node >;

/// writes the vector of AbstractPath \p paths into \p g

void put_paths( netCDF::NcGroup g , const std::vector< Path > & paths )
{
 std::vector< unsigned int > start , group , element , range;
 std::string types;
 for( const auto & p : paths ) {
  start.push_back( types.size() );
  for( const auto & n : p ) {
   types += n.f_type;
   group.push_back( n.f_group );
   element.push_back( n.f_element );
   range.push_back( n.f_range );
   }
  }
 auto pdim = g.addDim( "PathDim" , paths.size() );
 auto tldim = g.addDim( "PathTotalLength" , types.size() );
 g.addVar( "PathStart" , netCDF::NcUint() , pdim ).putVar( start.data() );
 auto vt = g.addVar( "PathNodeTypes" , netCDF::NcChar() , tldim );
 auto vg = g.addVar( "PathGroupIndices" , netCDF::NcUint() , tldim );
 auto ve = g.addVar( "PathElementIndices" , netCDF::NcUint() , tldim );
 auto vr = g.addVar( "PathRangeIndices" , netCDF::NcUint() , tldim );
 if( ! types.empty() ) {
  vt.putVar( types.data() );
  vg.putVar( group.data() );
  ve.putVar( element.data() );
  vr.putVar( range.data() );
  }
 }

/*--------------------------------------------------------------------------*/
/// the paths to the x_{o,t} with t < steps and, with design, to the z_o: a
/// 'B' node selecting the AbstractBlock of the operators, which comes after
/// the nv MCFBlock of kTimeExpanded, and a 'V' node selecting the element
/// o + t * no of its static group 0 (the x) or o of its group 1 (the z)

std::vector< Path > here_and_now( Index nv , Index no , Index steps ,
				  bool design )
{
 std::vector< Path > paths;
 const auto B = Node{ 'B' , ( unsigned int ) nv , 0 , 0 };
 for( Index t = 0 ; t < steps ; ++t )
  for( Index o = 0 ; o < no ; ++o ) {
   const unsigned int x = o + t * no;
   paths.push_back( { B , { 'V' , 0 , x , x + 1 } } );
   }
 if( design )
  for( Index o = 0 ; o < no ; ++o )
   paths.push_back( { B , { 'V' , 1 , ( unsigned int ) o ,
			    ( unsigned int ) o + 1 } } );
 return( paths );
 }

/*--------------------------------------------------------------------------*/
/// writes into \p g a TwoStageStochasticBlock with the PlanningBlock \p pb,
/// the here-and-now \p paths, the mappings of \p modes and the equiprobable
/// \p scenarios

void put_tssb( netCDF::NcGroup g , const PlanningBlock & pb ,
	       const std::vector< Path > & paths , const std::string & modes ,
	       const std::vector< std::vector< double > > & scenarios )
{
 const Index nv = pb.get_NVars();
 const Index no = pb.get_NOps();

 g.putAtt( "type" , "TwoStageStochasticBlock" );
 g.addDim( "NumberScenarios" , scenarios.size() );
 if( ! paths.empty() )
  put_paths( g.addGroup( "StaticAbstractPath" ) , paths );

 // the StochasticBlock: the PlanningBlock and one mapping per mode, from
 // its slice of the scenario to all the operators or variables
 auto sg = g.addGroup( "StochasticBlock" );
 sg.putAtt( "type" , "StochasticBlock" );
 auto bg = sg.addGroup( "Block" );
 pb.serialize( bg );

 const auto nm = modes.size();
 auto ndm = sg.addDim( "NumberDataMappings" , nm );
 std::string dt , cl( nm , 'B' );
 std::vector< std::string > fn;
 std::vector< unsigned int > se;
 unsigned int from = 0;
 for( char m : modes ) {
  const unsigned int len = ( m == 'i' ) ? nv : no;
  dt += ( m == 'c' ) ? 'D' : 'I';
  fn.push_back( m == 'c' ? "PlanningBlock::chg_costs" :
		( m == 'f' ? "PlanningBlock::chg_available"
		           : "PlanningBlock::chg_init" ) );
  se.insert( se.end() , { from , from + len , 0 , len } );
  from += len;
  }
 sg.addVar( "DataType" , netCDF::NcChar() , ndm ).putVar( dt.data() );
 sg.addVar( "Caller" , netCDF::NcChar() , ndm ).putVar( cl.data() );
 auto vfn = sg.addVar( "FunctionName" , netCDF::NcString() , ndm );
 for( std::size_t i = 0 ; i < nm ; ++i )
  vfn.putVar( { i } , fn[ i ] );

 auto ssd = sg.addDim( "SetSizeDim" , 2 * nm );
 std::vector< unsigned int > ss( 2 * nm , 0 );  // all Range
 sg.addVar( "SetSize" , netCDF::NcUint() , ssd ).putVar( ss.data() );
 std::vector< unsigned char > ord( nm , 0 );
 sg.addVar( "Ordered" , netCDF::NcUbyte() , ndm ).putVar( ord.data() );
 auto sed = sg.addDim( "SetElementsDim" , se.size() );
 sg.addVar( "SetElements" , netCDF::NcUint() , sed ).putVar( se.data() );

 // each mapping acts on the PlanningBlock itself: empty paths
 put_paths( sg.addGroup( "AbstractPath" ) , std::vector< Path >( nm ) );

 DiscreteScenarioSet dss;
 dss.load_from_memory( scenarios , std::vector< double >(
			scenarios.size() , 1.0 / scenarios.size() ) );
 auto dg = g.addGroup( "DiscreteScenarioSet" );
 dss.serialize( dg );
 }

}  // end( namespace )

/*--------------------------------------------------------------------------*/

int main( int argc , char ** argv )
{
 std::string input , output , modes = "c";
 int N = 10 , k = 0 , r = 3 , T = 0;
 std::vector< int > Ls , Ks;  // the scenarios and the steps of each stage
 const auto list = []( const char * a ) {
  std::vector< int > v;
  std::stringstream ss( a );
  for( std::string t ; std::getline( ss , t , ',' ) ; )
   v.push_back( std::atoi( t.c_str() ) );
  return( v );
  };
 double v = 0.2 , p = 0.05 , design = 0 , pen = 0;
 unsigned seed = 1;
 bool untimed = false;
 const char * opts = "i:o:m:n:k:d:L:K:T:xv:p:r:s:g:h";
 int opt;
 while( ( opt = getopt( argc , argv , opts ) ) != -1 )
  switch( opt ) {
   case 'i': input = optarg; break;
   case 'o': output = optarg; break;
   case 'm': modes = optarg; break;
   case 'n': N = std::atoi( optarg ); break;
   case 'k': k = std::atoi( optarg ); break;
   case 'd': design = std::atof( optarg ); break;
   case 'L': Ls = list( optarg ); break;
   case 'K': Ks = list( optarg ); break;
   case 'T': T = std::atoi( optarg ); break;
   case 'x': untimed = true; break;
   case 'v': v = std::atof( optarg ); break;
   case 'p': p = std::atof( optarg ); break;
   case 'r': r = std::atoi( optarg ); break;
   case 's': seed = std::atoi( optarg ); break;
   case 'g': pen = std::atof( optarg ); break;
   default: usage( argv[ 0 ] );
   }
 // the steps of the stages increase, and each stage has scenarios
 bool stages = ( Ls.size() == Ks.size() );
 for( Index d = 0 ; stages && ( d < Ls.size() ) ; ++d )
  stages = ( Ls[ d ] > 0 ) && ( Ks[ d ] > ( d ? Ks[ d - 1 ] : k ) );
 const int Kmax = Ks.empty() ? k : Ks.back();
 if( input.empty() || output.empty() || ( N < 1 ) || ( k < 0 ) ||
     ( v < 0 ) || ( v >= 1 ) || ( p < 0 ) || ( p > 1 ) || ( r < 0 ) ||
     ( design < 0 ) || ( pen < 0 ) || ( ! stages ) ||
     ( T < 0 ) || ( ( T > 0 ) && ( T < Kmax ) ) ||
     ( untimed && ( ( T > 0 ) || ( k > 0 ) || ( ! Ls.empty() ) ) ) ||
     ( modes.find_first_not_of( "cfi" ) != std::string::npos ) )
  usage( argv[ 0 ] );

 // the deterministic task- - - - - - - - - - - - - - - - - - - - - - - - - -

 std::ifstream in( input );
 if( ! in ) {
  std::cerr << "planning_stochastic_gen: cannot open " << input << std::endl;
  return( 1 );
  }
 PlanningBlock pb;
 pb.load( in );
 const Index nv = pb.get_NVars();
 const Index no = pb.get_NOps();
 if( design > 0 ) {
  std::vector< double > dc( no );
  for( Index o = 0 ; o < no ; ++o )
   dc[ o ] = design * pb.get_Op( o ).f_cost;
  pb.set_design_costs( std::move( dc ) );
  }
 pb.set_goal_penalty( pen );
 if( ( T > 0 ) || untimed ) {
  SimpleConfiguration< std::pair< int , double > > sc(
	 { untimed ? PlanningBlock::kStatic : PlanningBlock::kTimeExpanded ,
	   double( T ) } );
  pb.set_structure( & sc );
  }

 // the draws - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

 std::mt19937 gen( seed );
 std::uniform_real_distribution<> mult( 1 - v , 1 + v );
 std::bernoulli_distribution fail( p );

 // the state reached from s0 by r operators drawn among the applicable ones
 const auto walk = [ & ]( void ) {
  auto s = pb.get_Init();
  for( int step = 0 ; step < r ; ++step ) {
   std::vector< Index > app;
   for( Index o = 0 ; o < no ; ++o ) {
    const auto & op = pb.get_Op( o );
    bool ok = true;
    for( const auto & [ w , d ] : op.f_prevail )
     ok = ok && ( s[ w ] == d );
    for( const auto & e : op.f_effect )
     ok = ok && ( ( e.f_pre < 0 ) || ( s[ e.f_var ] == Index( e.f_pre ) ) );
    if( ok )
     app.push_back( o );
    }
   if( app.empty() )
    break;
   const auto & op = pb.get_Op( app[ std::uniform_int_distribution< Index >(
					    0 , app.size() - 1 )( gen ) ] );
   for( const auto & e : op.f_effect )
    s[ e.f_var ] = e.f_post;
   }
  return( s );
  };

 // one draw of a level: the multipliers of the costs, the failures and the
 // initial state (the latter at the first level only)
 struct Draw {
  std::vector< double > f_mult;
  std::vector< bool > f_fail;
  std::vector< Index > f_init;
  };
 const auto draw = [ & ]( bool first ) {
  Draw d;
  for( Index o = 0 ; o < no ; ++o ) {
   d.f_mult.push_back( mult( gen ) );
   d.f_fail.push_back( fail( gen ) );
   }
  d.f_init = ( first && ( modes.find( 'i' ) != std::string::npos ) ) ?
             walk() : pb.get_Init();
  return( d );
  };

 // the scenario of a leaf out of the draws along its path
 const auto leaf = [ & ]( const std::vector< const Draw * > & path ) {
  std::vector< double > sc;
  for( char m : modes )
   switch( m ) {
    case 'c':
     for( Index o = 0 ; o < no ; ++o ) {
      double c = pb.get_Op( o ).f_cost;
      for( auto d : path )
       c *= d->f_mult[ o ];
      sc.push_back( c );
      }
     break;
    case 'f':
     for( Index o = 0 ; o < no ; ++o ) {
      bool f = false;
      for( auto d : path )
       f = f || d->f_fail[ o ];
      sc.push_back( f ? 0 : 1 );
      }
     break;
    default:
     for( auto s : path.front()->f_init )
      sc.push_back( s );
    }
  return( sc );
  };

 // the file - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

 netCDF::NcFile f( output , netCDF::NcFile::replace );
 f.putAtt( "SMS++_file_type" , netCDF::NcInt() , 1 );
 auto g = f.addGroup( "Block_0" );

 if( Ls.empty() ) {  // two stages
  std::vector< std::vector< double > > scenarios;
  for( int i = 0 ; i < N ; ++i ) {
   const auto d = draw( true );
   scenarios.push_back( leaf( { & d } ) );
   }
  put_tssb( g , pb , here_and_now( nv , no , k , design > 0 ) , modes ,
	    scenarios );
  }
 else {
  /* more stages: a MultiStageStochasticBlock per level of Ls, whose static
   * paths are the operators of the steps of its stage, and a
   * TwoStageStochasticBlock with n leaves below the last one; the draws are
   * taken in the order of the tree, depth first */
  std::vector< const Draw * > path;
  std::function< void( netCDF::NcGroup , Index ) > node =
   [ & ]( netCDF::NcGroup gr , Index d ) {
   const int steps = d ? Ks[ d - 1 ] : k;
   if( d == Ls.size() ) {  // the last level: the leaves
    std::vector< std::vector< double > > scenarios;
    for( int i = 0 ; i < N ; ++i ) {
     const auto in = draw( false );
     path.push_back( & in );
     scenarios.push_back( leaf( path ) );
     path.pop_back();
     }
    put_tssb( gr , pb , here_and_now( nv , no , steps , design > 0 ) ,
	      modes , scenarios );
    return;
    }
   gr.putAtt( "type" , "MultiStageStochasticBlock" );
   auto nsb = gr.addDim( "NumberSubBlocks" , Ls[ d ] );
   std::vector< double > prob( Ls[ d ] , 1.0 / Ls[ d ] );
   gr.addVar( "SubBlockProbabilities" , netCDF::NcDouble() , nsb ).putVar(
							       prob.data() );
   const auto here = here_and_now( nv , no , steps , design > 0 );
   if( ! here.empty() )
    put_paths( gr.addGroup( "StaticAbstractPath" ) , here );
   for( int l = 0 ; l < Ls[ d ] ; ++l ) {
    const auto dr = draw( d == 0 );
    path.push_back( & dr );
    node( gr.addGroup( "Block_" + std::to_string( l ) ) , d + 1 );
    path.pop_back();
    }
   };
  node( g , 0 );
  }

 std::cout << output << ": " << nv << " variables, " << no << " operators, ";
 for( auto l : Ls )
  std::cout << l << " x ";
 std::cout << N << " scenarios (" << modes << "), stages of " << k;
 for( auto K : Ks )
  std::cout << ", " << K;
 std::cout << " steps" << ( design > 0 ? ", design" : "" ) << std::endl;
 return( 0 );
 }

/*--------------------------------------------------------------------------*/
/*----------------- End File planning_stochastic_gen.cpp -------------------*/
/*--------------------------------------------------------------------------*/
