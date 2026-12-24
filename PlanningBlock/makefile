##############################################################################
################################ makefile ####################################
##############################################################################
#                                                                            #
#   makefile of test (for PlanningBlock)                                     #
#                                                                            #
#                              Antonio Frangioni                             #
#                          Dipartimento di Informatica                       #
#                              Universita' di Pisa                           #
#                                                                            #
##############################################################################

# module name
NAME = PlanningBlock_test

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
include $(SMS++SDR)/lib/makefile-inc

# PlanningBlock, with MCFBlock
PBkSDR = ../../PlanningBlock
include $(PBkSDR)/makefile-s

# BundleSolver, with MILPSolver
BNDSLVSDR = ../../BundleSolver
include $(BNDSLVSDR)/makefile-s

# LagrangianDualSolver
LgDSLVSDR = ../../LagrangianDualSolver
include $(LgDSLVSDR)/makefile

# BendersDecompositionSolver
BnDSLVSDR = ../../BendersDecompositionSolver
include $(BnDSLVSDR)/makefile

# BranchAndXSolver
BAXSLVSDR = ../../BranchAndXSolver
include $(BAXSLVSDR)/makefile

# MCFClass, needed by MCFClassSolver
MCFC_NO_PATHS = 0
libMCFClDIR = ../../MCFClassSolver/MCFClass
include $(libMCFClDIR)/lib/makefile-inc

# MCFClassSolver, assuming all dependencies (SMS++, MCFBlock, MCFClass) are
# there already
MCFCSSDR = ../../MCFClassSolver
include $(MCFCSSDR)/makefile

# main module (linking phase) - - - - - - - - - - - - - - - - - - - - - - - -

# object files, each module before those it depends on, to which its
# library is linked [see SMSppSOlib in lib/makefile-shared of SMS++]
MOBJ =  $(MCFCSOBJ) $(libMCFClOBJ) $(BNDSLVOBJ) $(LgDSLVOBJ) \
	$(BnDSLVOBJ) $(BAXSLVOBJ) $(PBkOBJ) $(SMS++OBJ) $(CMMNUOBJ)

# libraries
MLIB =  $(BNDSLVLIB) $(LgDSLVLIB) $(BAXSLVLIB) $(PBkLIB) $(SMS++LIB) \
	$(libMCFClLIB)

# the objects of the modules as their shared libraries, with the classes
# that wrap an external library in their plugins, as the makefile-c of a
# module has them [see SMSppSOlib in lib/makefile-shared of SMS++]
$(eval $(call SMSppSOlib,M))

$(DIR)/$(NAME): $(MOBJ) $(DIR)/test.o
	$(CC) -o $(DIR)/$(NAME) $^ $(MLIB) $(SW)

# dependencies: every .o from its .cpp + every recursively included .h- - - -

# include directives
MINC =  $(SMS++INC) $(BNDSLVINC) $(LgDSLVINC) $(BnDSLVINC) $(BAXSLVINC) \
	$(PBkINC) $(MCFCSINC) $(libMCFClINC) $(CMMNUINC)

# includes
MH =    $(SMS++H) $(BNDSLVH) $(LgDSLVH) $(BnDSLVH) $(BAXSLVH) $(PBkH) \
	$(MCFCSH) $(CMMNUH)

$(DIR)/test.o: $(DIR)/test.cpp $(MH)
	$(CC) -c $(DIR)/test.cpp -o $@ $(MINC) $(SW)

############################ End of makefile #################################
