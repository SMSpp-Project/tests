##############################################################################
################################ makefile ####################################
##############################################################################
#                                                                            #
#   makefile of test (for CSPBlock)                                          #
#                                                                            #
#                                Donato Meoli                                #
#                         Dipartimento di Informatica                        #
#                             Universita' di Pisa                            #
#                                                                            #
##############################################################################

# module name
NAME = CSPBlock_test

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

# CSPBlock (which includes FlatZincCSPSolver)
CSPBkSDR = ../../CSPBlock
include $(CSPBkSDR)/makefile-s

# BundleSolver, which already includes MILPSolver
BNDSLVSDR = ../../BundleSolver
include $(BNDSLVSDR)/makefile-s

# LagrangianDualSolver; the plain makefile, since SMS++ and MILPSolver are
# already there, brought in by BundleSolver
LgDSLVSDR = ../../LagrangianDualSolver
include $(LgDSLVSDR)/makefile

# BDMinQuadSolver, the Solver of the master problem of BSPar-LD.txt
BDMQSkSDR = ../../BDMinQuadSolver
include $(BDMQSkSDR)/makefile-s

# BranchAndXSolver, the branch-and-bound of BSPar-LD.txt
BAXSLVSDR = ../../BranchAndXSolver
include $(BAXSLVSDR)/makefile

# main module (linking phase) - - - - - - - - - - - - - - - - - - - - - - - -

# object files
MOBJ =  $(CSPBkOBJ) $(BDMQSkOBJ) $(BNDSLVOBJ) $(LgDSLVOBJ) $(BAXSLVOBJ) \
	$(SMS++OBJ) $(CMMNUOBJ)

# libraries
MLIB =  $(CSPBkLIB) $(BDMQSkLIB) $(BNDSLVLIB) $(LgDSLVLIB) $(BAXSLVLIB) \
	$(SMS++LIB)

# the objects of the modules as their shared libraries, with the classes
# that wrap an external library in their plugins, as the makefile-c of a
# module has them [see SMSppSOlib in lib/makefile-shared of SMS++]
$(eval $(call SMSppSOlib,M))

$(DIR)/$(NAME): $(MOBJ) $(DIR)/test.o
	$(CC) -o $(DIR)/$(NAME) $^ $(MLIB) $(SW)

# dependencies: every .o from its .cpp + every recursively included .h- - - -

# include directives
MINC =  $(SMS++INC) $(CSPBkINC) $(BDMQSkINC) $(BNDSLVINC) $(LgDSLVINC) \
	$(BAXSLVINC) $(CMMNUINC)

# includes
MH =    $(SMS++H) $(CSPBkH) $(BDMQSkH) $(BNDSLVH) $(LgDSLVH) $(BAXSLVH) \
	$(CMMNUH)

# compile command

$(DIR)/test.o: $(DIR)/test.cpp $(MH)
	$(CC) -c $(DIR)/test.cpp -o $@ $(MINC) $(SW)

############################ End of makefile #################################
