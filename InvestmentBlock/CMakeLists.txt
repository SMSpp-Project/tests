# ----- Requirements -------------------------------------------------------- #
# If it's not being called by the umbrella, we need to
# look for the system-installed libraries.
if (NOT hasParent)
    # Blocks
    find_package(InvestmentBlock)
    find_package(UCBlock)
    find_package(SDDPBlock)
    find_package(TwoStageStochasticBlock)
    find_package(MultiStageStochasticBlock)
    # Solvers
    find_package(BundleSolver)
    find_package(MILPSolver)
    find_package(LagrangianDualSolver)
endif ()

# Skip the suite if some module its labels declare is not in the build
smspp_require_labelled_modules()

# ----- Tests --------------------------------------------------------------- #
# the tester names the units of the inner UCBlock and the SDDPBlock, which
# the InvestmentBlock reaches polymorphically
if (TARGET SMS++::InvestmentBlock AND TARGET SMS++::UCBlock AND
    TARGET SMS++::SDDPBlock)

    add_executable(IB_test test.cpp ../common_utils.cpp)
    target_include_directories(IB_test PRIVATE ..)
    target_link_libraries(IB_test PRIVATE SMS++::InvestmentBlock
                          SMS++::UCBlock SMS++::SDDPBlock)

    if (TARGET SMS++::BundleSolver)
        target_link_libraries(IB_test PRIVATE SMS++::BundleSolver)
    endif ()

    if (TARGET SMS++::MILPSolver)
        target_link_libraries(IB_test PRIVATE SMS++::MILPSolver)
    endif ()

    # the inner Block of batch-stochastic is also solved by the recursive
    # Lagrangian dual, which the Solver factory only knows if it is linked in
    if (TARGET SMS++::LagrangianDualSolver)
        target_link_libraries(IB_test PRIVATE SMS++::LagrangianDualSolver)
    endif ()

    # the InvestmentBlock accepts a whole stochastic Block as its inner one;
    # the Block factory only knows the types that are linked in, so without
    # these the instances of batch-stochastic cannot be deserialized
    if (TARGET SMS++::TwoStageStochasticBlock)
        target_link_libraries(IB_test
                              PRIVATE SMS++::TwoStageStochasticBlock)
    endif ()

    if (TARGET SMS++::MultiStageStochasticBlock)
        target_link_libraries(IB_test
                              PRIVATE SMS++::MultiStageStochasticBlock)
    endif ()

    smspp_install(IB_test)

    # the instances of InvestmentBlock, downloaded and extracted when the tests
    # that read them are run, not when they are built [see the CMakeLists.txt
    # of the module]; the lock is shared by the tests that build a target of
    # the data of the module, which under ctest -j would write the same files
    # at once
    add_test(NAME extract_investment_nc4
             COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR}
                     --target extract_investment_nc4)
    set_tests_properties(extract_investment_nc4 PROPERTIES
                         FIXTURES_SETUP investment_nc4_extracted
                         RESOURCE_LOCK investment_data)

    # Add a test for each batch file
    file(GLOB BATCH_FILES "${CMAKE_CURRENT_SOURCE_DIR}/batches/batch-*")
    foreach (BATCH_FILE ${BATCH_FILES})
        # Remove the source directory prefix to get the batch name
        string(REPLACE "${CMAKE_CURRENT_SOURCE_DIR}/" "" BATCH_NAME
               ${BATCH_FILE})
        add_test(NAME IB_test/${BATCH_NAME}
                 COMMAND ${SMSpp_BASH}
                 "${BATCH_FILE}" "$<TARGET_FILE:IB_test>"
                 WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
        # Make each batch test require the investment_nc4_extracted fixture
        set_tests_properties(IB_test/${BATCH_NAME}
                             PROPERTIES FIXTURES_REQUIRED
                             investment_nc4_extracted)
        # batch-man0euvre reads its instances from the data of UCBlock; its
        # two largest cases, in an archive of their own [see the
        # CMakeLists.txt of UCBlock], are a test apart, labelled berlin alone
        # [see below]
        if (BATCH_NAME MATCHES "batch-man0euvre")
            set_tests_properties(IB_test/${BATCH_NAME}
                                 PROPERTIES FIXTURES_REQUIRED
                                 "investment_nc4_extracted;uc_nc4_extracted")
            add_test(NAME IB_test/${BATCH_NAME}/berlin
                     COMMAND ${SMSpp_BASH}
                     "${BATCH_FILE}" "$<TARGET_FILE:IB_test>"
                     WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
            set_tests_properties(IB_test/${BATCH_NAME}/berlin PROPERTIES
                    FIXTURES_REQUIRED uc_man0euvre_extracted
                    ENVIRONMENT "MAN0EUVRE_DIR=../../UCBlock/data/man0euvre")
        endif ()

        # batch-stochastic and batch-pypsa run the modular instances a second
        # time with the inner Block solved by the LagrangianDualSolver, which
        # may not be in the build: there the second run is emptied out
        if (BATCH_NAME MATCHES "batch-(stochastic|pypsa)" AND
            NOT TARGET SMS++::LagrangianDualSolver)
            set_tests_properties(IB_test/${BATCH_NAME}
                                 PROPERTIES ENVIRONMENT "IB_LD_BCFG=")
        endif ()
    endforeach ()

    # the simulation that the InvestmentFunction runs over an SDDPBlock at a
    # fixed design, against the simulation of the same SDDPBlock by
    # sddp_solver [see batches-sddp/batch]: the two tools are built in
    # tools/, and the instances are written at run time by
    # gen_sddp_initud.py through ncgen, hence the battery is there only
    # where all of them are
    find_package(Python3 COMPONENTS Interpreter)
    find_program(NCGEN ncgen)
    if (TARGET investmentblock_solver AND TARGET sddp_solver AND
        Python3_Interpreter_FOUND AND NCGEN)
        add_test(NAME investmentblock_solver/batches-sddp/batch
                 COMMAND ${SMSpp_BASH}
                         ${CMAKE_CURRENT_SOURCE_DIR}/batches-sddp/batch
                         $<TARGET_FILE:investmentblock_solver>
                         $<TARGET_FILE:sddp_solver>
                         ${Python3_EXECUTABLE}
                 WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
    endif ()

    # the PyPSA-Eur network as SDDPBlocks of pypsa2smspp, simulated and
    # trained by sddp_solver against the optimum of PyPSA on the same
    # operational network [see batches-sddp/batch-pypsa]; the simulations
    # with GUROBI only where it is in the build, and so the training with
    # the Lagrangian dual, whose master problem GUROBI solves [see
    # MPBCfg.txt]
    if (TARGET sddp_solver)
        list(APPEND CMAKE_MODULE_PATH ${SMSpp_CMAKE_DIR})
        find_package(GUROBI QUIET)
        set(_env "")
        if (NOT GUROBI_FOUND)
            list(APPEND _env "SDDP_SIMS=SDDPSCfg-sddp-sim.txt")
        endif ()
        if (NOT (GUROBI_FOUND AND TARGET SMS++::LagrangianDualSolver))
            list(APPEND _env "SDDP_TRAINS=SDDPSCfg-sddp.txt")
        endif ()
        add_test(NAME sddp_solver/batches-sddp/batch-pypsa
                 COMMAND ${SMSpp_BASH}
                         ${CMAKE_CURRENT_SOURCE_DIR}/batches-sddp/batch-pypsa
                         $<TARGET_FILE:sddp_solver>
                 WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
        set_tests_properties(sddp_solver/batches-sddp/batch-pypsa
                             PROPERTIES FIXTURES_REQUIRED uc_nc4_extracted)
        if (_env)
            set_tests_properties(sddp_solver/batches-sddp/batch-pypsa
                                 PROPERTIES ENVIRONMENT "${_env}")
        endif ()

        # the cases of Man0euVRE as SDDPBlocks, in the same way [see
        # batches-sddp/batch-man0euvre]: d12_s21 from the data of UCBlock,
        # the two largest cases from its archive man0euvre, in a test apart
        # labelled berlin alone [see below]
        set(_batch ${CMAKE_CURRENT_SOURCE_DIR}/batches-sddp/batch-man0euvre)
        add_test(NAME sddp_solver/batches-sddp/batch-man0euvre
                 COMMAND ${SMSpp_BASH} ${_batch} $<TARGET_FILE:sddp_solver>
                 WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
        set_tests_properties(sddp_solver/batches-sddp/batch-man0euvre
                             PROPERTIES FIXTURES_REQUIRED uc_nc4_extracted)
        if (_env)
            set_tests_properties(sddp_solver/batches-sddp/batch-man0euvre
                                 PROPERTIES ENVIRONMENT "${_env}")
        endif ()
        add_test(NAME sddp_solver/batches-sddp/batch-man0euvre/berlin
                 COMMAND ${SMSpp_BASH} ${_batch} $<TARGET_FILE:sddp_solver>
                 WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
        list(APPEND _env "MAN0EUVRE_DIR=../../UCBlock/data/man0euvre")
        set_tests_properties(sddp_solver/batches-sddp/batch-man0euvre/berlin
                PROPERTIES FIXTURES_REQUIRED uc_man0euvre_extracted
                ENVIRONMENT "${_env}")
    endif ()

    # the networks of UCBlock with the design in the units, converted by
    # design_converter, which is built in tools/, against the networks of
    # InvestmentBlock written with the design in an InvestmentBlock [see
    # batches-design/batch]: both archives have to be there
    if (TARGET design_converter)
        add_test(NAME IB_test/batches-design/batch
                 COMMAND ${SMSpp_BASH}
                         ${CMAKE_CURRENT_SOURCE_DIR}/batches-design/batch
                         $<TARGET_FILE:design_converter>
                         $<TARGET_FILE:IB_test>
                 WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
        set_tests_properties(IB_test/batches-design/batch PROPERTIES
                             FIXTURES_REQUIRED
                             "investment_nc4_extracted;uc_nc4_extracted")
    endif ()
endif ()

# Tag this directory's tests with their per-module CI labels
# (the label map lives in cmake/TestLabels.cmake).
smspp_label_tests()

# The cases of Man0euVRE presented in Berlin are run on demand (ctest -L
# berlin), neither by the CI nor by the nightly, which leave the label out
if (TEST IB_test/batches/batch-man0euvre/berlin)
    set_tests_properties(IB_test/batches/batch-man0euvre/berlin
                         PROPERTIES LABELS berlin)
endif ()
if (TEST sddp_solver/batches-sddp/batch-man0euvre/berlin)
    set_tests_properties(sddp_solver/batches-sddp/batch-man0euvre/berlin
                         PROPERTIES LABELS berlin)
endif ()

# the two batteries of SDDPBlocks of pypsa2smspp also train the cuts with
# the Lagrangian dual of the stages
foreach (_t sddp_solver/batches-sddp/batch-pypsa
            sddp_solver/batches-sddp/batch-man0euvre)
    if (TEST ${_t} AND GUROBI_FOUND AND
        TARGET SMS++::LagrangianDualSolver)
        set_property(TEST ${_t} APPEND PROPERTY LABELS LagrangianDualSolver)
    endif ()
endforeach ()

# --------------------------------------------------------------------------- #
