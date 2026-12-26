/*--------------------------------------------------------------------------*/
/*------------------------ File sat_stochastic_gen.cpp ---------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 *
 * Writes a stochastic weighted MaxSAT instance as a TwoStageStochasticBlock:
 * the scenario sub-Block is the SATBlock of a deterministic instance (a
 * DIMACS CNF or WCNF file), and the scenarios change, through the methods
 * that SATBlock registers in the methods factory, the weights of the soft
 * clauses (mode w, SATBlock::chg_weights), whether some groups of hard
 * clauses are there (mode h, SATBlock::chg_active) and the costs of the
 * variables of the second stage (mode c, SATBlock::chg_costs).
 *
 *   sat_stochastic_gen -i <instance> -o <output.nc4> [-m <modes>]
 *                      [-n <scenarios>] [-k <first>] [-v <variation>]
 *                      [-p <off>] [-c <cost>] [-s <seed>]
 *
 * The here-and-now decisions are the first k variables x_0, ..., x_{k-1},
 * the ColVariable of the static group "x" of the SATBlock. Every hard
 * clause with one of them becomes soft, with a weight larger than the sum
 * of all the weights and of the absolute values of all the costs that a
 * scenario may have, so that the hard clauses left are on the variables of
 * the second stage only: since those of an instance with a solution are
 * satisfiable, and a scenario only switches some of them off, every
 * scenario has a solution whatever the here-and-now decisions, i.e., the
 * recourse is complete, as the Lagrangian dual over the scenarios needs.
 *
 * In a scenario, the weight of each soft clause of the instance is its
 * weight times a multiplier drawn uniformly in [ 1 - v , 1 + v ] (mode w),
 * each group of hard clauses is off with probability p (mode h), and the
 * cost of each variable of the second stage is drawn uniformly in
 * [ - c , c ] (mode c); the modes are the letters of <modes>, "w" by
 * default, and the scenarios have the same probability. A group is the set
 * of the hard clauses left on the same variables, e.g., the clauses that
 * encode one constraint of a CSP: its datum is one 0/1 component of the
 * scenario, which the SimpleDataMapping expands to all its clauses.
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
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <map>
#include <random>
#include <set>
#include <string>
#include <vector>

#include <getopt.h>

#include <SATBlock.h>
#include <DiscreteScenarioSet.h>

/*--------------------------------------------------------------------------*/

using namespace SMSpp_di_unipi_it;

using Index = Block::Index;

/*--------------------------------------------------------------------------*/

