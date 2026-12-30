##############################################################################
################################ makefile ####################################
##############################################################################
#                                                                            #
#   makefile of test (for BinaryKnapsackBlock and DPBinaryKnapsackSolver)    #
#                                                                            #
#                              Antonio Frangioni                             #
#                          Dipartimento di Informatica                       #
#                              Universita' di Pisa                           #
#                                                                            #
##############################################################################

# module name
NAME = BinaryKnapsackBlock_test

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

# BKBlock
BKBkSDR = ../../BinaryKnapsackBlock
include $(BKBkSDR)/makefile-c

# define input macros for MILPSolver complete makefile, then include it
# use the makefile-s version since the SMS++ stuff has been defined already
MILPSSDR = $(BKBkSDR)/../MILPSolver
include $(MILPSSDR)/makefile-s

# BranchAndXSolver, likewise: the SMS++ stuff is defined already
BAXSLVSDR = $(BKBkSDR)/../BranchAndXSolver
include $(BAXSLVSDR)/makefile-s

# main module (linking phase) - - - - - - - - - - - - - - - - - - - - - - - -

# object files
MOBJ =  $(BKBkOBJ) $(MILPSOBJ) $(BAXSLVOBJ) $(CMMNUOBJ)

# libraries
MLIB =  $(BKBkLIB) $(MILPSLIB) $(BAXSLVLIB)

# the objects of the modules as their shared libraries, with the classes
# that wrap an external library in their plugins, as the makefile-c of a
# module has them [see SMSppSOlib in lib/makefile-shared of SMS++]
$(eval $(call SMSppSOlib,M))

$(DIR)/$(NAME): $(MOBJ) $(DIR)/test.o
	$(CC) -o $(DIR)/$(NAME) $(DIR)/test.o $(MOBJ) $(MLIB) $(SW)

# dependencies: every .o from its .cpp + every recursively included .h- - - -

# include directives
MINC =  $(BKBkINC) $(MILPSINC) $(BAXSLVINC) $(CMMNUINC)

# includes
MH =    $(BKBkH) $(MILPSH) $(BAXSLVH) $(CMMNUH)

# compile command


$(DIR)/test.o: $(DIR)/test.cpp $(MH)
	$(CC) -c $*.cpp -o $@ $(MINC) $(SW)

############################ End of makefile #################################
