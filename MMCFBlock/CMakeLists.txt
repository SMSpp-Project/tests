# ----- Requirements -------------------------------------------------------- #
# If it's not being called by the umbrella, we need to
# look for the system-installed libraries.
if (NOT hasParent)
    # Blocks
    find_package(MMCFBlock)
    # Solvers
    find_package(BundleSolver)
    find_package(MILPSolver)
    find_package(LagrangianDualSolver)
    find_package(MCFLemonSolver)
    find_package(MCFClassSolver)
    find_package(BDMinQuadSolver)
endif ()

# the find module of the core [see SMSppModule.cmake of SMS++]
list(APPEND CMAKE_MODULE_PATH ${SMSpp_CMAKE_DIR})
find_package(CPLEX)

# ----- Subdirectories ------------------------------------------------------ #
add_subdirectory(MMCFClass)
add_subdirectory(gen/Mnetgen)

# ----- Custom commands and targets ----------------------------------------- #

# Custom command to run gen/batch with the mnetgen exe if the .generated file
# does not exist
add_custom_command(
        OUTPUT ${CMAKE_CURRENT_SOURCE_DIR}/data/Mnetgen/.generated
        COMMAND ${SMSpp_BASH}
        "${CMAKE_CURRENT_SOURCE_DIR}/gen/genbatch" "$<TARGET_FILE:mnetgen>"
        COMMAND ${CMAKE_COMMAND} -E touch
                ${CMAKE_CURRENT_SOURCE_DIR}/data/Mnetgen/.generated
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/gen
        COMMENT "Running mnetgen"
        VERBATIM
)

# Create custom targets to run the nc4 generation
add_custom_target(run_mnetgen
        DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/data/Mnetgen/.generated)

# Ensure that run_mnetgen is executed after the build
add_dependencies(run_mnetgen mnetgen)

# ----- Data ---------------------------------------------------------------- #
# The Canad instances, which the batches read; their version in the Package
# Registry is the only one published, before the archives were versioned.
#
# The instances the tests read are, for each <fmt> of DATA_FORMATS, the
# archive <fmt>.tgz in the GitLab Package Registry of the project
# DATA_PROJECT, extracted into data/<fmt>. Nothing of this is built with the
# tests: extract_<DATA_PREFIX>_<fmt> downloads the archive (by building
# download_<DATA_PREFIX>_<fmt>) and extracts it, and it is built when the
# tests that read the instances are run, by a test that sets up the fixture
# <DATA_PREFIX>_<fmt>_extracted they require.
#
# A published version is never replaced: new data go out under a new
# version, written here first [see the upload scripts in data/], and the
# archive and the marker of its extraction carry it in their name, so that a
# tree holding the data of an older version (a cache of the CI, or a clone
# that has been extracted before) downloads and extracts again instead of
# taking them for the current ones.
set(DATA_VERSION latest)
set(DATA_PROJECT 15602443)
set(DATA_PREFIX mmcf)
set(DATA_FORMATS Canad)

