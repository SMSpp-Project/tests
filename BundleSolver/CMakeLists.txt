# ----- Requirements -------------------------------------------------------- #
# If it's not being called by the umbrella, we need to
# look for the system-installed libraries.
if (NOT hasParent)
    # Blocks
    find_package(SMS++)
    # Solvers
    find_package(BundleSolver)
    find_package(BDMinQuadSolver)
    find_package(MILPSolver)
endif ()

# Skip the suite if some module its labels declare is not in the build
smspp_require_labelled_modules()

# ----- Tests --------------------------------------------------------------- #
# bit 2 of intFrcLstSS: the centre computed at the beginning of compute()
add_executable(center_reeval_test test_center_reeval.cpp)
target_link_libraries(center_reeval_test PRIVATE SMS++::SMS++
                      SMS++::BundleSolver SMS++::BDMinQuadSolver)
smspp_install(center_reeval_test)
add_test(NAME center_reeval_test
         COMMAND center_reeval_test
         WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})

# bit 0 of intFrcLstSS after a kCutOff at the centre
add_executable(cutoff_frc_test test_cutoff_frc.cpp)
target_link_libraries(cutoff_frc_test PRIVATE SMS++::SMS++
                      SMS++::BundleSolver SMS++::BDMinQuadSolver)
smspp_install(cutoff_frc_test)
add_test(NAME cutoff_frc_test
         COMMAND cutoff_frc_test
         WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})

# dblCutOffGap, the margin of a cutoff reached by the stability centre
add_executable(cutoff_gap_test test_cutoff_gap.cpp)
target_link_libraries(cutoff_gap_test PRIVATE SMS++::SMS++
                      SMS++::BundleSolver SMS++::BDMinQuadSolver)
smspp_install(cutoff_gap_test)
add_test(NAME cutoff_gap_test
         COMMAND cutoff_gap_test
         WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})

# bit 2 of intFrcLstSS with bit 3 of intRstAlg, on a LagBFunction whose
# inner Block is solved by HiGHSMILPSolver: the tester returns 77 when the
# build has no HiGHS
if (TARGET SMS++::MILPSolver)
    add_executable(center_reeval_shf_test test_center_reeval_shf.cpp)
    target_link_libraries(center_reeval_shf_test PRIVATE SMS++::SMS++
                          SMS++::BundleSolver SMS++::BDMinQuadSolver
                          SMS++::MILPSolver)
    smspp_install(center_reeval_shf_test)
    add_test(NAME center_reeval_shf_test
             COMMAND center_reeval_shf_test
             WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
    set_tests_properties(center_reeval_shf_test PROPERTIES
                         SKIP_RETURN_CODE 77)
endif ()

# Tag this directory's tests with their per-module CI labels
# (the label map lives in cmake/TestLabels.cmake).
smspp_label_tests()

# the tester that asks for MILPSolver too
if (TEST center_reeval_shf_test)
    set_tests_properties(center_reeval_shf_test PROPERTIES LABELS
        "${SMSPP_TEST_LABELS_BundleSolver};MILPSolver")
endif ()

# --------------------------------------------------------------------------- #
