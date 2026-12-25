##############################################################################
################################ makefile ####################################
##############################################################################
#                                                                            #
#   makefile of the testers of BundleSolver with BDMinQuadSolver             #
#                                                                            #
#                              Antonio Frangioni                             #
#                                Donato Meoli                                #
#                          Dipartimento di Informatica                       #
#                              Universita' di Pisa                           #
#                                                                            #
##############################################################################

# module name: the tester of bit 2 of intFrcLstSS; the other three are built
# with "make cutoff_frc", "make cutoff_gap" and "make reeval_shf"
NAME = center_reeval_test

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

# core SMS++
SMS++SDR = ../../SMS++
include $(SMS++SDR)/lib/makefile-inc

# BundleSolver, which includes MILPSolver, whose HiGHSMILPSolver solves the
# inner Block of center_reeval_shf_test
BNDSLVSDR = ../../BundleSolver
include $(BNDSLVSDR)/makefile-s

# BDMinQuadSolver, the Solver of the master of all the testers
BDMQSkSDR = ../../BDMinQuadSolver
include $(BDMQSkSDR)/makefile-s

# main module (linking phase) - - - - - - - - - - - - - - - - - - - - - - - -

# object files
MOBJ =  $(BDMQSkOBJ) $(BNDSLVOBJ) $(SMS++OBJ)

# libraries
MLIB =  $(BDMQSkLIB) $(BNDSLVLIB) $(SMS++LIB)

# the objects of the modules as their shared libraries, with the classes
# that wrap an external library in their plugins, as the makefile-c of a
# module has them [see SMSppSOlib in lib/makefile-shared of SMS++]
$(eval $(call SMSppSOlib,M))

$(DIR)/$(NAME): $(MOBJ) $(DIR)/test_center_reeval.o
	$(CC) -o $(DIR)/$(NAME) $^ $(MLIB) $(SW)

# dependencies: every .o from its .cpp + every recursively included .h- - - -

# include directives
MINC =  $(SMS++INC) $(BNDSLVINC) $(BDMQSkINC)

# includes
MH =    $(SMS++H) $(BNDSLVH) $(BDMQSkH)

# compile command

$(DIR)/test_center_reeval.o: $(DIR)/test_center_reeval.cpp $(MH)
	$(CC) -c $(DIR)/test_center_reeval.cpp -o $@ $(MINC) $(SW)

# the other three testers - - - - - - - - - - - - - - - - - - - - - - - - - -

cutoff_frc: SW = $(SW_RELEASE)
cutoff_frc: $(DIR)/cutoff_frc_test

cutoff_gap: SW = $(SW_RELEASE)
cutoff_gap: $(DIR)/cutoff_gap_test

reeval_shf: SW = $(SW_RELEASE)
reeval_shf: $(DIR)/center_reeval_shf_test

$(DIR)/cutoff_frc_test: $(MOBJ) $(DIR)/test_cutoff_frc.o
	$(CC) -o $@ $(DIR)/test_cutoff_frc.o $(MOBJ) $(MLIB) $(SW)

$(DIR)/cutoff_gap_test: $(MOBJ) $(DIR)/test_cutoff_gap.o
	$(CC) -o $@ $(DIR)/test_cutoff_gap.o $(MOBJ) $(MLIB) $(SW)

$(DIR)/center_reeval_shf_test: $(MOBJ) $(DIR)/test_center_reeval_shf.o
	$(CC) -o $@ $(DIR)/test_center_reeval_shf.o $(MOBJ) $(MLIB) $(SW)

$(DIR)/test_cutoff_frc.o: $(DIR)/test_cutoff_frc.cpp $(MH)
	$(CC) -c $(DIR)/test_cutoff_frc.cpp -o $@ $(MINC) $(SW)

$(DIR)/test_cutoff_gap.o: $(DIR)/test_cutoff_gap.cpp $(MH)
	$(CC) -c $(DIR)/test_cutoff_gap.cpp -o $@ $(MINC) $(SW)

$(DIR)/test_center_reeval_shf.o: $(DIR)/test_center_reeval_shf.cpp $(MH)
	$(CC) -c $(DIR)/test_center_reeval_shf.cpp -o $@ $(MINC) $(SW)

.PHONY: cutoff_frc cutoff_gap reeval_shf

clean::
	rm -f $(DIR)/cutoff_frc_test $(DIR)/cutoff_gap_test \
	      $(DIR)/center_reeval_shf_test

############################ End of makefile #################################
