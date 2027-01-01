# ----- Requirements -------------------------------------------------------- #
# If it's not being called by the umbrella, we need to
# look for the system-installed libraries.
if (NOT hasParent)
    # Blocks
    find_package(SMS++)
    # Solvers
    find_package(MILPSolver)
    find_package(BDMinQuadSolver)
endif ()

# Skip the suite if some module its labels declare is not in the build
smspp_require_labelled_modules()

# ----- Tests --------------------------------------------------------------- #
add_executable(MasterProblemBlock_test test.cpp ../../common_utils.cpp)
target_include_directories(MasterProblemBlock_test PRIVATE ../..)
target_link_libraries(MasterProblemBlock_test PRIVATE SMS++::SMS++
                      SMS++::MILPSolver)

# the Solver of the last entry of MPBSolvers.txt, which the tester leaves
# out when the build does not have it, as it does with each backend of
# MILPSolver that the build has not
if (TARGET SMS++::BDMinQuadSolver)
    target_link_libraries(MasterProblemBlock_test PRIVATE
                          SMS++::BDMinQuadSolver)
endif ()

smspp_install(MasterProblemBlock_test)

# batch is the battery of the CI on the Solver of MPBSolvers-ci.txt, and
# batch-qp that on all the backends of MPBSolvers.txt over a smaller sweep;
# batch-long, the sweep of batch over more seeds, rounds and sizes, the
# scales of t and the empty level sets, and batch-grid, the grid of the
# comparison of the Solver, are run by hand
add_test(NAME MasterProblemBlock_test/batch
         COMMAND ${SMSpp_BASH}
                 "${CMAKE_CURRENT_SOURCE_DIR}/batch"
                 "$<TARGET_FILE:MasterProblemBlock_test>"
                 MPBSolvers-ci.txt
         WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
add_test(NAME MasterProblemBlock_test/batch-qp
         COMMAND ${SMSpp_BASH}
                 "${CMAKE_CURRENT_SOURCE_DIR}/batch-qp"
                 "$<TARGET_FILE:MasterProblemBlock_test>"
         WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
add_test(NAME MasterProblemBlock_test/batch-bdmq
         COMMAND ${SMSpp_BASH}
                 "${CMAKE_CURRENT_SOURCE_DIR}/batch-bdmq"
                 "$<TARGET_FILE:MasterProblemBlock_test>"
         WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})

# Tag this directory's tests with their per-module CI labels
# (the label map lives in cmake/TestLabels.cmake).
smspp_label_tests()

# the batteries run BDMinQuadSolver too when the build has it, which the
# map of the directory does not declare since the suite does not need it
foreach (_batch MasterProblemBlock_test/batch MasterProblemBlock_test/batch-qp
                MasterProblemBlock_test/batch-bdmq)
    if ((TARGET SMS++::BDMinQuadSolver) AND (TEST ${_batch}))
        set_tests_properties(${_batch} PROPERTIES LABELS
            "${SMSPP_TEST_LABELS_MasterProblemBlock};BDMinQuadSolver")
    endif ()
endforeach ()

# --------------------------------------------------------------------------- #
