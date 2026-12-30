##############################################################################
################################ makefile ####################################
##############################################################################
#                                                                            #
#   makefile of test (for BendersBFunction)                                  #
#                                                                            #
#                              Antonio Frangioni                             #
#                          Dipartimento di Informatica                       #
#                              Universita' di Pisa                           #
#                                                                            #
##############################################################################

# module name
NAME = BendersBFunction_test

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

# MCFBlock
MCFBkSDR = ../../../MCFBlock
include $(MCFBkSDR)/makefile-s

# MCFClass, needed by MCFClassSolver and by the MCF solver of cwl-mcf
# this has to be before BundleSolver because there are two definitions of
# OPTstuff, but the one in MCFClass lacks OPTvect.h that is needed by
# the NDOstuff in BundleSolver
MCFC_NO_PATHS = 0
libMCFClDIR = ../../../MCFClassSolver/MCFClass
include $(libMCFClDIR)/lib/makefile-inc

# MCFClassSolver, assuming all dependencies (SMS++, MCFBlock, MCFClass) are
# there already
MCFCSSDR = ../../../MCFClassSolver
include $(MCFCSSDR)/makefile

# BundleSolver, which already includes MILPSolver
BNDSLVSDR = ../../../BundleSolver
include $(BNDSLVSDR)/makefile-s

# main module (linking phase) - - - - - - - - - - - - - - - - - - - - - - - -

# object files
MOBJ =  $(BNDSLVOBJ) $(MCFBkOBJ) $(SMS++OBJ) $(CMMNUOBJ)

# libraries
MLIB =  $(BNDSLVLIB) $(MCFBkLIB) $(SMS++LIB)

# the objects of the modules as their shared libraries, with the classes
# that wrap an external library in their plugins, as the makefile-c of a
# module has them [see SMSppSOlib in lib/makefile-shared of SMS++]
$(eval $(call SMSppSOlib,M))

$(DIR)/$(NAME): $(MOBJ) $(MCFCSOBJ) $(libMCFClOBJ) $(DIR)/test.o \
	$(DIR)/cwl-mcf/cwl-mcf.o
	$(CC) -o $(DIR)/$(NAME) $^ $(MLIB) $(libMCFClLIB) $(SW)

# dependencies: every .o from its .cpp + every recursively included .h- - - -

# include directives
MINC =  $(SMS++INC) $(MCFBkINC) $(BNDSLVINC) $(CMMNUINC)

# includes
MH =    $(SMS++H) $(MCFBkH) $(BNDSLVH) $(CMMNUH)

# compile command

$(DIR)/test.o: $(DIR)/test.cpp $(DIR)/cwl-mcf/cwl-mcf.h \
	$(DIR)/CWLAbstractBlockBuilder.h $(MH) $(MCFCSH)
	$(CC) -c $(DIR)/test.cpp -o $@ $(MINC) $(MCFCSINC) $(libMCFClINC) \
	$(SW)

$(DIR)/cwl-mcf/cwl-mcf.o: $(DIR)/cwl-mcf/cwl-mcf.cpp \
	$(DIR)/cwl-mcf/cwl-mcf.h $(libMCFClH)
	$(CC) -c $(DIR)/cwl-mcf/cwl-mcf.cpp -o $@ $(libMCFClINC) $(SW)

# the other tester posed on the same Function- - - - - - - - - - - - - - - - -

linearization: SW = $(SW_RELEASE)
linearization: $(DIR)/BendersBFunction_linearization_test

$(DIR)/BendersBFunction_linearization_test: $(MOBJ) \
	$(DIR)/test_linearization.o
	$(CC) -o $@ $(DIR)/test_linearization.o $(MOBJ) $(MLIB) $(SW)

$(DIR)/test_linearization.o: $(DIR)/test_linearization.cpp $(MH)
	$(CC) -c $(DIR)/test_linearization.cpp -o $@ $(MINC) $(SW)

.PHONY: linearization

clean::
	rm -f $(DIR)/cwl-mcf/cwl-mcf.o \
	      $(DIR)/BendersBFunction_linearization_test

############################ End of makefile #################################
