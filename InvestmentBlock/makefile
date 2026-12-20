##############################################################################
################################ makefile ####################################
##############################################################################
#                                                                            #
#   makefile of test (for InvestmentBlock)                                   #
#                                                                            #
#                              Antonio Frangioni                             #
#                          Dipartimento di Informatica                       #
#                              Universita' di Pisa                           #
#                                                                            #
##############################################################################

# module name
NAME = IB_test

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

# define input macros for InvestmentBlock complete makefile, then include it
InvsBkSDR = ../../InvestmentBlock
include $(InvsBkSDR)/makefile-c

# the Blocks the inner Block of an InvestmentBlock is made of, which it
# reaches polymorphically and this program names: UCBlock, SDDPBlock (with
# StochasticBlock) and the basic makefile of TwoStageStochasticBlock, since
# StochasticBlock comes with SDDPBlock already
UCBckDIR = ../../UCBlock
include $(UCBckDIR)/lib/makefile
SDDPBkSDR = ../../SDDPBlock
include $(SDDPBkSDR)/makefile-s
TSSBkSDR = ../../TwoStageStochasticBlock
include $(TSSBkSDR)/makefile

# define input macros for BundleSolver makefile, then include it
BNDSLVSDR = ../../BundleSolver
include $(BNDSLVSDR)/makefile-s

# define input macros for LagrangianDualSolver makefile, then include it
LgDSLVSDR = ../../LagrangianDualSolver
include $(LgDSLVSDR)/makefile

# not necessary, BundleSolver does that already
# MILPSolver
#MILPSSDR = ../../MILPSolver
#include $(MILPSSDR)/makefile-c

# main module (linking phase) - - - - - - - - - - - - - - - - - - - - - - - -

# object files
MOBJ =  $(BNDSLVOBJ) $(LgDSLVOBJ) $(InvsBkOBJ) $(UCBckOBJ) $(SDDPBkOBJ) \
	$(TSSBkOBJ) $(CMMNUOBJ)

# libraries
MLIB =  $(BNDSLVLIB) $(LgDSLVLIB) $(InvsBkLIB) $(UCBckLIB) $(SDDPBkLIB) \
	$(TSSBkLIB)

# the objects of the modules as their shared libraries, with the classes
# that wrap an external library in their plugins, as the makefile-c of a
# module has them [see SMSppSOlib in lib/makefile-shared of SMS++]
$(eval $(call SMSppSOlib,M))

$(DIR)/$(NAME): $(MOBJ) $(DIR)/test.o
	$(CC) -o $(DIR)/$(NAME) $^ $(MLIB) $(SW)

# dependencies: every .o from its .cpp + every recursively included .h- - - -

# include directives
MINC =  $(BNDSLVINC) $(LgDSLVINC) $(InvsBkINC) $(UCBckINC) $(SDDPBkINC) \
	$(TSSBkINC) $(CMMNUINC)

# includes
MH =    $(BNDSLVH) $(LgDSLVH) $(InvsBkH) $(UCBckH) $(SDDPBkH) $(TSSBkH) \
	$(CMMNUH)

# compile command


$(DIR)/test.o: $(DIR)/test.cpp $(MH)
	$(CC) -c $(DIR)/test.cpp -o $@ $(MINC) $(SW)

############################ End of makefile #################################
