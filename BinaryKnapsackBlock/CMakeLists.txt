# ----- Requirements -------------------------------------------------------- #
# If it's not being called by the umbrella, we need to
# look for the system-installed libraries.
if (NOT hasParent)
    # Blocks
    find_package(BinaryKnapsackBlock)
    # Solvers
    find_package(MILPSolver)
    find_package(FrankWolfeSolver)
endif ()

# Skip the suite if some module its labels declare is not in the build
smspp_require_labelled_modules()

# ----- Tests --------------------------------------------------------------- #
if (TARGET SMS++::BinaryKnapsackBlock)

    add_executable(BinaryKnapsackBlock_test test.cpp ../common_utils.cpp)
    target_include_directories(BinaryKnapsackBlock_test PRIVATE ..)
    target_link_libraries(BinaryKnapsackBlock_test PRIVATE
                          SMS++::BinaryKnapsackBlock)

    if (TARGET SMS++::MILPSolver)
        target_link_libraries(BinaryKnapsackBlock_test PRIVATE
                              SMS++::MILPSolver)
    endif ()

    # the trees of its BranchAndXSolver are reported by -K
    if (TARGET SMS++::BranchAndXSolver)
        target_link_libraries(BinaryKnapsackBlock_test PRIVATE
                              SMS++::BranchAndXSolver)
        target_compile_definitions(BinaryKnapsackBlock_test PRIVATE
                                   HAVE_BranchAndXSolver)
    endif ()

    smspp_install(BinaryKnapsackBlock_test)

    # The Frank-Wolfe decomposition of a father Block whose leaves are the
    # BinaryKnapsackBlock of this suite, each with its DPBinaryKnapsackSolver
    # as the Linear Minimization Oracle: the dynamic programme minimizes over
    # the knapsack whatever linear objective the decomposition writes into it,
    # which is exactly what an oracle is asked for. The tester is the generic
    # one (../fw_test.cpp), the same the suites of MCFBlock and of UCBlock
    # build on their own Block, and its configurations are the `Father*` ones
    # of the suite. The runs are in batches/batch-pisinger, on the netCDF
    # instances that BinaryKnapsackBlock/tools/batch writes out of the same
    # curated archive the rest of that battery reads.
    if (TARGET SMS++::FrankWolfeSolver)

        add_executable(BinaryKnapsackBlock_FW_test
                       ../fw_test.cpp ../common_utils.cpp)
        target_include_directories(BinaryKnapsackBlock_FW_test PRIVATE ..)
        target_link_libraries(BinaryKnapsackBlock_FW_test PRIVATE
                              SMS++::FrankWolfeSolver
                              SMS++::BinaryKnapsackBlock)

        if (TARGET SMS++::MILPSolver)
            target_link_libraries(BinaryKnapsackBlock_FW_test PRIVATE
                                  SMS++::MILPSolver)
        endif ()

        smspp_install(BinaryKnapsackBlock_FW_test)

        # the netCDF instances bk2nc4 writes out of those of data/txt, when the
        # tests that read them are run [see the CMakeLists.txt of
        # BinaryKnapsackBlock]; the lock is that of the data of the module
        add_test(NAME run_bk2nc4
                 COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR}
                         --target run_bk2nc4)
        set_tests_properties(run_bk2nc4 PROPERTIES
                             FIXTURES_SETUP bk2nc4_generated
                             RESOURCE_LOCK bk_data)

    endif ()

    # Formulation cross-checks on randomly generated instances: a single
    # cross-check batch attaches ALL the mathematically equivalent solvers at
    # once and checks they agree (see SolveAll() in test.cpp). batch covers the
    # pure-binary case (every exact solver + the BranchAndXSolver in each
    # exploration mode), batch-mixed the mixed-binary one (the DP/MILP solvers
    # that handle continuous variables). These have no external optimum: they
    # cross-check the solvers against one another over a broad random sweep.
    # The validation against the PUBLISHED Pisinger optima is batch-pisinger.
    # batch-negative is the same cross-check on the two regimes the sweep of
    # batch does not reach: mostly negative weights and profits, and small
    # instances re-solved many times.
    # batch-reopt-switch is the cross-check of the BranchAndXSolver that keep
    # their tree, switched between intReoptimize 1 and 2 at each re-solve,
    # batch-reopt-restrict that of BSPar-reopt.txt under changes that never
    # enlarge the feasible region (sense, profits, fixings).
    foreach (BATCH_NAME batch batch-mixed batch-negative batch-reopt-switch
                        batch-reopt-restrict)
        add_test(NAME BinaryKnapsackBlock_test/${BATCH_NAME}
                 COMMAND ${SMSpp_BASH}
                     "${CMAKE_CURRENT_SOURCE_DIR}/batches/${BATCH_NAME}"
                     "$<TARGET_FILE:BinaryKnapsackBlock_test>"
                 WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
    endforeach ()

    # The same sweep of batch on the lineup of BSPar-reopt.txt, whose
    # Solver re-solve each instance with all their reoptimization (the
    # BranchAndXSolver keeping its tree, the CoreDPBinaryKnapsackSolver with
    # intReopt 5, also with 4 solutions); it takes a few seconds.
    add_test(NAME BinaryKnapsackBlock_test/batch-reopt
             COMMAND ${SMSpp_BASH}
                 "${CMAKE_CURRENT_SOURCE_DIR}/batches/batch"
                 "$<TARGET_FILE:BinaryKnapsackBlock_test>" BSPar-reopt.txt
             WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})

    # A regression of the core enumeration of the CoreDPBinaryKnapsackSolver
    # warm started on a value off the grid of the profits of its core [see
    # BSPar-grid.txt].
    add_test(NAME BinaryKnapsackBlock_test/grid
             COMMAND BinaryKnapsackBlock_test -S BSPar-grid.txt -K 30,1
                     -C knapPI_grid.csv
             WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})

    # ----- Curated Pisinger knapsack validation (batches/batch-pisinger) --- #
    # batch-pisinger drives BinaryKnapsackBlock_test over the curated .csv
    # (which carry, per instance, the published optimum z): the test loads
    # every instance of a class and attaches ALL the equivalent solvers at once
    # (the exact MILP / DP / core DP / BranchAndXSolver, with the greedy
    # relaxation bracketing), so a single in-process pass checks them against
    # one another (solver-vs-solver) AND against z (solver-vs-reference). The
    # curated data is downloaded and extracted by the extract_bk_txt fixture.
    # the instances of BinaryKnapsackBlock, downloaded and extracted when the
    # tests that read them are run, not when they are built [see the
    # CMakeLists.txt of the module]; the lock is shared by the tests that build
    # a target of the data of the module, which under ctest -j would write the
    # same files at once
    add_test(NAME extract_bk_txt
             COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR}
                     --target extract_bk_txt)
    set_tests_properties(extract_bk_txt PROPERTIES
                         FIXTURES_SETUP bk_txt_extracted
                         RESOURCE_LOCK bk_data)

    # the battery is given the Frank-Wolfe tester as well, when it is in the
    # build, as its fifth argument: the same knapsacks are then also solved by
    # the decomposition of a father of K copies of them
    set(_bk_fw "")
    if (TARGET BinaryKnapsackBlock_FW_test)
        set(_bk_fw "$<TARGET_FILE:BinaryKnapsackBlock_FW_test>")
    endif ()

    add_test(NAME BinaryKnapsackBlock_test/batch-pisinger
             COMMAND ${SMSpp_BASH}
                     "${CMAKE_CURRENT_SOURCE_DIR}/batches/batch-pisinger"
                     "$<TARGET_FILE:BinaryKnapsackBlock_test>"
                     "" "" "" ${_bk_fw}
             WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
    # the cross-check requires the curated data (the raw .csv), and the
    # decomposition the netCDF instances written out of it
    if (TARGET BinaryKnapsackBlock_FW_test)
        set_tests_properties(BinaryKnapsackBlock_test/batch-pisinger
                             PROPERTIES FIXTURES_REQUIRED
                             "bk_txt_extracted;bk2nc4_generated")
    else ()
        set_tests_properties(BinaryKnapsackBlock_test/batch-pisinger
                             PROPERTIES FIXTURES_REQUIRED bk_txt_extracted)
    endif ()

    # ----- Jooken hard-instance validation (batches/batch-jooken) ---------- #
    # Same architecture as batch-pisinger, on the Jooken-Leyman-De Causmaecker
    # hard 0-1 knapsack instances (curated into data/jooken by the
    # fetch_jooken_data fixture, each .csv carrying the published optimum z).
    # These instances are designed to defeat branch-and-bound, so the toughest
    # exact solvers we have (core DP, CPLEX, the BranchAndXSolver) are run one
    # per process under a time / memory cap: the batch is GREEN unless a solver
    # FINISHES with the wrong optimum; a TIMEOUT or OOM on these hard instances
    # is expected and tolerated. The ctest run is bounded to the tractable
    # (1e6-capacity) bucket with a short per-run limit; larger buckets are for
    # the offline benchmark.
    add_test(NAME fetch_jooken_data
             COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR}
                     --target fetch_jooken_data)
    set_tests_properties(fetch_jooken_data
                         PROPERTIES FIXTURES_SETUP jooken_data_ready)

    add_test(NAME BinaryKnapsackBlock_test/batch-jooken
             COMMAND ${SMSpp_BASH}
                     "${CMAKE_CURRENT_SOURCE_DIR}/batches/batch-jooken"
                     "$<TARGET_FILE:BinaryKnapsackBlock_test>"
                     20 8388608 1000000
             WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
    # the cross-check requires the curated Jooken data
    set_tests_properties(BinaryKnapsackBlock_test/batch-jooken
                         PROPERTIES FIXTURES_REQUIRED jooken_data_ready)
endif ()

# Tag this directory's tests with their per-module CI labels
# (the label map lives in cmake/TestLabels.cmake).
smspp_label_tests()

# One battery runs a module more than the rest of the suite declares, and the
# suite is not skipped when that module is out of the build, so it is labelled
# with it here rather than in the map of the directory.
if (TARGET SMS++::FrankWolfeSolver)
    set_tests_properties(BinaryKnapsackBlock_test/batch-pisinger PROPERTIES
        LABELS "${SMSPP_TEST_LABELS_BinaryKnapsackBlock};FrankWolfeSolver")
endif ()

# --------------------------------------------------------------------------- #
