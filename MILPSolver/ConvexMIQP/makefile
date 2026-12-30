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

# common_utils with the BranchAndXSolver, which prints the sources of their
# true solutions [see print_incumbent_sources() in common_utils.h], in an
# object of the suite, that of the root of the suites being without it
CMMNUBXOBJ = $(DIR)/common_utils.o

# object files
MOBJ =  $(SMS++OBJ) $(MILPSOBJ) $(BAXSLVOBJ) $(CMMNUBXOBJ)

# libraries
MLIB =  $(SMS++LIB) $(MILPSLIB) $(BAXSLVLIB)

# the objects of the modules as their shared libraries, with the classes
# that wrap an external library in their plugins, as the makefile-c of a
# module has them [see SMSppSOlib in lib/makefile-shared of SMS++]
$(eval $(call SMSppSOlib,M))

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

$(CMMNUBXOBJ): $(MH) $(TSTROOT)/common_utils.cpp
	$(CC) -c $(TSTROOT)/common_utils.cpp -o $@ $(MINC) \
	-DHAVE_BranchAndXSolver $(SW)

############################ End of makefile #################################
