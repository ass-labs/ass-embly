ifeq ($(OS),Windows_NT)
    HOST := win
else
    HOST := $(if $(filter Darwin,$(shell uname -s)),mac,linux)
endif

PLATFORM ?= $(HOST)

ifeq ($(origin CC),default)
    CC := gcc
endif

ifeq ($(OS),Windows_NT)
    ifeq ($(origin CMD_SHELL),undefined)
        ifeq ($(MSYSTEM),)
            CMD_SHELL := 1
        endif
    endif
endif

ifdef CMD_SHELL
    SHELL := cmd.exe
    winpath = $(subst /,\,$(patsubst %/,%,$1))
    MKDIR = if not exist "$(call winpath,$1)" mkdir "$(call winpath,$1)"
    RMDIR = if exist "$(call winpath,$1)" rmdir /s /q "$(call winpath,$1)"
    RUN = $(call winpath,$1)
else
    MKDIR = mkdir -p $1
    RMDIR = rm -rf $1
    RUN = ./$1
endif

LDLIBS := -lm
EXE :=

ifeq ($(PLATFORM),win)
    EXE := .exe
    LDFLAGS += -static
    LDLIBS += -lshlwapi
endif

OUT_FILE  := assm
SRC_DIR   := src
BUILD_DIR := build/$(PLATFORM)
OBJ_DIR   := obj/$(PLATFORM)

# Standalone: use own deps/. From a parent project: DEPS_ROOT is passed in.
ifeq ($(origin DEPS_ROOT),undefined)
    STANDALONE := 1
    DEPS_ROOT  := deps
endif

# Only fetch nested submodules when building on its own
ifdef STANDALONE
    ifeq ($(wildcard $(DEPS_ROOT)/*/Makefile),)
        $(shell git submodule update --init --recursive)
    endif
endif

# Every folder in deps that has a Makefile, except this project itself
DEP_DIRS  := $(filter-out $(CURDIR),$(patsubst %/Makefile,%,$(wildcard $(DEPS_ROOT)/*/Makefile)))
DEP_LIBS  := $(foreach d,$(DEP_DIRS),$(d)/build/$(PLATFORM)/lib.a)
DEP_INC   := $(foreach d,$(DEP_DIRS),-I$(d)/include)
DEP_CLEAN := $(addprefix clean-,$(DEP_DIRS))

CCFLAGS := -g -O2 -Wall -Wextra -Werror -std=gnu11 -Iinclude $(DEP_INC) -MMD -MP

rwildcard = $(foreach d,$(wildcard $1*),$(call rwildcard,$d/,$2) $(filter $(subst *,%,$2),$d))

SOURCES := $(call rwildcard,$(SRC_DIR)/,*.c)
OBJECTS := $(SOURCES:$(SRC_DIR)/%.c=$(OBJ_DIR)/%.o)
DEPS    := $(OBJECTS:.o=.d)
TARGET  := $(BUILD_DIR)/$(OUT_FILE)$(EXE)

AR ?= ar
LIB_FILE    := $(BUILD_DIR)/lib.a
LIB_OBJECTS := $(filter-out $(OBJ_DIR)/main.o,$(OBJECTS))

.PHONY: all lib run qr clean vars FORCE $(DEP_CLEAN)

all: $(TARGET)

lib: $(LIB_FILE)

$(LIB_FILE): $(LIB_OBJECTS)
	@$(call MKDIR,$(dir $@))
	$(AR) rcs $@ $(LIB_OBJECTS)

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c
	@$(call MKDIR,$(dir $@))
	$(CC) $(CCFLAGS) -c $< -o $@

# Only used for the standalone executable (lib doesn't depend on these)
$(DEP_LIBS): FORCE
	$(MAKE) -C $(@:%/build/$(PLATFORM)/lib.a=%) lib PLATFORM=$(PLATFORM) CC="$(CC)"

$(TARGET): $(OBJECTS) $(DEP_LIBS)
	@$(call MKDIR,$(dir $@))
	$(CC) $(OBJECTS) -Wl,--start-group $(DEP_LIBS) -Wl,--end-group $(LDFLAGS) $(LDLIBS) -o $@

run: $(TARGET)
	$(call RUN,$(TARGET)) $(ARGS)

qr: $(TARGET)
	$(call RUN,$(TARGET))

vars:
	@echo Platform: $(PLATFORM), host: $(HOST)
	@echo Standalone: $(if $(STANDALONE),yes,no), DEPS_ROOT: $(DEPS_ROOT)
	@echo $(DEP_INC)
	@echo $(DEP_LIBS)

# Only clean nested deps when standalone; a parent cleans its own deps itself
clean: $(if $(STANDALONE),$(DEP_CLEAN))
	-$(call RMDIR,build)
	-$(call RMDIR,obj)

$(DEP_CLEAN): clean-%:
	$(MAKE) -C $* clean PLATFORM=$(PLATFORM)

FORCE:

-include $(DEPS)