foreach (fmt ${DATA_FORMATS})
    set(url "https://gitlab.com/api/v4/projects/${DATA_PROJECT}/packages/\
generic/${fmt}/${DATA_VERSION}/${fmt}.tgz")
    set(archive ${CMAKE_CURRENT_SOURCE_DIR}/data/${fmt}-${DATA_VERSION}.tgz)
    set(script
        ${CMAKE_CURRENT_BINARY_DIR}/download_${DATA_PREFIX}_${fmt}.cmake)
    # the marker of the extraction, on which what is made from the instances
    # depends too
    set(DATA_MARKER_${fmt}
        ${CMAKE_CURRENT_SOURCE_DIR}/data/.extracted-${fmt}-${DATA_VERSION})

    file(WRITE ${script} "
file(DOWNLOAD \"${url}\" \"${archive}\" SHOW_PROGRESS STATUS _status)
list(GET _status 0 _code)
list(GET _status 1 _message)
if(NOT _code EQUAL 0)
  # what is on disk is whatever the server answered with, and leaving it there
  # would let the build take it for the archive: the next attempt has to
  # download again rather than fail while extracting it
  file(REMOVE \"${archive}\")
  message(FATAL_ERROR \"cannot download ${url}: \${_message}\")
endif()
file(SIZE \"${archive}\" _size)
if(_size LESS 1024)
  file(REMOVE \"${archive}\")
  message(FATAL_ERROR \"${archive} came down with \${_size} bytes, so the \
server answered but not with the archive: try again later\")
endif()
")

    add_custom_command(
            OUTPUT ${archive}
            COMMAND ${CMAKE_COMMAND} -P ${script}
            COMMENT "Downloading ${fmt}.tgz from the GitLab Package Registry"
            VERBATIM)
    add_custom_target(download_${DATA_PREFIX}_${fmt} DEPENDS ${archive})

    add_custom_command(
            OUTPUT ${DATA_MARKER_${fmt}}
            COMMAND ${CMAKE_COMMAND} -E tar xzf ${archive}
            COMMAND ${CMAKE_COMMAND} -E touch ${DATA_MARKER_${fmt}}
            WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/data
            COMMENT "Extracting ${fmt}.tgz"
            VERBATIM
            DEPENDS ${archive})
    add_custom_target(extract_${DATA_PREFIX}_${fmt}
                      DEPENDS ${DATA_MARKER_${fmt}})
    # the archive is the output of a command in both targets: it has to be
    # downloaded once, before it is extracted
    add_dependencies(extract_${DATA_PREFIX}_${fmt}
                     download_${DATA_PREFIX}_${fmt})
endforeach ()

# Skip the suite if some module its labels declare is not in the build
smspp_require_labelled_modules()

# ----- Tests --------------------------------------------------------------- #
# Create a test fixture to generate files by running run_mnetgen.
# This test will build and run the run_mnetgen target
add_test(NAME run_mnetgen
         COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR}
                 --target run_mnetgen)
# Mark run_mnetgen as a fixture that sets up "mnetgen_generated"
set_tests_properties(run_mnetgen
                     PROPERTIES FIXTURES_SETUP mnetgen_generated)

# the instances of the suite, downloaded and extracted when the tests that read
# them are run, not when they are built [see the section Data above]; the lock
# is shared by the tests that build a target of the data of the suite, which
# under ctest -j would write the same files at once
add_test(NAME extract_mmcf_Canad
         COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR}
                 --target extract_mmcf_Canad)
set_tests_properties(extract_mmcf_Canad PROPERTIES
                     FIXTURES_SETUP mmcf_Canad_extracted
                     RESOURCE_LOCK mmcf_data)

if (TARGET SMS++::MMCFBlock AND
    TARGET MMCFClass AND
    CPLEX_FOUND)

    add_executable(MMCF_test test_reference.cpp)
    target_link_libraries(MMCF_test PRIVATE
                          SMS++::MMCFBlock
                          MMCFClass)

    if (TARGET SMS++::BundleSolver)
        target_link_libraries(MMCF_test PRIVATE SMS++::BundleSolver)
    endif ()

    # the ML batch asks for BundleSolverML by name, which the factory loads
    # where its library is a plugin, and which is linked where it is static
    # [see smspp_link_modules() in SMSppModule.cmake of SMS++]
    smspp_link_modules(MMCF_test BundleSolverML)

    if (TARGET SMS++::MILPSolver)
        target_link_libraries(MMCF_test PRIVATE SMS++::MILPSolver)
    endif ()

    smspp_install(MMCF_test)

    # the reference tester's batch (block-vs-MMCFCplex), which lives apart
    # from those of the cross-check tester below because it is run with this
    # tester and not with that one
    file(GLOB BATCH_FILES "${CMAKE_CURRENT_SOURCE_DIR}/batches-ref/*")
    foreach (BATCH_FILE ${BATCH_FILES})
        # Remove the source directory prefix to get the batch name
        string(REPLACE "${CMAKE_CURRENT_SOURCE_DIR}/" "" BATCH_NAME
               ${BATCH_FILE})
        add_test(NAME MMCF_test/${BATCH_NAME}
                 COMMAND ${SMSpp_BASH}
                         "${BATCH_FILE}" "$<TARGET_FILE:MMCF_test>"
                 WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
        # Make each batch test require the data fixtures it reads
        set_tests_properties(MMCF_test/${BATCH_NAME}
                             PROPERTIES FIXTURES_REQUIRED
                             "mmcf_Canad_extracted;mnetgen_generated")
    endforeach ()
endif ()

# ----- Cross-check tester -------------------------------------------------- #
# The second executable solves the same MMCFBlock instances with every Solver
# of its BlockSolverConfig (a :MILPSolver and a LagrangianDualSolver) and
# cross-checks them, reusing the data fixtures set up above.
if (TARGET SMS++::MMCFBlock)

    add_executable(MMCFBlock_test test.cpp ../common_utils.cpp)
    target_include_directories(MMCFBlock_test PRIVATE ..)
    target_link_libraries(MMCFBlock_test PRIVATE SMS++::MMCFBlock)

    if (TARGET SMS++::LagrangianDualSolver)
        target_link_libraries(MMCFBlock_test PRIVATE
                              SMS++::LagrangianDualSolver)
    endif ()

    if (TARGET SMS++::BundleSolver)
        target_link_libraries(MMCFBlock_test PRIVATE SMS++::BundleSolver)
    endif ()

    if (TARGET SMS++::MILPSolver)
        target_link_libraries(MMCFBlock_test PRIVATE SMS++::MILPSolver)
    endif ()

    if (TARGET SMS++::MCFLemonSolver)
        target_link_libraries(MMCFBlock_test PRIVATE SMS++::MCFLemonSolver)
    endif ()

    # the flow relaxation of BSPar-2S.txt asks for MCFSolver< MCFSimplex >
    if (TARGET SMS++::MCFClassSolver)
        target_link_libraries(MMCFBlock_test PRIVATE SMS++::MCFClassSolver)
    endif ()

    # the master problem of LDCfg-BDMQ.txt (BSPar-2S-sides.txt, batch-s)
    if (TARGET SMS++::BDMinQuadSolver)
        target_link_libraries(MMCFBlock_test PRIVATE SMS++::BDMinQuadSolver)
    endif ()

    # batchML asks for BundleSolverML by name, which the factory loads where
    # its library is a plugin, and which is linked where it is static [see
    # smspp_link_modules() in SMSppModule.cmake of SMS++]
    smspp_link_modules(MMCFBlock_test BundleSolverML)

    smspp_install(MMCFBlock_test)

    # The ML batch (batchML) drives the inner BundleSolverML, which is only
    # registered in the Solver factory when BundleSolver is built with Torch,
    # batch-c the network simplex of MCFLemonSolver, and batch-s the
    # MCFSolver< MCFSimplex > of the components and the BDMinQuadSolver of
    # the master problem: each is registered as a test only where its Solver
    # are.
    set(OPT_BATCHES "")
    if (TARGET SMS++::BundleSolverML)
        list(APPEND OPT_BATCHES "${CMAKE_CURRENT_SOURCE_DIR}/batches/batchML")
    endif ()
    if (TARGET SMS++::MCFLemonSolver)
        list(APPEND OPT_BATCHES "${CMAKE_CURRENT_SOURCE_DIR}/batches/batch-c")
    endif ()
    if (TARGET SMS++::MCFClassSolver AND TARGET SMS++::BDMinQuadSolver)
        list(APPEND OPT_BATCHES "${CMAKE_CURRENT_SOURCE_DIR}/batches/batch-s")
    endif ()

    # Add a test for each batch file
    file(GLOB BATCH_FILES "${CMAKE_CURRENT_SOURCE_DIR}/batches/batch"
                          "${CMAKE_CURRENT_SOURCE_DIR}/batches/batch-k"
                          "${CMAKE_CURRENT_SOURCE_DIR}/batches/batch-m"
                          ${OPT_BATCHES})
    foreach (BATCH_FILE ${BATCH_FILES})
        # Remove the source directory prefix to get the batch name
        string(REPLACE "${CMAKE_CURRENT_SOURCE_DIR}/" "" BATCH_NAME
               ${BATCH_FILE})
        add_test(NAME MMCFBlock_test/${BATCH_NAME}
                 COMMAND ${SMSpp_BASH}
                         "${BATCH_FILE}" "$<TARGET_FILE:MMCFBlock_test>"
                 WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
        # Make each batch test require the data fixtures it reads
        if (BATCH_NAME STREQUAL "batches/batch")
            set(BATCH_FIXTURES "mmcf_Canad_extracted;mnetgen_generated")
        elseif (BATCH_NAME STREQUAL "batches/batch-m")
            set(BATCH_FIXTURES "mnetgen_generated")
        else ()
            set(BATCH_FIXTURES "mmcf_Canad_extracted")
        endif ()
        set_tests_properties(MMCFBlock_test/${BATCH_NAME}
                             PROPERTIES FIXTURES_REQUIRED "${BATCH_FIXTURES}")
    endforeach ()
endif ()

# The third executable solves small Network Design instances (data-nd, a
# Canad instance with fewer commodities) with MMCFNetworkDesignBlock in the
# monolithic formulation, in the Benders one, whose cuts come from a
# LagrangianDualSolver of the MMCFBlock, and in the arc one, and cross-checks
# them, and the cuts with the cost of the flow. Where the build has the
# BranchAndXSolver, the arc formulation is also solved by it, with the
# LagrangianDualRelaxationSolver at its nodes (NDForm-BX.txt instead of
# NDForm.txt).
if (TARGET SMS++::MMCFBlock AND
    TARGET SMS++::LagrangianDualSolver AND
    TARGET SMS++::BundleSolver AND
    TARGET SMS++::MILPSolver AND
    TARGET SMS++::MCFClassSolver)

    add_executable(MMCFND_test nd_test.cpp ../common_utils.cpp)
    target_include_directories(MMCFND_test PRIVATE ..)
    target_link_libraries(MMCFND_test PRIVATE
                          SMS++::MMCFBlock
                          SMS++::LagrangianDualSolver
                          SMS++::BundleSolver
                          SMS++::MILPSolver
                          SMS++::MCFClassSolver)

    set(ND_FORMS NDForm.txt)
    if (TARGET SMS++::BranchAndXSolver)
        target_link_libraries(MMCFND_test PRIVATE SMS++::BranchAndXSolver)
        set(ND_FORMS NDForm-BX.txt)
    endif ()

    smspp_install(MMCFND_test)

    add_test(NAME MMCFND_test/batches/batch-nd
             COMMAND ${SMSpp_BASH} ${CMAKE_CURRENT_SOURCE_DIR}/batches/batch-nd
                     $<TARGET_FILE:MMCFND_test> ${ND_FORMS}
             WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
endif ()

# The fourth executable computes the max-min fair rates of small traffic
# engineering instances (data-mmf) with the MMCFMaxMinSolver of BSPar-MMF.txt,
# whose Linear Programs are solved by a :MILPSolver or by the Lagrangian
# decompositions of MMFLDBSCfg.txt and MMFLDBSCfg-cap.txt, and compares them
# with the rates computed by another code (the .rates of each instance).
if (TARGET SMS++::MMCFBlock AND
    TARGET SMS++::MILPSolver)

    add_executable(MMCFMaxMin_test mmf_test.cpp ../common_utils.cpp)
    target_include_directories(MMCFMaxMin_test PRIVATE ..)
    target_link_libraries(MMCFMaxMin_test PRIVATE
                          SMS++::MMCFBlock
                          SMS++::MILPSolver)

    # the Solver of the Lagrangian decompositions, which the tester leaves
    # out when the build does not have them: the LagrangianDualSolver with
    # its BundleSolver, the MCFSolver< MCFSimplex > of the components and the
    # BDMinQuadSolver of the master problem of MMFLDBSCfg-cap.txt
    foreach (_mod LagrangianDualSolver BundleSolver MCFClassSolver
                  BDMinQuadSolver)
        if (TARGET SMS++::${_mod})
            target_link_libraries(MMCFMaxMin_test PRIVATE SMS++::${_mod})
            # -k reads the global pools of the LagBFunction of a
            # LagrangianDualSolver
            if (_mod STREQUAL "LagrangianDualSolver")
                target_compile_definitions(MMCFMaxMin_test
                                           PRIVATE HAVE_LagrangianDualSolver)
            endif ()
        endif ()
    endforeach ()

    smspp_install(MMCFMaxMin_test)

    add_test(NAME MMCFMaxMin_test/batches/batch-mmf
             COMMAND ${SMSpp_BASH}
                     ${CMAKE_CURRENT_SOURCE_DIR}/batches/batch-mmf
                     $<TARGET_FILE:MMCFMaxMin_test>
             WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
endif ()

# The fifth executable checks how MMCFMaxMinSolver keeps its parameters, by
# index and by name, their defaults and the values set_par() rejects, with
# no instance and no configuration file.
if (TARGET SMS++::MMCFBlock)
    add_executable(MMCFMaxMin_unit_test mmf_unit_test.cpp)
    target_link_libraries(MMCFMaxMin_unit_test PRIVATE SMS++::MMCFBlock)
    smspp_install(MMCFMaxMin_unit_test)
    add_test(NAME MMCFMaxMin_unit_test
             COMMAND MMCFMaxMin_unit_test
             WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
endif ()

# The benchmark of the machine-learning driven bundle on the instances of
# this Block: the harness is the generic one (../ml_bench.cpp), which
# reads whichever instance it is given, and this suite compiles into it
# the two text formats of the module (ML_BENCH_TEXT) and the splits of
# splits-mnetgen. It is built only where BundleSolverML is, i.e., where
# BundleSolver has found Torch, which the library brings along, and it is
# no test: it trains a network and measures, hence it is run by hand.
if (TARGET SMS++::BundleSolverML)

    add_executable(MMCFBlock_ML_bench ../ml_bench.cpp)
    target_include_directories(MMCFBlock_ML_bench PRIVATE ..)
    target_compile_definitions(MMCFBlock_ML_bench PRIVATE ML_BENCH_TEXT=1)
    target_link_libraries(MMCFBlock_ML_bench PRIVATE
                          SMS++::BundleSolverML
                          SMS++::BundleSolver
                          SMS++::LagrangianDualSolver
                          SMS++::MMCFBlock)
    target_compile_features(MMCFBlock_ML_bench PUBLIC cxx_std_20)

    # the DLLs of Torch, where it has any, have to sit next to the
    # executable, and its targets do not name them: they are in lib/
    # of the prefix whose share/cmake/Torch BundleSolverML found
    get_filename_component(TORCH_PREFIX "${Torch_DIR}/../../.."
                           ABSOLUTE)
    file(GLOB TORCH_DLLS "${TORCH_PREFIX}/lib/*.dll")
    if (TORCH_DLLS)
        add_custom_command(TARGET MMCFBlock_ML_bench POST_BUILD
                           COMMAND ${CMAKE_COMMAND} -E copy_if_different
                                   ${TORCH_DLLS}
                                   $<TARGET_FILE_DIR:MMCFBlock_ML_bench>
                           COMMENT "Copying Torch DLLs next to it")
    endif ()

    smspp_install(MMCFBlock_ML_bench)
endif ()

# Tag this directory's tests with their per-module CI labels
# (the label map lives in cmake/TestLabels.cmake).
smspp_label_tests()

# batch-c runs MCFLemonSolver, which the map of the directory does not declare
# since the rest of the suite does not need it
set(_batch MMCFBlock_test/batches/batch-c)
if (TEST ${_batch})
    set_tests_properties(${_batch} PROPERTIES LABELS
        "${SMSPP_TEST_LABELS_MMCFBlock};MCFLemonSolver")
endif ()

# batch-s runs MCFClassSolver and BDMinQuadSolver, which the map of the
# directory does not declare
set(_batch MMCFBlock_test/batches/batch-s)
if (TEST ${_batch})
    set_tests_properties(${_batch} PROPERTIES LABELS
        "${SMSPP_TEST_LABELS_MMCFBlock};MCFClassSolver;BDMinQuadSolver")
endif ()

# batch-mmf runs MCFClassSolver and BDMinQuadSolver too when the build has
# them, which the map of the directory does not declare since the suite does
# not need them
set(_batch MMCFMaxMin_test/batches/batch-mmf)
if (TEST ${_batch})
    set(_labels "${SMSPP_TEST_LABELS_MMCFBlock}")
    foreach (_mod MCFClassSolver BDMinQuadSolver)
        if (TARGET SMS++::${_mod})
            list(APPEND _labels ${_mod})
        endif ()
    endforeach ()
    set_tests_properties(${_batch} PROPERTIES LABELS "${_labels}")
endif ()

# --------------------------------------------------------------------------- #
