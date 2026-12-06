/*--------------------------------------------------------------------------*/
/*------------------------ File planning_tssb_gen.cpp ----------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 *
 * Writes a stochastic planning task as a TwoStageStochasticBlock: the
 * scenario sub-Block is the PlanningBlock of a deterministic task (the
 * output.sas of Fast Downward), and the scenarios change, through the
 * methods that PlanningBlock registers in the methods factory, the costs of
 * the operators (mode c, PlanningBlock::chg_costs), their availability
 * (mode f, PlanningBlock::chg_available) and the initial state (mode i,
 * PlanningBlock::chg_init). The here-and-now decisions are the operators of
 * the first k steps of the structure kTimeExpanded, i.e., a prefix of the
 * plan shared by all the scenarios, and, with -d, the design Variable of
 * the operators, whose design cost is d times their cost [see
 * PlanningBlock::set_design_costs()], i.e., which operators are built
 * before the scenario is known; the BlockConfig of the run has to give
 * kTimeExpanded, with a horizon of at least k steps.
 *
 *   planning_tssb_gen -i <task.sas> -o <output.nc4> [-m <modes>]
 *                     [-n <scenarios>] [-k <prefix>] [-d <design>]
 *                     [-v <variation>] [-p <failure>] [-r <walk>]
 *                     [-s <seed>]
 *
 * In a scenario, the cost of each operator is its cost times a multiplier
 * drawn uniformly in [ 1 - v , 1 + v ] (mode c), each operator fails, i.e.,
 * is disabled, with probability p (mode f), and the initial state is the
 * state reached from that of the task by r operators drawn uniformly among
 * the applicable ones (mode i); the modes are the letters of <modes>, "c"
 * by default, and the scenarios have the same probability. Of course, a
 * scenario may have no plan (e.g., if an operator that every plan needs
 * fails), and a prefix may not be applicable in all the scenarios when the
 * initial state changes.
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

#include <PlanningBlock.h>
#include <DiscreteScenarioSet.h>

/*--------------------------------------------------------------------------*/

using namespace SMSpp_di_unipi_it;

using Index = Block::Index;

/*--------------------------------------------------------------------------*/

static void usage( const char * exe )
{
 std::cerr << "usage: " << exe << " -i <task.sas> -o <output.nc4>"
           << " [-m <modes>] [-n <scenarios>] [-k <prefix>] [-d <design>]"
           << " [-v <variation>] [-p <failure>] [-r <walk>] [-s <seed>]"
           << std::endl;
 exit( 1 );
 }

/*--------------------------------------------------------------------------*/
/// a vector of AbstractPath into \p g: one per element of \p paths, each a
/// sequence of nodes ( type , group , element , range )

struct Node {
 char f_type;
 unsigned int f_group , f_element , f_range;
 };

static void put_paths( netCDF::NcGroup g ,
		       const std::vector< std::vector< Node > > & paths )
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

int main( int argc , char ** argv )
{
 std::string input , output , modes = "c";
 int N = 10 , k = 0 , r = 3;
 double v = 0.2 , p = 0.05 , design = 0;
 unsigned seed = 1;
 int opt;
 while( ( opt = getopt( argc , argv , "i:o:m:n:k:d:v:p:r:s:h" ) ) != -1 )
  switch( opt ) {
   case 'i': input = optarg; break;
   case 'o': output = optarg; break;
   case 'm': modes = optarg; break;
   case 'n': N = std::atoi( optarg ); break;
   case 'k': k = std::atoi( optarg ); break;
   case 'd': design = std::atof( optarg ); break;
   case 'v': v = std::atof( optarg ); break;
   case 'p': p = std::atof( optarg ); break;
   case 'r': r = std::atoi( optarg ); break;
   case 's': seed = std::atoi( optarg ); break;
   default: usage( argv[ 0 ] );
   }
 if( input.empty() || output.empty() || ( N < 1 ) || ( k < 0 ) ||
     ( v < 0 ) || ( v >= 1 ) || ( p < 0 ) || ( p > 1 ) || ( r < 0 ) ||
     ( design < 0 ) ||
     ( modes.find_first_not_of( "cfi" ) != std::string::npos ) )
  usage( argv[ 0 ] );

 // the deterministic task- - - - - - - - - - - - - - - - - - - - - - - - - -

 std::ifstream in( input );
 if( ! in ) {
  std::cerr << "planning_tssb_gen: cannot open " << input << std::endl;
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

 // the scenarios: for each mode in the order of <modes>, its data - - - - -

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

 std::vector< std::vector< double > > scenarios( N );
 for( auto & sc : scenarios )
  for( char m : modes )
   switch( m ) {
    case 'c':
     for( Index o = 0 ; o < no ; ++o )
      sc.push_back( pb.get_Op( o ).f_cost * mult( gen ) );
     break;
    case 'f':
     for( Index o = 0 ; o < no ; ++o )
      sc.push_back( fail( gen ) ? 0 : 1 );
     break;
    default:
     for( auto d : walk() )
      sc.push_back( d );
    }

 // the TwoStageStochasticBlock- - - - - - - - - - - - - - - - - - - - - - -

 netCDF::NcFile f( output , netCDF::NcFile::replace );
 f.putAtt( "SMS++_file_type" , netCDF::NcInt() , 1 );

 auto g = f.addGroup( "Block_0" );
 g.putAtt( "type" , "TwoStageStochasticBlock" );
 g.addDim( "NumberScenarios" , N );

 // one path per x_{o,t} of the prefix and per z_o: a 'B' node selecting
 // the AbstractBlock of the operators, which comes after the nv MCFBlock of
 // kTimeExpanded, and a 'V' node selecting the element o + t * no of its
 // static group 0 (the x) or the element o of its static group 1 (the z)
 std::vector< std::vector< Node > > paths;
 for( Index t = 0 ; t < Index( k ) ; ++t )
  for( Index o = 0 ; o < no ; ++o ) {
   const unsigned int x = o + t * no;
   paths.push_back( { { 'B' , ( unsigned int ) nv , 0 , 0 } ,
		      { 'V' , 0 , x , x + 1 } } );
   }
 if( design > 0 )
  for( Index o = 0 ; o < no ; ++o )
   paths.push_back( { { 'B' , ( unsigned int ) nv , 0 , 0 } ,
		      { 'V' , 1 , ( unsigned int ) o ,
			( unsigned int ) o + 1 } } );
 if( ! paths.empty() )
  put_paths( g.addGroup( "StaticAbstractPath" ) , paths );

 // the StochasticBlock: the PlanningBlock and one mapping per mode, from
 // its slice of the scenario to all the operators or variables
 {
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
  put_paths( sg.addGroup( "AbstractPath" ) ,
	     std::vector< std::vector< Node > >( nm ) );
  }

 // the scenarios, by the serializer of the class
 {
  DiscreteScenarioSet dss;
  std::vector< double > weights( N , 1.0 / N );
  dss.load_from_memory( scenarios , weights );
  auto dg = g.addGroup( "DiscreteScenarioSet" );
  dss.serialize( dg );
  }

 std::cout << output << ": " << nv << " variables, " << no
           << " operators, " << N << " scenarios (" << modes
           << "), prefix of " << k << " steps"
           << ( design > 0 ? ", design" : "" ) << std::endl;
 return( 0 );
 }

/*--------------------------------------------------------------------------*/
/*-------------------- End File planning_tssb_gen.cpp ----------------------*/
/*--------------------------------------------------------------------------*/
