##############################################################################
################################ makefile ####################################
##############################################################################
#                                                                            #
#   makefile of test (for the convex MIQP of a :MILPSolver)                  #
#                                                                            #
##############################################################################

# module name
NAME = MILPSolver_ConvexMIQP_test

# basic directory
DIR = .

# common stuff
TSTROOT = ../..
include ../../makefile_common

# define & include the necessary modules- - - - - - - - - - - - - - - - - - -
# if a module is not used in the current configuration, just comment out the
# corresponding include line
# each module outputs some macros to be used here:
# *OBJ is the final object(s) / library
# *LIB is the external libraries + -L< libdirs >
# *H   is the list of all include files
# *INC is the -I< include directories >

# define input macros for SMS++ complete makefile, then include it
SMS++SDR = ../../../SMS++
include $(SMS++SDR)/lib/makefile-c

# MILPSolver
MILPSSDR = ../../../MILPSolver
include $(MILPSSDR)/makefile-s

# BranchAndXSolver, likewise: the SMS++ stuff is defined already
BAXSLVSDR = ../../../BranchAndXSolver
include $(BAXSLVSDR)/makefile-s

# main module (linking phase) - - - - - - - - - - - - - - - - - - - - - - - -

# object files
MOBJ =  $(SMS++OBJ) $(MILPSOBJ) $(BAXSLVOBJ) $(CMMNUOBJ)

# libraries
MLIB =  $(SMS++LIB) $(MILPSLIB) $(BAXSLVLIB)

$(DIR)/$(NAME): $(DIR)/test.o $(MOBJ)
	$(CC) -o $(DIR)/$(NAME) $^ $(MLIB) $(SW)

# dependencies: every .o from its .cpp + every recursively included .h- - -

# include directives
MINC =  $(SMS++INC) $(MILPSINC) $(BAXSLVINC) $(CMMNUINC)

# includes
MH =    $(SMS++H) $(MILPSH) $(BAXSLVH) $(CMMNUH)

# compile command

$(DIR)/test.o: $(DIR)/test.cpp $(MH)
	$(CC) -c $(DIR)/test.cpp -o $@ $(MINC) $(SW)

############################ End of makefile #################################
