# ----- Requirements -------------------------------------------------------- #
# If it's not being called by the umbrella, we need to
# look for the system-installed libraries.
if (NOT hasParent)
    # Blocks
    find_package(SingleFlowDCRBlock)
    # Solvers
    find_package(MILPSolver)
    find_package(LagrangianDualSolver)
    find_package(BundleSolver)
    find_package(BranchAndXSolver)
endif ()

# Skip the suite if some module its labels declare is not in the build
smspp_require_labelled_modules()

# ----- Tests --------------------------------------------------------------- #
if (TARGET SMS++::SingleFlowDCRBlock)

    add_executable(SingleFlowDCRBlock_test test.cpp ../common_utils.cpp)
    target_include_directories(SingleFlowDCRBlock_test PRIVATE ..)
    target_link_libraries(SingleFlowDCRBlock_test
                          PRIVATE SMS++::SingleFlowDCRBlock)

    if (TARGET SMS++::MILPSolver)
        target_link_libraries(SingleFlowDCRBlock_test PRIVATE
                              SMS++::MILPSolver)
    endif ()

    # the BranchAndXSolver of batch-instances-bx, whose nodes are solved by
    # the SFDCRBRelaxationSolver: the battery is only there when the build
    # has the former and the SingleFlowDCRBlock in it has the latter
    set(DCR_HAS_BX FALSE)
    if (TARGET SMS++::BranchAndXSolver)
        target_link_libraries(SingleFlowDCRBlock_test
                              PRIVATE SMS++::BranchAndXSolver)
        get_target_property(DCR_INC SMS++::SingleFlowDCRBlock
                            INTERFACE_INCLUDE_DIRECTORIES)
        foreach (DIR ${DCR_INC})
            string(REGEX REPLACE "^\\$<BUILD_INTERFACE:(.*)>$" "\\1" DIR
                   "${DIR}")
            if (EXISTS "${DIR}/SFDCRBRelaxationSolver.h")
                set(DCR_HAS_BX TRUE)
            endif ()
        endforeach ()
    endif ()

    if(TARGET SMS++::BranchAndXSolver)
        add_executable(SingleFlowDCRBlock_rabax_replay rabax_replay.cpp)
        target_link_libraries(SingleFlowDCRBlock_rabax_replay PRIVATE
                             SMS++::SingleFlowDCRBlock SMS++::BranchAndXSolver)
    endif()

    smspp_install(SingleFlowDCRBlock_test)

    # the instances of SingleFlowDCRBlock, downloaded and extracted when the
    # tests that read them are run, not when they are built [see the
    # CMakeLists.txt of the module]; the lock is shared by the tests that build
    # a target of the data of the module, which under ctest -j would write the
    # same files at once
    add_test(NAME extract_dcr_nc4
             COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR}
                     --target extract_dcr_nc4)
    set_tests_properties(extract_dcr_nc4 PROPERTIES
                         FIXTURES_SETUP dcr_nc4_extracted
                         RESOURCE_LOCK dcr_data)

    # the battery that solves the SOCP formulation with CPLEX where Gurobi is
    # not stable is only there when CPLEX is [see socp-unstable.txt]
    list(APPEND CMAKE_MODULE_PATH ${SMSpp_CMAKE_DIR})
    find_package(CPLEX QUIET)

    # Add a test for each batch file
    file(GLOB BATCH_FILES "${CMAKE_CURRENT_SOURCE_DIR}/batches/*")
    foreach (BATCH_FILE ${BATCH_FILES})
        # Long manual campaigns are launched explicitly.
        if(BATCH_FILE MATCHES "/(batch-instances-rabax-overnight|batch-subsolver-gurobi-1t|batch-subsolver-rabax|batch-compare-new-sfdcr-gurobi|batch-rabax-only)$")
            continue()
        endif()
        # Remove the source directory prefix to get the batch name
        string(REPLACE "${CMAKE_CURRENT_SOURCE_DIR}/" "" BATCH_NAME
               ${BATCH_FILE})
        if (BATCH_NAME STREQUAL "batches/batch-instances-cplex"
                AND NOT (CPLEX_FOUND AND TARGET SMS++::MILPSolver))
            continue ()
        endif ()
        if (BATCH_NAME STREQUAL "batches/batch-instances-bx"
                AND NOT DCR_HAS_BX)
            continue ()
        endif ()
        add_test(NAME SingleFlowDCRBlock_test/${BATCH_NAME}
                 COMMAND ${SMSpp_BASH}
                         "${BATCH_FILE}"
                         "$<TARGET_FILE:SingleFlowDCRBlock_test>"
                 WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
        if (BATCH_NAME MATCHES "^batches/batch-instances")
            set_tests_properties(SingleFlowDCRBlock_test/${BATCH_NAME}
                                 PROPERTIES FIXTURES_REQUIRED
                                 dcr_nc4_extracted)
        endif ()
    endforeach ()

    # MultiFlowDCRBlock_test, whose batteries compare a :MILPSolver with the
    # LagrangianDualSolver, hence they are only there when the build has it,
    # the BundleSolver inside it included; all of them read the instances of
    # the module
    if (TARGET SMS++::LagrangianDualSolver AND TARGET SMS++::BundleSolver)
        add_executable(MultiFlowDCR_config_test test_multiflow_config.cpp)
        target_link_libraries(MultiFlowDCR_config_test PRIVATE
                              SMS++::LagrangianDualSolver SMS++::BundleSolver)
        add_test(NAME MultiFlowDCR_config_test COMMAND MultiFlowDCR_config_test)
        set_tests_properties(MultiFlowDCR_config_test PROPERTIES
                             WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/multiflow-rabax)
        add_executable(MultiFlowDCRBlock_test test_multiflow.cpp
                       ../common_utils.cpp)
        target_include_directories(MultiFlowDCRBlock_test PRIVATE ..)
        target_link_libraries(MultiFlowDCRBlock_test
                              PRIVATE SMS++::SingleFlowDCRBlock
                                      SMS++::LagrangianDualSolver
                                      SMS++::BundleSolver)
        if(TARGET SMS++::BranchAndXSolver)
            target_link_libraries(MultiFlowDCRBlock_test PRIVATE SMS++::BranchAndXSolver)
        endif()

        if (TARGET SMS++::MILPSolver)
            target_link_libraries(MultiFlowDCRBlock_test
                                  PRIVATE SMS++::MILPSolver)
        endif ()

        if(TARGET GRBMILPSolver)
            find_path(DCR_GRB_INCLUDE gurobi_c.h HINTS "$ENV{GUROBI_HOME}/include" /opt/gurobi/linux64/include REQUIRED)
            find_library(DCR_GRB_LIBRARY NAMES gurobi130 gurobi120 gurobi110 HINTS "$ENV{GUROBI_HOME}/lib" /opt/gurobi/linux64/lib REQUIRED)
            target_sources(MultiFlowDCRBlock_test PRIVATE compare/scaled_gurobi_solver.cpp)
            target_include_directories(MultiFlowDCRBlock_test PRIVATE "${DCR_GRB_INCLUDE}")
            target_link_libraries(MultiFlowDCRBlock_test PRIVATE "${DCR_GRB_LIBRARY}")
            add_dependencies(MultiFlowDCRBlock_test GRBMILPSolver)
            add_executable(MultiFlowDCR_numerical_validation_test test_numerical_validation.cpp)
            target_include_directories(MultiFlowDCR_numerical_validation_test PRIVATE "${DCR_GRB_INCLUDE}")
            target_link_libraries(MultiFlowDCR_numerical_validation_test PRIVATE SMS++::SingleFlowDCRBlock "${DCR_GRB_LIBRARY}")
            smspp_install(MultiFlowDCR_numerical_validation_test)
            add_test(NAME MultiFlowDCR_numerical_validation_test COMMAND MultiFlowDCR_numerical_validation_test
                     "${CMAKE_CURRENT_SOURCE_DIR}/../../SingleFlowDCRBlock/data/nc4/multi/topo/Garr201108_2.nc4")
            set_tests_properties(MultiFlowDCR_numerical_validation_test PROPERTIES LABELS "SingleFlowDCRBlock;MILPSolver")
        endif()
        smspp_install(MultiFlowDCRBlock_test)

        file(GLOB MULTI_BATCH_FILES
             "${CMAKE_CURRENT_SOURCE_DIR}/batches-multiflow/*")
        foreach (BATCH_FILE ${MULTI_BATCH_FILES})
            if(BATCH_FILE MATCHES "/batch-(rabax|compare)$")
                continue() # explicit manual campaign
            endif()
            string(REPLACE "${CMAKE_CURRENT_SOURCE_DIR}/" "" BATCH_NAME
                   ${BATCH_FILE})
            add_test(NAME MultiFlowDCRBlock_test/${BATCH_NAME}
                     COMMAND ${SMSpp_BASH}
                             "${BATCH_FILE}"
                             "$<TARGET_FILE:MultiFlowDCRBlock_test>"
                     WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
            set_tests_properties(MultiFlowDCRBlock_test/${BATCH_NAME}
                                 PROPERTIES FIXTURES_REQUIRED
                                 dcr_nc4_extracted)
        endforeach ()
    endif ()
endif ()

# Tag this directory's tests with their per-module CI labels
# (the label map lives in cmake/TestLabels.cmake).
smspp_label_tests()

# --------------------------------------------------------------------------- #
