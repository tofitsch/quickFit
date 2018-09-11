DEBUGFLAGS    = -g
OPTFLAGS      = -O2 -std=c++11 -Wno-deprecated
ifeq (debug,$(findstring debug,$(LIMITBUILD)))
OPT           = $(DEBUGFLAGS)
NOOPT         =
else
OPT           = $(OPTFLAGS)
NOOPT         =
endif

# Compiler and flags -----------------------------------------------------------
CC = g++

ROOTCFLAGS = $(shell root-config --cflags)
ROOTLIBS = $(shell root-config --libs --glibs)
ROOTINC = $(shell root-config --incdir)

CCFLAGS = -D STANDALONE $(ROOTCFLAGS) $(OPT) -Wall -fPIC
LIBS = $(ROOTLIBS) -l RooFit -lRooFitCore -l RooStats -l Minuit -l Foam -lMathMore \
       -lHistFactory -lXMLParser -lXMLIO -lNet -lSmatrix

ifeq ($(shell root-config --platform), macosx)
	BOOSTLIBS = -lboost_system-mt -lboost_filesystem-mt -lboost_program_options-mt -lboost_regex-mt
else
	BOOSTLIBS = -L/cvmfs/atlas.cern.ch/repo/ATLASLocalRootBase/x86_64/boost/boost-1.60.0-python2.7-x86_64-slc6-gcc49/boost-1.60.0-python2.7-x86_64-slc6-gcc49/lib/ -lboost_filesystem -lboost_program_options -lboost_regex -lboost_system
	BOOST_INC = -I/cvmfs/atlas.cern.ch/repo/ATLASLocalRootBase/x86_64/boost/boost-1.60.0-python2.7-x86_64-slc6-gcc49/boost-1.60.0-python2.7-x86_64-slc6-gcc49/include/
endif


# Library name -----------------------------------------------------------------
LIBNAME=quick
SONAME=lib$(LIBNAME).so

# Linker and flags -------------------------------------------------------------
LD = g++
ROOTLDFLAGS   = $(shell root-config --ldflags)
LDFLAGS       = $(ROOTLDFLAGS) $(OPT) -rdynamic -shared -fPIC 

# Dictionaries filename --------------------------------------------------------
DICTNAME=cintdictionary

# Directory structure ----------------------------------------------------------
SRC_DIR = src
INC_DIR = inc
LIB_DIR = lib
PROG_DIR = app
EXE_DIR = bin
OBJ_DIR = obj


# Useful shortcuts -------------------------------------------------------------
SRCS = $(notdir $(shell ls $(SRC_DIR)/*.cxx|grep -v $(DICTNAME) ))
SRCS += $(DICTNAME).cxx
OBJS = $(SRCS:.cxx=.o)
PROGS = $(notdir $(wildcard ${PROG_DIR}/*.cxx)) 
EXES = $(PROGS:.cxx=)
DEPS = $(OBJS:.o=.d)

# Classes with dicts -----------------------------------------------------------
HEADERS = $(shell grep -l ClassDef ${INC_DIR}/*.h)
DICTHDRS = $(notdir $(HEADERS))

#Makefile Rules ---------------------------------------------------------------
.PHONY: clean dirs dict obj lib exe

all: dirs dict obj lib exe

#---------------------------------------

dirs:
	@mkdir -p $(OBJ_DIR)
	@mkdir -p $(LIB_DIR)
	@mkdir -p $(EXE_DIR)

#---------------------------------------

dict: dirs 

obj: dict 

$(OBJ_DIR)/%.o : $(SRC_DIR)/%.cxx
	@echo "Compiling $@"
	@$(CC) $(CCFLAGS) -I $(INC_DIR) -c $< -MD -o $@

$(SRC_DIR)/$(DICTNAME).cxx : $(HEADERS) $(INC_DIR)/LinkDef.h
	@echo "Creating $@"
	@rootcling -f $(SRC_DIR)/$(DICTNAME).cxx -c -p -s lib/$(DICTNAME) -I$(INC_DIR) -I$(ROOTINC) $(DICTHDRS) $(INC_DIR)/LinkDef.h

$(OBJ_DIR)/$(DICTNAME).o : $(SRC_DIR)/$(DICTNAME).cxx
	@echo "Compiling $@"
	@$(CC) $(CCFLAGS) -I $(INC_DIR) -c $(SRC_DIR)/$(DICTNAME).cxx -MD -o $@
#---------------------------------------

-include $(addprefix $(OBJ_DIR)/,$(DEPS))
lib: dirs ${LIB_DIR}/$(SONAME)
${LIB_DIR}/$(SONAME):$(addprefix $(OBJ_DIR)/,$(OBJS))
		@echo "Linking $@"
		@$(LD) $(LDFLAGS) $(addprefix $(OBJ_DIR)/,$(OBJS)) $(SOFLAGS) -o $@ $(LIBS)

#---------------------------------------

exe: $(addprefix $(EXE_DIR)/,$(EXES))
$(addprefix $(EXE_DIR)/,$(EXES)) : $(addprefix $(PROG_DIR)/,$(PROGS)) ${LIB_DIR}/$(SONAME)
	@echo "Linking $@"
	@$(CC) $< -o $@ $(CCFLAGS) -L $(LIB_DIR) -l $(LIBNAME) $(LIBS) $(BOOSTLIBS) -I $(INC_DIR) $(BOOST_INC)


#---------------------------------------

clean:
	@rm -rf $(SRC_DIR)/$(DICTNAME).cxx
	@rm -rf $(OBJ_DIR) 
	@rm -rf $(EXE_DIR)
	@rm -rf $(LIB_DIR)

#---------------------------------------
