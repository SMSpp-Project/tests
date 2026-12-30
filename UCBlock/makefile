##############################################################################
################################ makefile ####################################
##############################################################################
#                                                                            #
#   makefile of test (for UCBlock)                                           #
#                                                                            #
#                              Antonio Frangioni                             #
#                          Dipartimento di Informatica                       #
#                              Universita' di Pisa                           #
#                                                                            #
##############################################################################

# module name
NAME = UCBlock_test

# basic directory
DIR = .

# common stuff
include ../makefile_common

# define & include the necessary modules- - - - - - - - - - - - - - - - - - -
# if a module is not used in the current configuration, just comment out the
# corresponding include line
# each module outputs some macros to be used here:
# *OBJ is the final object(s) / library
# *LIB is the external libraries + -L< libdirs >
# *H   is the list of all include files
# *INC is the -I< include directories >

# define input macros for SMS++ complete makefile, then include it
SMS++SDR = ../../SMS++
include $(SMS++SDR)/lib/makefile-c

# BundleSolver
BNDSLVSDR = ../../BundleSolver
include $(BNDSLVSDR)/makefile-s

# LagrangianDualSolver
LgDSLVSDR = ../../LagrangianDualSolver
include $(LgDSLVSDR)/makefile

# BranchAndXSolver
BAXSLVSDR = ../../BranchAndXSolver
include $(BAXSLVSDR)/makefile

# not necessary, BundleSolver does that already
# MILPSolver
#MILPSSDR = ../../MILPSolver
#include $(MILPSSDR)/makefile-c

# define input macros for UCBlock makefile, then include it
UCBckDIR = ../../UCBlock
include $(UCBckDIR)/lib/makefile

# FrankWolfeSolver, for the Frank-Wolfe tester only ("make fw"); its objects
# are not in MOBJ, so the tester of the Block does not link it
FWSlvSDR = ../../FrankWolfeSolver
include $(FWSlvSDR)/makefile-s

# main module (linking phase) - - - - - - - - - - - - - - - - - - - - - - - -

# object files
MOBJ =  $(BNDSLVOBJ) $(LgDSLVOBJ) $(BAXSLVOBJ) $(UCBckOBJ) $(SMS++OBJ) \
        $(CMMNUOBJ)

# libraries
MLIB =  $(SMS++LIB) $(BNDSLVLIB) $(LgDSLVLIB) $(BAXSLVLIB) $(UCBckLIB)

# the objects of the modules as their shared libraries, with the classes
# that wrap an external library in their plugins, as the makefile-c of a
# module has them [see SMSppSOlib in lib/makefile-shared of SMS++]
$(eval $(call SMSppSOlib,M))

$(DIR)/$(NAME): $(MOBJ) $(DIR)/test.o
	$(CC) -o $(DIR)/$(NAME) $^ $(MLIB) $(SW)

# dependencies: every .o from its .cpp + every recursively included .h- - - -

# include directives
MINC =  $(SMS++INC) $(BNDSLVINC) $(LgDSLVINC) $(BAXSLVINC) $(UCBckINC) \
        $(CMMNUINC)

# includes
MH =    $(SMS++H) $(BNDSLVH) $(LgDSLVH) $(BAXSLVH) $(UCBckH) $(CMMNUH)

# compile command


$(DIR)/test.o: $(DIR)/test.cpp $(MH)
	$(CC) -c $(DIR)/test.cpp -o $@ $(MINC) $(SW)

# the dynamic programming solver of the unit against a :MILPSolver- - - - - -

tudps: SW = $(SW_RELEASE)
tudps: $(DIR)/TUDPS_test

$(DIR)/TUDPS_test: $(MOBJ) $(DIR)/test_tudps.o $(DIR)/BlockCopySolver.o
	$(CC) -o $@ $(DIR)/test_tudps.o $(DIR)/BlockCopySolver.o $(MOBJ) \
	$(MLIB) $(SW)

$(DIR)/test_tudps.o: $(DIR)/test_tudps.cpp $(MH)
	$(CC) -c $(DIR)/test_tudps.cpp -o $@ $(MINC) $(SW)

$(DIR)/BlockCopySolver.o: $(DIR)/BlockCopySolver.cpp \
	$(DIR)/BlockCopySolver.h $(MH)
	$(CC) -c $(DIR)/BlockCopySolver.cpp -o $@ $(MINC) $(SW)

# the generator of the scenarios of this Block- - - - - - - - - - - - - - - -
# it reads a unit commitment instance and writes both the scenario set and the
# TwoStageStochasticBlock that the battery of the reduction then solves; the
# StochasticBlock module is only linked by it

StcBlkSDR = ../../StochasticBlock
include $(StcBlkSDR)/makefile

scenarios: SW = $(SW_RELEASE)
scenarios: $(DIR)/UCScenarioGenerator

$(DIR)/UCScenarioGenerator: $(MOBJ) $(StcBlkOBJ) $(DIR)/UCScenarioGenerator.o
	$(CC) -o $@ $(DIR)/UCScenarioGenerator.o $(MOBJ) $(StcBlkOBJ) $(MLIB) \
	      $(StcBlkLIB) $(SW)

$(DIR)/UCScenarioGenerator.o: $(DIR)/UCScenarioGenerator.cpp $(MH) $(StcBlkH)
	$(CC) -c $(DIR)/UCScenarioGenerator.cpp -o $@ $(MINC) $(StcBlkINC) \
	      $(SW)

.PHONY: scenarios

clean::
	rm -f $(DIR)/UCScenarioGenerator

# the Frank-Wolfe decomposition on this Block- - - - - - - - - - - - - - - - -
# the generic tester lives in the root of the suites, since the leaf Block it
# reads is whichever one the -fw configurations name

fw: SW = $(SW_RELEASE)
fw: $(DIR)/UCBlock_FW_test

$(DIR)/UCBlock_FW_test: $(MOBJ) $(FWSlvOBJ) $(DIR)/fw_test.o
	$(CC) -o $@ $(DIR)/fw_test.o $(MOBJ) $(FWSlvOBJ) $(MLIB) $(FWSlvLIB) \
	      $(SW)

$(DIR)/fw_test.o: ../fw_test.cpp $(MH) $(FWSlvH)
	$(CC) -c ../fw_test.cpp -o $@ $(MINC) $(FWSlvINC) $(SW)

.PHONY: tudps fw

clean::
	rm -f $(DIR)/TUDPS_test $(DIR)/UCBlock_FW_test $(DIR)/BlockCopySolver.o

############################ End of makefile #################################
