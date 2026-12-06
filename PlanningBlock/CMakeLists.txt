# --------------------------------------------------------------------------- #
#    CMake file for tests/PlanningBlock                                       #
#                                                                             #
#    The tester of PlanningBlock and its battery, which cross-checks a        #
#    :MILPSolver with a LagrangianDualSolver and with a                       #
#    BendersDecompositionSolver on the structures of the planning tasks of    #
#    the unit test of the module.                                             #
#                                                                             #
#                                Donato Meoli                                 #
#                         Dipartimento di Informatica                         #
#                             Universita' di Pisa                             #
# --------------------------------------------------------------------------- #

if (NOT hasParent)
    # Blocks
    find_package(PlanningBlock)
    # Solvers
    find_package(MILPSolver)
    find_package(LagrangianDualSolver)
    find_package(BendersDecompositionSolver)
    find_package(BundleSolver)
    find_package(MCFClassSolver)
endif ()

smspp_require_labelled_modules()

if (TARGET SMS++::PlanningBlock)

    add_executable(PlanningBlock_test test.cpp ../common_utils.cpp)
    target_include_directories(PlanningBlock_test PRIVATE ..)
    target_link_libraries(PlanningBlock_test
                          PRIVATE SMS++::PlanningBlock
                                  SMS++::MILPSolver
                                  SMS++::LagrangianDualSolver
                                  SMS++::BendersDecompositionSolver
                                  SMS++::BundleSolver
                                  SMS++::MCFClassSolver)

    smspp_install(PlanningBlock_test)

    add_batch_test(PlanningBlock_test batches/batch)

endif ()

smspp_label_tests()

# --------------------------------------------------------------------------- #
