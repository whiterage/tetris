CC      := gcc
AR      := ar
CSTD    := -std=c11
WARN    := -Wall -Wextra -Werror
OPT     := -O2
DEPFLAGS:= -MMD -MP

GCOV  ?= gcov
GCOVR ?= $(shell command -v gcovr 2>/dev/null)

COV_FLAGS := --coverage

UNAME_S := $(shell uname -s)
ifeq ($(UNAME_S),Darwin)
  
  PROFILE_RT := $(shell $(CC) -print-file-name=libclang_rt.profile_osx.a)
  ifneq ($(PROFILE_RT),libclang_rt.profile_osx.a)
    PROFILE_LIB := $(PROFILE_RT)
  else
    PROFILE_LIB :=
  endif
else
  PROFILE_LIB :=
endif

LIB_ROOT := brick_game/tetris
GUI_ROOT := gui/cli

INC_LIB_DIR := $(LIB_ROOT)/include
INC_GUI_DIR := $(GUI_ROOT)/include

BUILD_DIR := build
OBJ_DIR   := $(BUILD_DIR)/obj
BIN_DIR   := $(BUILD_DIR)/bin
LIB_DIR   := $(BUILD_DIR)/lib

LIB_NAME := libtetris.a
LIB      := $(LIB_DIR)/$(LIB_NAME)
BIN      := $(BIN_DIR)/tetris

PREFIX  ?= /usr/local
DESTDIR ?=

CPPFLAGS := -I$(LIB_ROOT) -I$(GUI_ROOT) -I$(INC_LIB_DIR) -I$(INC_GUI_DIR) -D_DARWIN_C_SOURCE
CFLAGS   := $(CSTD) $(WARN) $(OPT) $(DEPFLAGS) $(CPPFLAGS)

NCURSES_CFLAGS := $(shell pkg-config --cflags ncurses 2>/dev/null)
NCURSES_LIBS   := $(shell pkg-config --libs   ncurses 2>/dev/null)
CFLAGS         += $(NCURSES_CFLAGS)
LDLIBS_GUI     := $(if $(strip $(NCURSES_LIBS)),$(NCURSES_LIBS),-lncurses)

CHECK_CFLAGS := $(shell pkg-config --cflags check 2>/dev/null)
CHECK_LIBS   := $(shell pkg-config --libs   check 2>/dev/null)
ifeq ($(CHECK_LIBS),)
  ifeq ($(UNAME_S),Darwin)
    CHECK_LIBS := -lcheck
  else
    CHECK_LIBS := -lcheck -lm -lpthread -lrt -lsubunit
  endif
endif

EXTRA_CFLAGS  ?=
EXTRA_LDLIBS  ?=

LIB_SRCS := $(LIB_ROOT)/backend.c \
            $(LIB_ROOT)/shapes_back.c \
            $(LIB_ROOT)/api.c \
            $(LIB_ROOT)/scoreboard.c

CLI_SRCS := $(GUI_ROOT)/frontend.c \
            $(GUI_ROOT)/main.c \
            $(GUI_ROOT)/input.c

