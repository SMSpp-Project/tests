# --------------------------------------------------------------------------- #
#    CMake file for tests/CSPBlock                                            #
# --------------------------------------------------------------------------- #

# ----- Requirements -------------------------------------------------------- #
# If it's not being called by the umbrella, we need to
# look for the system-installed libraries.
if (NOT hasParent)
    # Blocks
    find_package(CSPBlock)
    # Solvers
    find_package(LagrangianDualSolver)
    find_package(BundleSolver)
    find_package(BDMinQuadSolver)
    find_package(BranchAndXSolver)
endif ()

# Skip the suite if some module its labels declare is not in the build
smspp_require_labelled_modules()

# ----- Tests --------------------------------------------------------------- #
if (TARGET SMS++::CSPBlock)

    add_executable(CSPBlock_test test.cpp ../common_utils.cpp)
    target_include_directories(CSPBlock_test PRIVATE ..)
    target_link_libraries(CSPBlock_test PRIVATE SMS++::CSPBlock)
    # the Lagrangian decomposition of a CSPBlock with a structure, whose
    # master problem BDMinQuadSolver solves [see batch-structure]
    set(_ld FALSE)
    if (TARGET SMS++::LagrangianDualSolver AND TARGET SMS++::BundleSolver
        AND TARGET SMS++::BDMinQuadSolver)
        set(_ld TRUE)
        target_link_libraries(CSPBlock_test PRIVATE
                              SMS++::LagrangianDualSolver SMS++::BundleSolver
                              SMS++::BDMinQuadSolver)
        # the branch-and-bound on the decomposition, whose rows the tester
        # leaves out if it is not built
        if (TARGET SMS++::BranchAndXSolver)
            target_link_libraries(CSPBlock_test PRIVATE
                                  SMS++::BranchAndXSolver)
        endif ()
    endif ()

    smspp_install(CSPBlock_test)

    # the Solver of BSPar.txt run the MiniZinc driver, without which there is
    # no backend to compare
    find_program(MINIZINC minizinc)
    if (MINIZINC)
        # the instances of CSPBlock, downloaded and extracted when the tests
        # that read them are run, not when they are built [see the
        # CMakeLists.txt of the module]; the lock is shared by the tests that
        # build a target of the data of the module, which under ctest -j
        # would write the same files at once
        add_test(NAME extract_csp_fzn
                 COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR}
                         --target extract_csp_fzn)
        set_tests_properties(extract_csp_fzn PROPERTIES
                             FIXTURES_SETUP csp_fzn_extracted
                             RESOURCE_LOCK csp_data)

        # one test per family of instances, so that each stays within the
        # time limit of a test of the CI
        foreach (family rcpsp colouring golomb qcp)
            set(name CSPBlock_test/batches/batch-${family})
            add_test(NAME ${name}
                     COMMAND ${SMSpp_BASH}
                         "${CMAKE_CURRENT_SOURCE_DIR}/batches/batch"
                         "$<TARGET_FILE:CSPBlock_test>"
                         BSPar.txt "" ${family}
                     WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
            set_tests_properties(${name} PROPERTIES
                                 FIXTURES_REQUIRED csp_fzn_extracted)
        endforeach ()

        # the crosswords of the generator of CSPBlock, when it is a target of
        # this build, otherwise the one installed, with the Lagrangian
        # decomposition over their crossings
        if (_ld)
            set(_cwgen smspp_cwgen)
            if (TARGET cwgen)
                set(_cwgen "$<TARGET_FILE:cwgen>")
            endif ()
            add_test(NAME CSPBlock_test/batches/batch-structure
                     COMMAND ${SMSpp_BASH}
                         "${CMAKE_CURRENT_SOURCE_DIR}/batches/batch-structure"
                         "$<TARGET_FILE:CSPBlock_test>"
                         BSPar-LD.txt "" ${_cwgen}
                     WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
        endif ()

        # the tool of CSPBlock on its example, read from FlatZinc with its
        # search and solved with the configuration installed with the tool
        if (TARGET cspblock_solver)
            get_target_property(tool cspblock_solver SOURCE_DIR)
            add_test(NAME CSPBlock_test/cspblock_solver
                     COMMAND cspblock_solver -c ${tool}/config/
                             ${tool}/examples/australia.fzn)
            set_tests_properties(CSPBlock_test/cspblock_solver PROPERTIES
                                 PASS_REGULAR_EXPRESSION "\\(Success\\)")
        endif ()
    else ()
        message(STATUS "Skipping the batteries of tests/CSPBlock: minizinc "
                       "not on the PATH")
    endif ()

endif ()

# Tag this directory's tests with their per-module CI labels
# (the label map lives in cmake/TestLabels.cmake).
smspp_label_tests()

# the battery of the structure exercises the Lagrangian dual as well, and the
# master problem of its bundle
set(_batch CSPBlock_test/batches/batch-structure)
if (TEST ${_batch})
    set(_labels ${SMSPP_TEST_LABELS_CSPBlock} LagrangianDualSolver
                BundleSolver BDMinQuadSolver)
    if (TARGET SMS++::BranchAndXSolver)
        list(APPEND _labels BranchAndXSolver)
    endif ()
    set_tests_properties(${_batch} PROPERTIES LABELS "${_labels}")
endif ()

# --------------------------------------------------------------------------- #
