##############################################################################
################################ makefile ####################################
##############################################################################
#                                                                            #
#   makefile of test (for TwoStageStochasticBlock)                           #
#                                                                            #
#                              Antonio Frangioni                             #
#                          Dipartimento di Informatica                       #
#                              Universita' di Pisa                           #
#                                                                            #
##############################################################################

# module name
NAME = TSSB_test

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

# not necessary, BundleSolver does that already
# MILPSolver
#MILPSSDR = ../../MILPSolver
#include $(MILPSSDR)/makefile-c

# define input macros for UCBlock makefile, then include it
UCBckDIR = ../../UCBlock
include $(UCBckDIR)/lib/makefile

# define input macros for StochasticBlock makefile, then include it
StcBlkSDR = ../../StochasticBlock
include $(StcBlkSDR)/makefile-s

# define input macros for TwoStageStochasticBlock makefile, then include it
TSSBkSDR = ../../TwoStageStochasticBlock
include $(TSSBkSDR)/makefile

# the inner Block of the instances of batch-mmcf, batch-planning and
# batch-sat: MMCFBlock with its dependencies, PlanningBlock by the plain
# makefile, since MCFBlock is already there, brought in by MMCFBlock, and
# SATBlock with the SAT solvers
MMCFSDR = ../../MMCFBlock
include $(MMCFSDR)/makefile-s

PBkSDR = ../../PlanningBlock
include $(PBkSDR)/makefile

SATBkSDR = ../../SATBlock
include $(SATBkSDR)/makefile-s

# main module (linking phase) - - - - - - - - - - - - - - - - - - - - - - - -

# object files
MOBJ =  $(CMMNUOBJ) $(STCHTOBJ) $(BNDSLVOBJ) $(LgDSLVOBJ) $(TSSBkOBJ) \
	$(StcBlkOBJ) $(UCBckOBJ) $(PBkOBJ) $(MMCFOBJ) $(SATBkOBJ) $(SMS++OBJ)

# libraries
MLIB =  $(SMS++LIB) $(BNDSLVLIB) $(LgDSLVLIB) $(UCBckLIB) $(StcBlkLIB) \
	$(MMCFLIB) $(SATBkLIB)

# the objects of the modules as their shared libraries, with the classes
# that wrap an external library in their plugins, as the makefile-c of a
# module has them [see SMSppSOlib in lib/makefile-shared of SMS++]
$(eval $(call SMSppSOlib,M))

$(DIR)/$(NAME): $(MOBJ) $(DIR)/test.o
	$(CC) -o $(DIR)/$(NAME) $+ $(MLIB) $(SW)

# dependencies: every .o from its .cpp + every recursively included .h- - - -

# include directives
MINC =  $(SMS++INC) $(BNDSLVINC) $(LgDSLVINC) $(UCBckINC) $(StcBlkINC) \
	$(TSSBkINC) $(MMCFINC) $(PBkINC) $(SATBkINC) $(CMMNUINC)

# includes
MH =    $(SMS++H) $(BNDSLVH) $(LgDSLVH) $(UCBckH) $(StcBlkH) $(TSSBkH) \
	$(MMCFH) $(PBkH) $(SATBkH) $(CMMNUH) $(STCHTH)

# compile command


$(DIR)/test.o: $(DIR)/test.cpp $(MH)
	$(CC) -c $(DIR)/test.cpp -o $@ $(MINC) $(SW)

# what a scenario reduction costs on the investment problem- - - - - - - - - -
# the reduction is asked of ScenarioReductionSolver, which only this tester
# links

SRSkSDR = ../../ScenarioReductionSolver
include $(SRSkSDR)/makefile-s

reduction: SW = $(SW_RELEASE)
reduction: $(DIR)/TSSB_reduction_test

$(DIR)/TSSB_reduction_test: $(MOBJ) $(SRSkOBJ) $(DIR)/test_reduction.o
	$(CC) -o $@ $(DIR)/test_reduction.o $(MOBJ) $(SRSkOBJ) $(MLIB) \
	      $(SRSkLIB) $(SW)

$(DIR)/test_reduction.o: $(DIR)/test_reduction.cpp $(MH) $(SRSkH)
	$(CC) -c $(DIR)/test_reduction.cpp -o $@ $(MINC) $(SRSkINC) $(SW)

# the tester the batches-scenred batteries of the other suites run on the
# instances their generators write: it reads whatever Block the file holds,
# hence the Block of those instances and the :MILPSolver of the
# configuration have to be among the modules included above

scenred: SW = $(SW_RELEASE)
scenred: $(DIR)/TSSB_scenred_test

$(DIR)/TSSB_scenred_test: $(MOBJ) $(SRSkOBJ) $(DIR)/test_scenred.o
	$(CC) -o $@ $(DIR)/test_scenred.o $(MOBJ) $(SRSkOBJ) $(MLIB) \
	      $(SRSkLIB) $(SW)

$(DIR)/test_scenred.o: $(DIR)/test_scenred.cpp $(MH) $(SRSkH)
	$(CC) -c $(DIR)/test_scenred.cpp -o $@ $(MINC) $(SRSkINC) $(SW)

# the generators of the instances of batch-mmcf, batch-planning and
# batch-sat - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
# each writes a TwoStageStochasticBlock whose scenarios are a Block of the
# modules included above

generators: SW = $(SW_RELEASE)
generators: $(DIR)/mmcf_tssb_gen $(DIR)/planning_stochastic_gen \
	    $(DIR)/sat_stochastic_gen

$(DIR)/mmcf_tssb_gen: $(MOBJ) $(DIR)/mmcf_tssb_gen.o
	$(CC) -o $@ $(DIR)/mmcf_tssb_gen.o $(MOBJ) $(MLIB) $(SW)

$(DIR)/mmcf_tssb_gen.o: $(DIR)/mmcf_tssb_gen.cpp $(MH)
	$(CC) -c $(DIR)/mmcf_tssb_gen.cpp -o $@ $(MINC) $(SW)

$(DIR)/planning_stochastic_gen: $(MOBJ) $(DIR)/planning_stochastic_gen.o
	$(CC) -o $@ $(DIR)/planning_stochastic_gen.o $(MOBJ) $(MLIB) $(SW)

$(DIR)/planning_stochastic_gen.o: $(DIR)/planning_stochastic_gen.cpp $(MH)
	$(CC) -c $(DIR)/planning_stochastic_gen.cpp -o $@ $(MINC) $(SW)

$(DIR)/sat_stochastic_gen: $(MOBJ) $(DIR)/sat_stochastic_gen.o
	$(CC) -o $@ $(DIR)/sat_stochastic_gen.o $(MOBJ) $(MLIB) $(SW)

$(DIR)/sat_stochastic_gen.o: $(DIR)/sat_stochastic_gen.cpp $(MH)
	$(CC) -c $(DIR)/sat_stochastic_gen.cpp -o $@ $(MINC) $(SW)

.PHONY: reduction scenred generators

clean::
	rm -f $(DIR)/TSSB_reduction_test $(DIR)/TSSB_scenred_test
	rm -f $(DIR)/mmcf_tssb_gen $(DIR)/planning_stochastic_gen \
	      $(DIR)/sat_stochastic_gen

############################ End of makefile #################################
