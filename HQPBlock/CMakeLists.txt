# --------------------------------------------------------------------------- #
#    CMake file for tests/HQPBlock                                            #
# --------------------------------------------------------------------------- #

# ----- Requirements -------------------------------------------------------- #
# If it's not being called by the umbrella, we need to
# look for the system-installed libraries.
if (NOT hasParent)
    # Blocks
    find_package(HQPBlock)
    # Solvers
    find_package(MILPSolver)
    find_package(BendersDecompositionSolver)
    find_package(LagrangianDualSolver)
    find_package(BundleSolver)
endif ()

# Skip the suite if some module its labels declare is not in the build
smspp_require_labelled_modules()

# ----- Tests --------------------------------------------------------------- #
add_executable(HQPBlock_test test.cpp ../common_utils.cpp)
target_include_directories(HQPBlock_test PRIVATE ..)
target_link_libraries(HQPBlock_test PRIVATE SMS++::HQPBlock
                                            SMS++::MILPSolver)

# the inner Solver of the Benders decomposition of the HQPDistBlock [see
# HQPDistBSCfg-bds.txt], which the tester leaves out when the build does not
# have it
if (TARGET SMS++::BendersDecompositionSolver)
    target_link_libraries(HQPBlock_test
                          PRIVATE SMS++::BendersDecompositionSolver)
endif ()

# the inner Solver of the Lagrangian dual of the HQPDistBlock [see
# InnerBSCfg-lds.txt] and the Solver of the dual, which the tester leaves out
# when the build does not have them
if (TARGET SMS++::LagrangianDualSolver AND TARGET SMS++::BundleSolver)
    target_link_libraries(HQPBlock_test
                          PRIVATE SMS++::LagrangianDualSolver
                                  SMS++::BundleSolver)
endif ()

smspp_install(HQPBlock_test)

# the hierarchies built by the tester
add_batch_test(HQPBlock_test batches/batch-generated)

# the hierarchies with quadratic and conic hard rows built by the tester
add_batch_test(HQPBlock_test batches/batch-qcqp)

# the instances of HQPBlock, downloaded and extracted when the tests that
# read them are run, not when they are built [see the CMakeLists.txt of the
# module]; the lock is shared by the tests that build a target of the data
# of the module, which under ctest -j would write the same files at once
add_test(NAME extract_hqp_nc4
         COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR}
                 --target extract_hqp_nc4)
set_tests_properties(extract_hqp_nc4 PROPERTIES
                     FIXTURES_SETUP hqp_nc4_extracted
                     RESOURCE_LOCK hqp_data)

add_batch_test(HQPBlock_test batches/batch-radial)
set_tests_properties(HQPBlock_test/batches/batch-radial PROPERTIES
                     FIXTURES_REQUIRED hqp_nc4_extracted)

# Tag this directory's tests with their per-module CI labels
# (the label map lives in cmake/TestLabels.cmake).
smspp_label_tests()

# The HQPDistBlock of batch-generated is solved also by the Benders
# decomposition and by the Lagrangian dual, which the tester takes only when
# they are in the build [see HQPDistBSCfg-bds.txt and HQPDistBSCfg.txt], so
# the battery is labelled with them here rather than in the map of the
# directory, which would skip the suite without them.
set(_batch HQPBlock_test/batches/batch-generated)
foreach (_mod BendersDecompositionSolver BundleSolver LagrangianDualSolver)
    if (TEST ${_batch} AND TARGET SMS++::${_mod})
        set_property(TEST ${_batch} APPEND PROPERTY LABELS ${_mod})
    endif ()
endforeach ()

# --------------------------------------------------------------------------- #
