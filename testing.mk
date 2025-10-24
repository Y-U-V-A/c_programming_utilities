
#  ███    ███  █████  ██   ██ ███████ ███████ ██ ██      ███████ 
#  ████  ████ ██   ██ ██  ██  ██      ██      ██ ██      ██      
#  ██ ████ ██ ███████ █████   █████   █████   ██ ██      █████   
#  ██  ██  ██ ██   ██ ██  ██  ██      ██      ██ ██      ██      
#  ██      ██ ██   ██ ██   ██ ███████ ██      ██ ███████ ███████ 
#                                                                
#  

MAKE_DIR=$(shell which make 2>/dev/null)                                                              
ifeq ($(MAKE_DIR),)
	$(error "make not found in this device")
endif

CLANG_DIR=$(shell which clang 2>/dev/null)
ifeq ($(CLANG_DIR),)
	$(error "clang not found in this device")
endif


ifeq ($(OS),Windows_NT)
	PLATFORM=windows
else
	UNAME=$(shell uname)
	ifeq ($(UNAME),Linux)
		PLATFORM=linux
	else
		$(error "platform not supported")
	endif
endif

ifeq ($(PLATFORM),windows)

	ifeq ($(PROCESSOR_ARCHITEW6432),AMD64)
		MACHINE_ARCH=-m64
	else ifeq ($(PROCESSOR_ARCHITECTURE),AMD64)
		MACHINE_ARCH=-m64
	else ifeq ($(PROCESSOR_ARCHITECTURE),x86)
		MACHINE_ARCH=-m32
	else
		$(error "machine arch not supported")
	endif

	RMDIR=@if exist "$(1)" rmdir /Q /S "$(1)"
	MKDIR=@if not exist "$(1)" mkdir "$(1)"
	EXTENSION=.exe
	SHELL=cmd.exe
	LIBS=
endif

ifeq ($(PLATFORM),linux)

	ARCH=$(shell uname -m)
	ifeq ($(ARCH),x86_64)
		MACHINE_ARCH=-m64
	else ifeq ($(ARCH),i386)
		MACHINE_ARCH=-m32
	else
		$(error "machine arch not supported")
	endif

	RMDIR=@rm -r "$(1)"
	MKDIR=@mkdir -p "$(1)"
	EXTENSION=
	LIBS=-lrt
endif

#format $(call GET_FILES,dirs,%file_extension)
GET_FILES=$(foreach DIR,$(1),\
				$(foreach THING,$(wildcard $(DIR)/*),\
					$(if $(wildcard $(THING)/*),$(call GET_FILES,$(THING),$(2)),\
						$(if $(filter $(2),$(THING)),$(THING))\
					)\
				)\
			)


#bin_dir
BIN=bin
#bin_int_dir
BIN_INT=bin_int/$(PLATFORM)


CFILES=$(strip $(call GET_FILES,src,%.c))
OFILES=$(patsubst %.c,$(BIN_INT)/%.o,$(CFILES))
DFILES=$(patsubst %.c,$(BIN_INT)/%.d,$(CFILES))
HFILES=$(strip $(call GET_FILES,src,%.h))
INCLUDE_FLAGS=$(sort $(foreach K,$(HFILES),-I$(dir $(K))))


#compiler
CC=clang
#C_version
C_VERSION=-std=gnu11
#debug flags
DEBUG_FLAGS=-O0 -g -fsanitize=address
#compiler flags
CFLAGS=-c -Wall -Wextra -MMD  -Wno-unused-parameter $(DEBUG_FLAGS) $(C_VERSION) $(MACHINE_ARCH) $(INCLUDE_FLAGS)
#linker flags
LFLAGS=$(DEBUG_FLAGS) $(C_VERSION) $(MACHINE_ARCH)


TARGET=$(BIN)/utils_testing$(EXTENSION)


run:$(TARGET)
	@echo "running..."
	@$(TARGET)

$(TARGET):create_dirs $(OFILES)
	@echo "linking..."
	@$(CC) $(LFLAGS) $(OFILES) $(LIBS) -o $(TARGET)

create_dirs:
	@$(call MKDIR,$(BIN))
	@$(call MKDIR,$(BIN_INT))

$(BIN_INT)/%.o:%.c
	@$(call MKDIR,$(dir $@))
	@$(CC) $(CFLAGS) $< -o $@
	@echo "compiled $<"

clean:
	$(call RMDIR,$(BIN))
	$(call RMDIR,$(BIN_INT))
	$(call RMDIR,.cache)

info:
	@echo "PLATFORM=$(PLATFORM)"
	@echo "MACHINE_ARCH=$(MACHINE_ARCH)"
	@echo "BIN=$(BIN)"
	@echo "BIN_INT=$(BIN_INT)"
	@echo "CFILES=$(CFILES)"
	@echo "DFILES=$(DFILES)"
	@echo "OFILES=$(OFILES)"
	@echo "HFILES=$(HFILES)"
	@echo "CC=$(CC)"
	@echo "C_VERSION=$(C_VERSION)"
	@echo "CFLAGS=$(CFLAGS)"
	@echo "LFLAGS=$(LFLAGS)"
	@echo "TARGET=$(TARGET)"