TEST_SRCS  := $(wildcard tests/*.c)
TEST_NAMES := $(basename $(notdir $(TEST_SRCS)))      
TEST_BINS  := $(addprefix $(BIN_DIR)/,$(TEST_NAMES))  

LIB_OBJS  := $(patsubst %.c,$(OBJ_DIR)/%.o,$(LIB_SRCS))
CLI_OBJS  := $(patsubst %.c,$(OBJ_DIR)/%.o,$(CLI_SRCS))
TEST_OBJS := $(patsubst %.c,$(OBJ_DIR)/%.o,$(TEST_SRCS))

LIB_DEPS  := $(LIB_OBJS:.o=.d)
CLI_DEPS  := $(CLI_OBJS:.o=.d)
TEST_DEPS := $(TEST_OBJS:.o=.d)

GCOV_DIR := $(BUILD_DIR)/gcov


.PHONY: all clean run install uninstall test gcov_report dist dvi

all: $(BIN)

$(BIN): $(LIB) $(CLI_OBJS) | $(BIN_DIR)
	$(CC) $(EXTRA_CFLAGS) $(CLI_OBJS) -o $@ $(LIB) $(LDLIBS_GUI) $(EXTRA_LDLIBS)

$(LIB): $(LIB_OBJS) | $(LIB_DIR)
	$(AR) rcs $@ $(LIB_OBJS)


$(OBJ_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(EXTRA_CFLAGS) -c $< -o $@


$(BIN_DIR) $(LIB_DIR):
	@mkdir -p $@


run: $(BIN)
	@echo ">>> Running $(BIN)"
	@$(BIN)


install: $(BIN) $(LIB)
	@install -d "$(DESTDIR)$(PREFIX)/bin"
	@install -d "$(DESTDIR)$(PREFIX)/lib"
	@install -d "$(DESTDIR)$(PREFIX)/include/tetris"
	install -m 0755 $(BIN) "$(DESTDIR)$(PREFIX)/bin/"
	install -m 0644 $(LIB) "$(DESTDIR)$(PREFIX)/lib/"
	install -m 0644 $(INC_LIB_DIR)/*.h "$(DESTDIR)$(PREFIX)/include/tetris/"

uninstall:
	@rm -f  "$(DESTDIR)$(PREFIX)/bin/tetris"
	@rm -f  "$(DESTDIR)$(PREFIX)/lib/$(LIB_NAME)"
	@rm -rf "$(DESTDIR)$(PREFIX)/include/tetris"



$(BIN_DIR)/%: $(OBJ_DIR)/tests/%.o $(LIB) | $(BIN_DIR)
	$(CC) $(EXTRA_CFLAGS) $< -o $@ $(LIB) $(CHECK_LIBS) $(EXTRA_LDLIBS)

test: EXTRA_CFLAGS += $(CHECK_CFLAGS)
test: $(LIB) $(TEST_BINS)
ifneq ($(strip $(TEST_SRCS)),)
	@echo ">>> Running tests"
	@set -e; for t in $(TEST_BINS); do echo "  $$t"; $$t; done
else
	@echo "No tests found in ./tests – skipping."
endif

gcov_report: clean
	@echo ">>> Building lib + tests with coverage"
	$(MAKE) $(LIB)  EXTRA_CFLAGS="$(COV_FLAGS)" EXTRA_LDLIBS="$(PROFILE_LIB)"
	$(MAKE) test    EXTRA_CFLAGS="$(COV_FLAGS)" EXTRA_LDLIBS="$(PROFILE_LIB)"
	@echo ">>> Generating HTML coverage (gcovr)"
	@if [ -z "$(GCOVR)" ]; then \
	  echo "gcovr not found. Install: brew install gcovr  (macOS)  or  apt-get install gcovr (Ubuntu)"; \
	  exit 1; \
	fi
	@mkdir -p $(GCOV_DIR)
	$(GCOVR) -r . --filter '$(LIB_ROOT)/.*' \
	  --html --html-details -o $(GCOV_DIR)/index.html \
	  --gcov-executable "$(GCOV)"
	@echo "HTML coverage report: $(GCOV_DIR)/index.html"

dvi:
	@command -v doxygen >/dev/null 2>&1 || { echo "doxygen not found. Install: brew install doxygen (macOS) / apt-get install doxygen (Ubuntu)"; exit 1; }
	@mkdir -p build/docs
	@echo ">>> Building docs with Doxygen"
	@doxygen Doxyfile 1>build/docs/doxygen.build.log 2>&1 || { echo "Doxygen failed. See build/docs/doxygen.build.log"; exit 1; }
	@echo "Docs: build/docs/html/index.html"
	@echo "Log : build/docs/doxygen.build.log"

dist:
	@mkdir -p dist
	@tar czf dist/tetris-$(shell date +%Y%m%d%H%M%S).tar.gz \
	  Makefile brick_game gui docs README* LICENSE* 2>/dev/null || \
	  tar czf dist/tetris-$(shell date +%Y%m%d%H%M%S).tar.gz \
	  Makefile brick_game gui

clean:
	@rm -rf $(BUILD_DIR) dist
	@echo ">>> Cleaned"

-include $(LIB_DEPS) $(CLI_DEPS) $(TEST_DEPS)