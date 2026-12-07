# ----- Requirements -------------------------------------------------------- #
# If it's not being called by the umbrella, we need to
# look for the system-installed libraries.
if (NOT hasParent)
    # Blocks
    find_package(MultiStageStochasticBlock)
    find_package(TwoStageStochasticBlock)
    find_package(UCBlock)
    # Solvers
    find_package(LagrangianDualSolver)
    find_package(BundleSolver)
    find_package(MILPSolver)
    find_package(PlanningBlock)
endif ()

# Skip the suite if some module its labels declare is not in the build
smspp_require_labelled_modules()

# ----- Tests --------------------------------------------------------------- #
if (TARGET SMS++::MultiStageStochasticBlock)

    add_executable(MSSB_test test.cpp ../stochastic_test.cpp
                   ../common_utils.cpp)
    target_include_directories(MSSB_test PRIVATE ..)
    target_link_libraries(MSSB_test PRIVATE SMS++::MultiStageStochasticBlock)

    if (TARGET SMS++::TwoStageStochasticBlock)
        target_link_libraries(MSSB_test PRIVATE SMS++::TwoStageStochasticBlock)
    endif ()

    if (TARGET SMS++::UCBlock)
        target_link_libraries(MSSB_test PRIVATE SMS++::UCBlock)
    endif ()

    if (TARGET SMS++::LagrangianDualSolver)
        target_link_libraries(MSSB_test PRIVATE SMS++::LagrangianDualSolver)
    endif ()

    if (TARGET SMS++::BundleSolver)
        target_link_libraries(MSSB_test PRIVATE SMS++::BundleSolver)
    endif ()

    if (TARGET SMS++::MILPSolver)
        target_link_libraries(MSSB_test PRIVATE SMS++::MILPSolver)
    endif ()

    smspp_install(MSSB_test)

    # Add a test for each batch file (batch-ec for the two-stage MSSB
    # instances, batch-ec-3s for the three-stage ones, batch-pypsa for the
    # multi-stage counterpart of the PyPSA family, batch-man0euvre for the
    # trees of the cases of Man0euVRE)
    set(BATCH_DIR "${CMAKE_CURRENT_SOURCE_DIR}/batches")
    file(GLOB BATCH_FILES "${BATCH_DIR}/batch-ec*" "${BATCH_DIR}/batch-pypsa"
                          "${BATCH_DIR}/batch-man0euvre")
    foreach (BATCH_FILE ${BATCH_FILES})
        # Remove the source directory prefix to get the batch name
        string(REPLACE "${CMAKE_CURRENT_SOURCE_DIR}/" "" BATCH_NAME
               ${BATCH_FILE})
        add_test(NAME MSSB_test/${BATCH_NAME}
                 COMMAND ${SMSpp_BASH}
                         "${BATCH_FILE}" "$<TARGET_FILE:MSSB_test>"
                 WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
        # Re-use the same `uc_nc4_extracted` fixture set up by
        # tests/UCBlock/CMakeLists.txt: it builds the
        # extract_uc_nc4 target which produces the EC nc4 files used here.
        # CTest fixtures are global, so referencing it from a different
        # subdirectory just adds a dependency without redefining the test.
        set_tests_properties(MSSB_test/${BATCH_NAME}
                             PROPERTIES FIXTURES_REQUIRED uc_nc4_extracted)
        # the two largest cases of batch-man0euvre, in an archive of their
        # own [see the CMakeLists.txt of UCBlock], are a test apart,
        # labelled berlin alone [see below]
        if (BATCH_NAME MATCHES "batch-man0euvre")
            add_test(NAME MSSB_test/${BATCH_NAME}/berlin
                     COMMAND ${SMSpp_BASH}
                             "${BATCH_FILE}" "$<TARGET_FILE:MSSB_test>"
                     WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
            set_tests_properties(MSSB_test/${BATCH_NAME}/berlin PROPERTIES
                    FIXTURES_REQUIRED uc_man0euvre_extracted
                    ENVIRONMENT "MAN0EUVRE_DIR=../../UCBlock/data/man0euvre")
        endif ()
    endforeach ()

    # A stochastic planning task of three stages, written by the generator
    # of the suite TwoStageStochasticBlock, which is built where PlanningBlock
    # and the Solver are [see batches/batch-planning]: the tester links
    # PlanningBlock, which is not among the labels of this suite
    if (TARGET SMS++::PlanningBlock AND
        TARGET SMS++::TwoStageStochasticBlock AND
        TARGET SMS++::LagrangianDualSolver AND TARGET SMS++::BundleSolver AND
        TARGET SMS++::MILPSolver)
        target_link_libraries(MSSB_test PRIVATE SMS++::PlanningBlock)
        add_test(NAME MSSB_test/batches/batch-planning
                 COMMAND ${SMSpp_BASH}
                         ${CMAKE_CURRENT_SOURCE_DIR}/batches/batch-planning
                         $<TARGET_FILE:MSSB_test>
                         $<TARGET_FILE:planning_stochastic_gen>
                 WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
    endif ()
endif ()

# Tag this directory's tests with their per-module CI labels
# (the label map lives in cmake/TestLabels.cmake).
smspp_label_tests()

# the stochastic planning battery exercises PlanningBlock too: it runs in
# the CI of that module as well
if (TEST MSSB_test/batches/batch-planning)
    set_property(TEST MSSB_test/batches/batch-planning APPEND PROPERTY
                 LABELS PlanningBlock)
endif ()

# The cases of Man0euVRE presented in Berlin are run on demand (ctest -L
# berlin), neither by the CI nor by the nightly, which leave the label out
if (TEST MSSB_test/batches/batch-man0euvre/berlin)
    set_tests_properties(MSSB_test/batches/batch-man0euvre/berlin
                         PROPERTIES LABELS berlin)
endif ()

# --------------------------------------------------------------------------- #