namespace {

void usage( const char * exe )
{
 std::cerr << "usage: " << exe << " -i <instance> -o <output.nc4>"
           << " [-m <modes>] [-n <scenarios>] [-k <first>]"
           << " [-v <variation>] [-p <off>] [-c <cost>] [-s <seed>]"
           << std::endl;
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
/// a SimpleDataMapping: the method, the type of its datum, the Range
/// [ from , from + len ) of the scenario and the indices it sets (all those
/// in [ 0 , len ) if empty, i.e., the SetTo is a Range)

struct Mapping {
 std::string f_name;
 char f_type;
 unsigned int f_from , f_len , f_first;
 std::vector< unsigned int > f_to;
 };

/// writes into \p g a TwoStageStochasticBlock with the SATBlock \p sb, the
/// first \p k variables as the here-and-now ones, the \p mappings and the
/// equiprobable \p scenarios

void put_tssb( netCDF::NcGroup g , const SATBlock & sb , Index k ,
	       const std::vector< Mapping > & mappings ,
	       const std::vector< std::vector< double > > & scenarios )
{
 g.putAtt( "type" , "TwoStageStochasticBlock" );
 g.addDim( "NumberScenarios" , scenarios.size() );

 // the paths to the x_i, i < k: element i of the static group 0, the "x"
 std::vector< Path > paths;
 for( Index i = 0 ; i < k ; ++i )
  paths.push_back( { { 'V' , 0 , ( unsigned int ) i ,
		       ( unsigned int ) i + 1 } } );
 if( ! paths.empty() )
  put_paths( g.addGroup( "StaticAbstractPath" ) , paths );

 // the StochasticBlock: the SATBlock and the mappings
 auto sg = g.addGroup( "StochasticBlock" );
 sg.putAtt( "type" , "StochasticBlock" );
 auto bg = sg.addGroup( "Block" );
 sb.serialize( bg );

 const auto nm = mappings.size();
 auto ndm = sg.addDim( "NumberDataMappings" , nm );
 std::string dt , cl( nm , 'B' );
 std::vector< unsigned int > ss , se;
 for( const auto & m : mappings ) {
  dt += m.f_type;
  ss.insert( ss.end() , { 0 , ( unsigned int ) m.f_to.size() } );
  se.insert( se.end() , { m.f_from , m.f_from + m.f_len } );
  if( m.f_to.empty() )
   se.insert( se.end() , { m.f_first , m.f_first + m.f_len } );
  else
   se.insert( se.end() , m.f_to.begin() , m.f_to.end() );
  }
 sg.addVar( "DataType" , netCDF::NcChar() , ndm ).putVar( dt.data() );
 sg.addVar( "Caller" , netCDF::NcChar() , ndm ).putVar( cl.data() );
 auto vfn = sg.addVar( "FunctionName" , netCDF::NcString() , ndm );
 for( std::size_t i = 0 ; i < nm ; ++i )
  vfn.putVar( { i } , mappings[ i ].f_name );

 auto ssd = sg.addDim( "SetSizeDim" , 2 * nm );
 sg.addVar( "SetSize" , netCDF::NcUint() , ssd ).putVar( ss.data() );
 auto sed = sg.addDim( "SetElementsDim" , se.size() );
 sg.addVar( "SetElements" , netCDF::NcUint() , sed ).putVar( se.data() );

 // each mapping acts on the SATBlock itself: empty paths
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
 std::string input , output , modes = "w";
 int N = 10 , k = 0;
 double v = 0.5 , p = 0.5 , c = 1;
 unsigned seed = 1;
 const char * opts = "i:o:m:n:k:v:p:c:s:h";
 int opt;
 while( ( opt = getopt( argc , argv , opts ) ) != -1 )
  switch( opt ) {
   case 'i': input = optarg; break;
   case 'o': output = optarg; break;
   case 'm': modes = optarg; break;
   case 'n': N = std::atoi( optarg ); break;
   case 'k': k = std::atoi( optarg ); break;
   case 'v': v = std::atof( optarg ); break;
   case 'p': p = std::atof( optarg ); break;
   case 'c': c = std::atof( optarg ); break;
   case 's': seed = std::atoi( optarg ); break;
   default: usage( argv[ 0 ] );
   }
 if( input.empty() || output.empty() || modes.empty() || ( N < 1 ) ||
     ( k < 0 ) || ( v < 0 ) || ( v >= 1 ) || ( p < 0 ) || ( p > 1 ) ||
     ( c < 0 ) ||
     ( modes.find_first_not_of( "whc" ) != std::string::npos ) )
  usage( argv[ 0 ] );

 // the deterministic instance- - - - - - - - - - - - - - - - - - - - - - - -

 std::ifstream in( input );
 if( ! in ) {
  std::cerr << "sat_stochastic_gen: cannot open " << input << std::endl;
  return( 1 );
  }
 SATBlock sb;
 sb.load( in );
 const Index n = sb.get_number_variables();
 if( Index( k ) > n ) {
  std::cerr << "sat_stochastic_gen: " << k << " here-and-now variables, "
            << "but only " << n << " in " << input << std::endl;
  return( 1 );
  }

 auto clauses = sb.get_clauses().to_vectors();
 auto weights = sb.get_weights();
 const Index m = clauses.size();

 // the soft clauses of the instance, and the largest sum of their weights
 // and of the costs that a scenario may have
 std::vector< unsigned int > soft;
 double big = 1 + ( n - k ) * c;
 for( Index i = 0 ; i < m ; ++i )
  if( weights[ i ] < Inf< double >() ) {
   soft.push_back( i );
   big += ( 1 + v ) * weights[ i ];
   }

 // the hard clauses with a here-and-now variable become soft, of weight
 // big; the others are dealt out to the groups of their variables
 std::map< std::set< int > , Index > group_of;
 std::vector< std::vector< unsigned int > > groups;
 for( Index i = 0 ; i < m ; ++i ) {
  if( weights[ i ] < Inf< double >() )
   continue;
  std::set< int > vars;
  for( auto l : clauses[ i ] )
   vars.insert( std::abs( l ) - 1 );
  if( vars.empty() )  // the empty clause, never satisfied
   continue;
  if( *vars.begin() < k ) {
   weights[ i ] = big;
   continue;
   }
  auto [ it , added ] = group_of.try_emplace( vars , groups.size() );
  if( added )
   groups.emplace_back();
  groups[ it->second ].push_back( i );
  }
 sb.load( n , std::move( clauses ) , std::move( weights ) );

 // the mappings, in the order of the modes- - - - - - - - - - - - - - - - -

 std::vector< Mapping > mappings;
 unsigned int from = 0;
 for( char md : modes )
  switch( md ) {
   case 'w':
    mappings.push_back( { "SATBlock::chg_weights" , 'D' , from ,
			  ( unsigned int ) soft.size() , 0 , soft } );
    from += soft.size();
    break;
   case 'h':  // one component per group, expanded to its clauses
    for( const auto & gr : groups ) {
     mappings.push_back( { "SATBlock::chg_active" , 'I' , from , 1 , 0 ,
			   gr } );
     ++from;
     }
    break;
   default:
    mappings.push_back( { "SATBlock::chg_costs" , 'D' , from ,
			  ( unsigned int ) ( n - k ) , ( unsigned int ) k ,
			  {} } );
    from += n - k;
   }

 // the draws - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

 std::mt19937 gen( seed );
 std::uniform_real_distribution<> mult( 1 - v , 1 + v );
 std::bernoulli_distribution off( p );
 std::uniform_real_distribution<> cost( - c , c );

 std::vector< std::vector< double > > scenarios( N );
 for( auto & sc : scenarios )
  for( char md : modes )
   switch( md ) {
    case 'w':
     for( auto i : soft )
      sc.push_back( sb.get_weights()[ i ] * mult( gen ) );
     break;
    case 'h':
     for( Index g = 0 ; g < groups.size() ; ++g )
      sc.push_back( off( gen ) ? 0 : 1 );
     break;
    default:
     for( Index i = k ; i < n ; ++i )
      sc.push_back( cost( gen ) );
    }

 // the file - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

 netCDF::NcFile f( output , netCDF::NcFile::replace );
 f.putAtt( "SMS++_file_type" , netCDF::NcInt() , 1 );
 put_tssb( f.addGroup( "Block_0" ) , sb , k , mappings , scenarios );

 std::cout << output << ": " << n << " variables, " << m << " clauses ("
           << soft.size() << " soft, " << groups.size()
           << " groups of hard ones), " << N << " scenarios (" << modes
           << "), " << k << " here-and-now variables" << std::endl;
 return( 0 );
 }

/*--------------------------------------------------------------------------*/
/*------------------ End File sat_stochastic_gen.cpp -----------------------*/
/*--------------------------------------------------------------------------*/
