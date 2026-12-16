#include "LagrangianDualRelaxationSolver.h"
#include "BlockSolverConfig.h"

#include <iostream>
#include <memory>
#include <stdexcept>
#include <filesystem>
#include <string>
#include <vector>

using namespace SMSpp_di_unipi_it;

int main()
{
 std::unique_ptr< Configuration > cfg( Configuration::deserialize( "LDRS.txt" ) );
 auto cc = dynamic_cast< ComputeConfig * >( cfg.get() );
 if( ! cc ) throw( std::runtime_error( "invalid LDRS ComputeConfig" ) );
 LagrangianDualRelaxationSolver solver;
 solver.set_ComputeConfig( cc );
 const auto & recovery_file = solver.get_str_par( solver.strRecoveryBSC );
 if( recovery_file.empty() )
  throw( std::runtime_error( "MFDCR must configure DCRPolishSolver recovery" ) );
 std::unique_ptr< Configuration > recovery_cfg(
  Configuration::deserialize( recovery_file ) );
 auto recovery = dynamic_cast< BlockSolverConfig * >( recovery_cfg.get() );
 if( ! recovery || recovery->get_SolverNames() !=
     std::vector< std::string >{ "DCRPolishSolver" } )
  throw( std::runtime_error( "MFDCR recovery must contain only DCRPolishSolver" ) );
 if( solver.get_str_par( solver.str_LagBF_BSCfg ) != "FlowBSC.txt" )
  throw( std::runtime_error( "MFDCR flow oracles must use FlowBSC.txt" ) );
 solver.set_par( Solver::strLogFileName , std::string("pph-config-test.log") );
 if( solver.get_str_par( Solver::strLogFileName ) != "pph-config-test.log" ||
     !std::filesystem::exists("pph-config-test.log") )
  throw( std::runtime_error( "LDRS did not retain its own log filename" ) );
 solver.set_par( Solver::strLogFileName , std::string() );
 if( !solver.get_str_par(Solver::strLogFileName).empty() )
  throw( std::runtime_error( "LDRS did not clear its log filename" ) );
 std::filesystem::remove("pph-config-test.log");
 std::cout << "LDRS configuration: DCRPolishSolver-only recovery, RaBAX flow BSC selected\n";
}
