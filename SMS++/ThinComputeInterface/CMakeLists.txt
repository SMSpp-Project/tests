# ----- Requirements -------------------------------------------------------- #
# If it's not being called by the umbrella, we need to
# look for the system-installed libraries.
if (NOT hasParent)
    # Blocks
    find_package(SMS++)
    # Solvers
    find_package(BendersDecompositionSolver)
    find_package(BundleSolver)
    find_package(LagrangianDualSolver)
    find_package(MILPSolver)
endif ()

# Skip the suite if some module its labels declare is not in the build
smspp_require_labelled_modules()

# ----- Tests --------------------------------------------------------------- #
add_executable(ThinComputeInterface_test test.cpp)
target_link_libraries(ThinComputeInterface_test PRIVATE
                      SMS++::BendersDecompositionSolver
                      SMS++::BundleSolver
                      SMS++::LagrangianDualSolver
                      SMS++::MILPSolver)

smspp_install(ThinComputeInterface_test)

add_test(NAME ThinComputeInterface_test
         COMMAND ThinComputeInterface_test)

# Tag this directory's tests with their per-module CI labels
# (the label map lives in cmake/TestLabels.cmake).
smspp_label_tests()

# --------------------------------------------------------------------------- #
