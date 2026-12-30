# ----- Requirements -------------------------------------------------------- #
# If it's not being called by the umbrella, we need to
# look for the system-installed libraries.
if (NOT hasParent)
    # Blocks
    find_package(UCBlock)
    # Solvers
    find_package(LagrangianDualSolver)
    find_package(BundleSolver)
    find_package(MILPSolver)
    find_package(FrankWolfeSolver)
    find_package(BranchAndXSolver)
endif ()

# Skip the suite if some module its labels declare is not in the build
smspp_require_labelled_modules()

# ----- Tests --------------------------------------------------------------- #
if (TARGET SMS++::UCBlock)

    # the tester, compiled once and linked twice [see UCBlock_ML_test below]
    add_library(UCBlock_test_objs OBJECT test.cpp ../common_utils.cpp)
    target_include_directories(UCBlock_test_objs PRIVATE ..)
    target_link_libraries(UCBlock_test_objs PUBLIC SMS++::UCBlock)

    if (TARGET SMS++::LagrangianDualSolver)
        target_link_libraries(UCBlock_test_objs PUBLIC
                              SMS++::LagrangianDualSolver)
    endif ()

    if (TARGET SMS++::BundleSolver)
        target_link_libraries(UCBlock_test_objs PUBLIC SMS++::BundleSolver)
    endif ()

    if (TARGET SMS++::MILPSolver)
        target_link_libraries(UCBlock_test_objs PUBLIC SMS++::MILPSolver)
    endif ()

    # the Branch-and-X of BSPar-BX.txt and BSPar-DP-BX.txt, whose relaxation
    # is the LagrangianDualRelaxationSolver
    if (TARGET SMS++::BranchAndXSolver)
        target_link_libraries(UCBlock_test_objs PUBLIC
                              SMS++::BranchAndXSolver)
    endif ()

    add_executable(UCBlock_test)
    target_link_libraries(UCBlock_test PRIVATE UCBlock_test_objs)
    smspp_install(UCBlock_test)

    # the 5th Solver of BSPar-DP-BX.txt asks for the
    # LagrangianDualRelaxationSolverML by name, and the class is in the
    # library of its own that only a build with Torch has; loading Torch
    # costs more than many of the instances, so only this tester has it, and
    # a battery runs it if its DEFAULT_EXE names it
    if (TARGET SMS++::LagrangianDualSolverML)
        add_executable(UCBlock_ML_test)
        target_link_libraries(UCBlock_ML_test PRIVATE UCBlock_test_objs
                              SMS++::LagrangianDualSolverML)
        smspp_install(UCBlock_ML_test)
    endif ()

    # the pollutant budget constraints, on instances the tester writes itself;
    # it is run here for the ComputeConfig of the LagrangianDualSolver it
    # attaches to one of them, which is that of the batches
    if (TARGET SMS++::MILPSolver)
        add_test(NAME UCBlock_test/pollutant
                 COMMAND UCBlock_test --pollutant
                 WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
        # the setters of the data of ThermalUnitBlock, in every formulation,
        # against the changed instance written and read again
        add_test(NAME UCBlock_test/thermal
                 COMMAND UCBlock_test --thermal
                 WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
    endif ()

    # the scale factor of a unit, on instances the tester writes itself; the
    # model is checked with no Solver at all, the optimum and the DP Solvers
    # only when a :MILPSolver is in the build
    add_test(NAME UCBlock_test/scale
             COMMAND UCBlock_test --scale
             WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})

    # the instances of UCBlock, one archive each, downloaded and extracted
    # when the tests that read them are run, not when they are built [see the
    # CMakeLists.txt of the module]; the lock is shared by the tests that build
    # a target of the data of the module, which under ctest -j would write the
    # same files at once. The archive man0euvre is read only by the tests
    # labelled berlin [see tests/TwoStageStochasticBlock], and so is its test
    foreach (fmt nc4 man0euvre)
        add_test(NAME extract_uc_${fmt}
                 COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR}
                         --target extract_uc_${fmt})
        set_tests_properties(extract_uc_${fmt} PROPERTIES
                             FIXTURES_SETUP uc_${fmt}_extracted
                             RESOURCE_LOCK uc_data)
    endforeach ()

    # Register every batch: each one covers a family of instances (academic,
    # plan4res, energy community, PyPSA, AC OPF) and cross-checks all the
    # Solver its BlockSolverConfig attaches, so they are independent and can be
    # run, selected and timed one by one.
    file(GLOB BATCH_FILES "${CMAKE_CURRENT_SOURCE_DIR}/batches/*")
    foreach (BATCH_FILE ${BATCH_FILES})
        # Remove the source directory prefix to get the batch name
        string(REPLACE "${CMAKE_CURRENT_SOURCE_DIR}/" "" BATCH_NAME
               ${BATCH_FILE})
        # the tester the battery names, if this build has it
        set(BATCH_EXE UCBlock_test)
        file(STRINGS ${BATCH_FILE} BATCH_DEFAULT_EXE
             REGEX "^DEFAULT_EXE=./UCBlock_ML_test")
        if (BATCH_DEFAULT_EXE AND TARGET UCBlock_ML_test)
            set(BATCH_EXE UCBlock_ML_test)
        endif ()
        add_test(NAME UCBlock_test/${BATCH_NAME}
                 COMMAND ${SMSpp_BASH}
                         "${BATCH_FILE}" "$<TARGET_FILE:${BATCH_EXE}>"
                 WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
        # Make each batch test require the uc_nc4_extracted fixture
        set_tests_properties(UCBlock_test/${BATCH_NAME}
                             PROPERTIES FIXTURES_REQUIRED uc_nc4_extracted)
    endforeach ()
    # out of CI batch-acad-s runs the BranchAndXSolver on all its 15
    # instances, each one stopped by its own time limits after some minutes,
    # and on a loaded machine the battery takes more than an hour, longer
    # than the default of ctest; in CI it runs on fewer of them, in the hour
    # a test is given there [see the battery]
    if (NOT DEFINED ENV{CI})
        set_tests_properties(UCBlock_test/batches/batch-acad-s
                             PROPERTIES TIMEOUT 7200)
    endif ()

    # The Frank-Wolfe decomposition of a father Block whose leaves are the
    # ThermalUnitBlock of this suite, each with its ThermalUnitDPSolver as the
    # Linear Minimization Oracle: since the dynamic programme plus the
    # Perspective Cuts characterize the convex hull of the integer solutions
    # of a unit, the Dantzig-Wolfe value Frank-Wolfe computes must be the
    # perspective bound a monolithic :MILPSolver gives, which is what the
    # batteries of the single units check on a few of them. The tester is the
    # generic one (../fw_test.cpp), the same the MCFBlock suite builds on its
    # own Block, and its configurations are the `Father*` ones of the suite.
    if (TARGET SMS++::FrankWolfeSolver)
        add_executable(UCBlock_FW_test ../fw_test.cpp ../common_utils.cpp)
        target_include_directories(UCBlock_FW_test PRIVATE ..)
        target_link_libraries(UCBlock_FW_test PRIVATE
                              SMS++::FrankWolfeSolver SMS++::UCBlock)

        if (TARGET SMS++::MILPSolver)
            target_link_libraries(UCBlock_FW_test PRIVATE SMS++::MILPSolver)
        endif ()

        smspp_install(UCBlock_FW_test)
    endif ()

    # The specialised dynamic programming solvers of a UnitBlock against a
    # :MILPSolver on the same unit: it reads the instances of this suite and
    # compares the solvers of this module's Block, hence it is one of the
    # tests of UCBlock and not a suite of its own. Its batteries live apart,
    # in batches-tub, because they walk the units alone rather than a whole
    # unit commitment.
    add_executable(TUDPS_test test_tudps.cpp BlockCopySolver.cpp
                   ../common_utils.cpp)
    target_include_directories(TUDPS_test PRIVATE ..)
    target_link_libraries(TUDPS_test PRIVATE SMS++::UCBlock)

    if (TARGET SMS++::MILPSolver)
        target_link_libraries(TUDPS_test PRIVATE SMS++::MILPSolver)
    endif ()

    smspp_install(TUDPS_test)

    # Each battery of batches-tub walks a family of the units alone, thermal,
    # nuclear, conversion or battery, and runs it with every Solver that
    # applies to it: the dynamic programme against the :MILPSolver with this
    # tester, and, where the family is one Frank-Wolfe can be posed on, the
    # decomposition of a father of K copies of the unit with the tester above,
    # which is why each of them is given both.
    file(GLOB TUB_BATCH_FILES "${CMAKE_CURRENT_SOURCE_DIR}/batches-tub/*")
    # run-validation is the run of the TUDPS paper, launched by hand: it only
    # re-runs five of the batteries above, which are tests of their own
    list(FILTER TUB_BATCH_FILES EXCLUDE REGEX "/run-validation$")
    foreach (BATCH_FILE ${TUB_BATCH_FILES})
        string(REPLACE "${CMAKE_CURRENT_SOURCE_DIR}/" "" BATCH_NAME
               ${BATCH_FILE})
        add_batch_test(TUDPS_test ${BATCH_NAME} UCBlock_FW_test)
        set_tests_properties(TUDPS_test/${BATCH_NAME}
                             PROPERTIES FIXTURES_REQUIRED uc_nc4_extracted)
    endforeach ()

endif ()

# The scenario generator of this Block and the battery that reduces what it
# writes: the reduction is asked of ScenarioReductionSolver, but what it is
# asked of is the unit commitment instances, hence it belongs to this suite.
# The generator reads a UCBlock instance, perturbs the demand and the
# generation of its intermittent units, and writes both the scenario set and
# the TwoStageStochasticBlock the battery then reduces and solves with the
# generic tester of the scenario reduction, which lives in
# tests/TwoStageStochasticBlock since the Block it reads is a
# TwoStageStochasticBlock; the battery is therefore run with the two of them
# and not with the tester of this suite.
if (TARGET SMS++::UCBlock AND TARGET SMS++::StochasticBlock)

    add_executable(UCScenarioGenerator
                   UCScenarioGenerator.cpp ../common_utils.cpp)
    target_include_directories(UCScenarioGenerator PRIVATE ..)
    target_link_libraries(UCScenarioGenerator PRIVATE
                          SMS++::UCBlock
                          SMS++::StochasticBlock)

    if (TARGET SMS++::MILPSolver)
        target_link_libraries(UCScenarioGenerator PRIVATE SMS++::MILPSolver)
    endif ()

    smspp_install(UCScenarioGenerator)

    if (TARGET TSSB_scenred_test)
        add_batch_test(UCScenarioGenerator batches-scenred/batch
                       TSSB_scenred_test)
        set_tests_properties(UCScenarioGenerator/batches-scenred/batch
                             PROPERTIES FIXTURES_REQUIRED uc_nc4_extracted)
    endif ()
endif ()

    # The benchmark of the machine-learning driven bundle on the instances of
    # this Block: the harness is the generic one (../ml_bench.cpp), which
    # reads whichever instance it is given, here the netCDF ones of this
    # module. It is built only where BundleSolverML is, i.e., where
    # BundleSolver has found Torch, which the library brings along, and it is
    # no test: it trains a network and measures, hence it is run by hand.
    if (TARGET SMS++::BundleSolverML)

        add_executable(UCBlock_ML_bench ../ml_bench.cpp)
        target_include_directories(UCBlock_ML_bench PRIVATE ..)
        target_link_libraries(UCBlock_ML_bench PRIVATE
                              SMS++::BundleSolverML
                              SMS++::BundleSolver
                              SMS++::LagrangianDualSolver
                              SMS++::UCBlock)
        target_compile_features(UCBlock_ML_bench PUBLIC cxx_std_20)

        # the DLLs of Torch, where it has any, have to sit next to the
        # executable, and its targets do not name them: they are in lib/
        # of the prefix whose share/cmake/Torch BundleSolverML found
        get_filename_component(TORCH_PREFIX "${Torch_DIR}/../../.."
                               ABSOLUTE)
        file(GLOB TORCH_DLLS "${TORCH_PREFIX}/lib/*.dll")
        if (TORCH_DLLS)
            add_custom_command(TARGET UCBlock_ML_bench POST_BUILD
                               COMMAND ${CMAKE_COMMAND} -E copy_if_different
                                       ${TORCH_DLLS}
                                       $<TARGET_FILE_DIR:UCBlock_ML_bench>
                               COMMENT "Copying Torch DLLs next to it")
        endif ()

        smspp_install(UCBlock_ML_bench)
    endif ()

# Tag this directory's tests with their per-module CI labels
# (the label map lives in cmake/TestLabels.cmake).
smspp_label_tests()

# The battery of the scenario reduction runs, through the tester of
# tests/TwoStageStochasticBlock, three modules more than the rest of the suite
# declares, so it is labelled with them here rather than in the map of the
# directory.
set(_batch UCScenarioGenerator/batches-scenred/batch)
if (TEST ${_batch})
    set(_labels ${SMSPP_TEST_LABELS_UCBlock}
                ScenarioReductionSolver StochasticBlock
                TwoStageStochasticBlock)
    set_tests_properties(${_batch} PROPERTIES LABELS "${_labels}")
endif ()

# The archive of the largest cases of Man0euVRE is extracted only for the tests
# labelled berlin, which neither the CI nor the nightly run, and so it has
# their label alone [see tests/TwoStageStochasticBlock]
if (TEST extract_uc_man0euvre)
    set_tests_properties(extract_uc_man0euvre PROPERTIES LABELS berlin)
endif ()

# --------------------------------------------------------------------------- #
