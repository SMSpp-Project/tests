# --------------------------------------------------------------------------- #
#    CMake file for tests/PlanningBlock                                       #
#                                                                             #
#    The tester of PlanningBlock and its battery, which cross-checks a        #
#    :MILPSolver with a LagrangianDualSolver and with a                       #
#    BendersDecompositionSolver on the structures of the planning tasks of    #
#    the unit test of the module, and SDDP on the same tasks split into       #
#    stages.                                                                  #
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
    find_package(BranchAndXSolver)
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

    # the BranchAndXSolver of BSPar-PSS.txt, which the tester leaves out of
    # the cross-check when the build does not have it
    if (TARGET SMS++::BranchAndXSolver)
        target_link_libraries(PlanningBlock_test
                              PRIVATE SMS++::BranchAndXSolver)
    endif ()

    smspp_install(PlanningBlock_test)

    add_batch_test(PlanningBlock_test batches/batch)

    # the writer of the SDDPBlock of a multistage planning task, and SDDP on
    # it by sddp_solver [see batches/batch-sddp]
    add_executable(planning_sddp_gen planning_sddp_gen.cpp)
    target_link_libraries(planning_sddp_gen PRIVATE SMS++::PlanningBlock)
    if (TARGET sddp_solver)
        add_test(NAME planning_sddp_gen/batches/batch-sddp
                 COMMAND ${SMSpp_BASH}
                         ${CMAKE_CURRENT_SOURCE_DIR}/batches/batch-sddp
                         $<TARGET_FILE:planning_sddp_gen>
                         $<TARGET_FILE:sddp_solver>)
    endif ()

endif ()

smspp_label_tests()

# --------------------------------------------------------------------------- #
