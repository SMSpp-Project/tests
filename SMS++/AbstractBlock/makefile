##############################################################################
################################ makefile ####################################
##############################################################################
#                                                                            #
#   makefile of test (for LagrangianDualSolver_Box)                          #
#                                                                            #
#                              Antonio Frangioni                             #
#                          Dipartimento di Informatica                       #
#                              Universita' di Pisa                           #
#                                                                            #
##############################################################################

# module name: the tester of LagrangianDualSolver on the box-structured
# Block; the other three are built with "make mirror", "make readwrite" and
# "make bds"
NAME = LagrangianDualSolver_Box_test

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

# BundleSolver
BNDSLVSDR = ../../../BundleSolver
include $(BNDSLVSDR)/makefile-s

# not necessary, BundleSolver does that already
# MILPSolver
#MILPSSDR = ../../../MILPSolver
#include $(MILPSSDR)/makefile-c

# LagrangianDualSolver
LgDSLVSDR = ../../../LagrangianDualSolver
include $(LgDSLVSDR)/makefile

# BinaryKnapsackBlock, one of the two Block the copy is made of, for the
# tester of AbstractBlock::mirror() alone
BKBckSDR = ../../../BinaryKnapsackBlock
include $(BKBckSDR)/makefile

# BendersDecompositionSolver, for the tester of the Benders decomposition
# alone
BnDSLVSDR = ../../../BendersDecompositionSolver
include $(BnDSLVSDR)/makefile

# main module (linking phase) - - - - - - - - - - - - - - - - - - - - - - - -

# object files
MOBJ =  $(BNDSLVOBJ) $(LgDSLVOBJ) $(SMS++OBJ) $(CMMNUOBJ)

# libraries
# note the --force_link, that is used to ensure that BoxSolver (which is
# never explicitly mentioned in test.cpp if SMSpp_ensure_load() is not
# called) is properly linked with the final executable and therefore
# appears in the Solver factory. The ugly C++ mangled name may not be
# portable: if this does not work on your system run
#
#    nm libSMS++.a -j | grep BoxSolver
#
# in wherever folder libSMS++.a lives (typically SMS++/lib in the root
# umbrella folder) and use one of the many names that will come out of
# it. Be aware, though, that not all names may work and you may get a
#
#    what(): BoxSolver not present in Solver factory
#
# error, so a bit of experiment may be required. If this is too complicated
# or does not work, uncomment SMSpp_ensure_load() and be sure that
# BoxSolver.h is #include-d in test.cpp
MLIB =  $(BNDSLVLIB) $(LgDSLVLIB) $(SMS++LIB) \
	--force-link=__ZTVN17SMSpp_di_unipi_it9BoxSolverE

# the objects of the modules as their shared libraries, with the classes
# that wrap an external library in their plugins, as the makefile-c of a
# module has them [see SMSppSOlib in lib/makefile-shared of SMS++]
$(eval $(call SMSppSOlib,M))

$(DIR)/$(NAME): $(MOBJ) $(DIR)/test_box.o
	$(CC) -o $(DIR)/$(NAME) $^ $(MLIB) $(SW)

# dependencies: every .o from its .cpp + every recursively included .h- - - -

# include directives
MINC =  $(SMS++INC) $(BNDSLVINC) $(LgDSLVINC) $(CMMNUINC)

# includes
MH =    $(SMS++H) $(BNDSLVH) $(LgDSLVH) $(CMMNUH)

# compile command


$(DIR)/test_box.o: $(DIR)/test_box.cpp $(MH)
	$(CC) -c $(DIR)/test_box.cpp -o $@ $(MINC) $(SW)

# the other three testers posed on the same Block - - - - - - - - - - - - - -

mirror: SW = $(SW_RELEASE)
mirror: $(DIR)/AbstractBlock_mirror_test

readwrite: SW = $(SW_RELEASE)
readwrite: $(DIR)/AbstractBlock_readwrite_test

bds: SW = $(SW_RELEASE)
bds: $(DIR)/AbstractBlock_BDS_test

$(DIR)/AbstractBlock_mirror_test: $(MOBJ) $(BKBckOBJ) $(DIR)/test_mirror.o
	$(CC) -o $@ $(DIR)/test_mirror.o $(MOBJ) $(BKBckOBJ) $(MLIB) \
	      $(BKBckLIB) $(SW)

$(DIR)/AbstractBlock_readwrite_test: $(MOBJ) $(DIR)/test_readwrite.o
	$(CC) -o $@ $(DIR)/test_readwrite.o $(MOBJ) $(MLIB) $(SW)

$(DIR)/AbstractBlock_BDS_test: $(MOBJ) $(BnDSLVOBJ) $(DIR)/test_bds.o
	$(CC) -o $@ $(DIR)/test_bds.o $(BnDSLVOBJ) $(MOBJ) $(MLIB) $(SW)

$(DIR)/test_mirror.o: $(DIR)/test_mirror.cpp $(MH) $(BKBckH)
	$(CC) -c $(DIR)/test_mirror.cpp -o $@ $(MINC) $(BKBckINC) $(SW)

$(DIR)/test_readwrite.o: $(DIR)/test_readwrite.cpp $(MH)
	$(CC) -c $(DIR)/test_readwrite.cpp -o $@ $(MINC) $(SW)

$(DIR)/test_bds.o: $(DIR)/test_bds.cpp $(MH) $(BnDSLVH)
	$(CC) -c $(DIR)/test_bds.cpp -o $@ $(MINC) $(BnDSLVINC) $(SW)

.PHONY: mirror readwrite bds

clean::
	rm -f $(DIR)/AbstractBlock_mirror_test \
	      $(DIR)/AbstractBlock_readwrite_test \
	      $(DIR)/AbstractBlock_BDS_test

############################ End of makefile #################################
