# SPDX-License-Identifier: Unlicense

TARGET   := vfetch
MAIN_SRC := main.c
LIBRARY := libvfetch.a
RENDERER_DIRS := src/renderer src/renderer/internal src/renderer/internal/scaler
RENDERER_SRCS := $(foreach dir,$(RENDERER_DIRS),$(wildcard $(dir)/*.c))
RENDERER_HEADERS := $(foreach dir,$(RENDERER_DIRS),$(wildcard $(dir)/*.h $(dir)/*.inc))
APP_SRCS := $(wildcard src/*.c) $(RENDERER_SRCS)
SOURCES := $(MAIN_SRC) $(APP_SRCS)
CHECK_SRCS := $(MAIN_SRC) $(APP_SRCS) $(wildcard tests/*.c)
PROJECT_SRCS := $(CHECK_SRCS) $(wildcard src/*.h src/*.inc tests/*.h) $(RENDERER_HEADERS)
PORTABLE_HEADERS := $(wildcard src/*.h src/*.inc) $(RENDERER_HEADERS)

PKGS := libavformat libavcodec libavfilter libavutil libswresample

INSTALL_PATH := /usr/local/bin

ifneq ($(filter default undefined,$(origin CC)),)
CC := $(firstword $(shell command -v clang gcc cc))
endif
ifeq ($(CC),)
	$(error No compatible C compiler found.)
endif

PKG_CONFIG ?= pkg-config
LUA_PKG ?=
ifneq ($(strip $(LUA_PKG)),)
ifeq ($(shell $(PKG_CONFIG) --exists $(LUA_PKG) && printf yes),)
$(error Lua package '$(LUA_PKG)' was not found by $(PKG_CONFIG))
endif
PKGS += $(LUA_PKG)
endif
ifneq ($(shell command -v $(firstword $(PKG_CONFIG))),)
PKG_CFLAGS  := $(shell $(PKG_CONFIG) --cflags $(PKGS))
PKG_LDFLAGS := $(shell $(PKG_CONFIG) --libs $(PKGS))
else
PKG_CFLAGS  :=
PKG_LDFLAGS := $(patsubst lib%,-l%,$(PKGS))
endif

COMPILER_VERSION := $(shell LC_ALL=C $(CC) --version 2>/dev/null)
COMPILER_IS_CLANG := $(findstring clang version,$(COMPILER_VERSION))
COMPILER_IS_GCC := $(if $(COMPILER_IS_CLANG),,$(findstring Free Software Foundation,$(COMPILER_VERSION)))
OPTIMIZING_COMPILER := $(or $(COMPILER_IS_CLANG),$(COMPILER_IS_GCC))

C99_CFLAGS ?= $(if $(OPTIMIZING_COMPILER),-std=c99)
CHECK_C99_CFLAGS := $(or $(C99_CFLAGS),-std=c99)
THREAD_FLAGS ?= $(if $(OPTIMIZING_COMPILER),-pthread,-lpthread)
CLANG ?= clang
LLD ?= ld.lld
LLVM_AR ?= llvm-ar
LUA ?= lua
LUA_TEST_PKG ?= lua5.4
LUA_TEST_CFLAGS = $(patsubst -I%,-isystem %,$(shell $(PKG_CONFIG) --cflags $(LUA_TEST_PKG) 2>/dev/null))
LUA_TEST_LIBS = $(shell $(PKG_CONFIG) --libs $(LUA_TEST_PKG) 2>/dev/null)
TEST_PTY_LIBS ?= -lutil
FFMPEG ?= ffmpeg
FUZZ_RUNS ?= 10000
FUZZ_FLAGS ?=
VALGRIND ?= valgrind
MEMCHECK_ARGS ?= --help

DEPFLAGS := -MMD -MP
AUDIO_OS := $(shell $(CC) -dumpmachine 2>/dev/null)
ifeq ($(AUDIO_OS),)
AUDIO_OS := $(shell uname -s | tr '[:upper:]' '[:lower:]')
endif
AUDIO_LIBS ?= $(if $(findstring linux,$(AUDIO_OS)),-ldl) $(if $(findstring openbsd,$(AUDIO_OS)),-lsndio)
# Native terminal and audio headers require their BSD feature namespace.
AUDIO_CPPFLAGS := $(if $(findstring openbsd,$(AUDIO_OS)),-D_BSD_SOURCE)
AUDIO_CPPFLAGS += $(if $(findstring netbsd,$(AUDIO_OS)),-D_NETBSD_SOURCE)
# XPG4v2 exposes the classic Unix file, terminal, and dynamic loader APIs.
POSIX_CPPFLAGS := -D_POSIX_C_SOURCE=199506L -D_XOPEN_SOURCE=1 -D_XOPEN_SOURCE_EXTENDED=1
# These BSD headers need their default namespace for C99 and OSS declarations.
ifneq ($(or $(findstring freebsd,$(AUDIO_OS)),$(findstring dragonfly,$(AUDIO_OS))),)
POSIX_CPPFLAGS :=
endif
BASE_CFLAGS := $(POSIX_CPPFLAGS) $(AUDIO_CPPFLAGS) $(if $(LUA_PKG),-DENABLE_LUA) -Isrc -Isrc/renderer
PORTABLE_CFLAGS := $(BASE_CFLAGS) $(PKG_CFLAGS)

CORE_CFLAGS := $(BASE_CFLAGS) $(patsubst -I%,-isystem %,$(PKG_CFLAGS))

STRICT_CFLAGS := \
								 -Walloca \
								 -Warray-parameter \
								 -Wenum-conversion \
								 -Wmissing-noreturn \
								 -pedantic-errors \
								 -Wall \
								 -Wextra \
								 -Wpedantic \
								 -Werror \
								 -Wformat=2 \
								 -Wformat-security \
								 -Wformat-nonliteral \
								 -Wformat-signedness \
								 -Wstack-protector \
								 -Wvla \
								 -Wodr \
								 -Wstrict-prototypes \
								 -Wmissing-prototypes \
								 -Wmissing-declarations \
								 -Wmissing-include-dirs \
								 -Wmissing-field-initializers \
								 -Wredundant-decls \
								 -Wpointer-arith \
								 -Wpointer-sign \
								 -Wabsolute-value \
								 -Wconversion \
								 -Wsign-conversion \
								 -Wundef \
								 -Winline \
								 -Wcast-qual \
								 -Wfloat-equal \
								 -Wold-style-definition \
								 -Woverlength-strings \
								 -Wwrite-strings \
								 -Wlogical-not-parentheses \
								 -Wpacked \
								 -Winit-self \
								 -Wstrict-overflow=5 \
								 -Wunused-macros \
								 -Wunreachable-code \
								 -Wdate-time \
								 -Wbad-function-cast \
								 -Wnested-externs \
								 -Wswitch-default \
								 -Wswitch-enum \
								 -Wuninitialized \
								 -Wdouble-promotion \
								 -Wcast-function-type \
								 -Wnull-dereference \
								 -Wdisabled-optimization \
								 -Wno-padded

CLANG_SPECIFIC_STRICT_FLAGS := \
															 -Wconditional-uninitialized \
															 -Wcast-function-type-strict \
															 -Wmissing-variable-declarations \
															 -Wcomma \
															 -Wshadow \
															 -Wcast-align \
															 -Wdocumentation \
															 -Wstrict-aliasing \
															 -Wpadded-bitfield \
															 -Wformat-overflow \
															 -Wformat-truncation \
															 -Wimplicit-fallthrough

GCC_SPECIFIC_STRICT_FLAGS := \
														 -Warray-bounds=2 \
														 -Wstringop-overflow=4 \
														 -Wbidi-chars=any,ucn \
														 -Wstrict-flex-arrays \
														 -fstrict-flex-arrays=3 \
														 -Walloc-zero \
														 -Wsuggest-attribute=const \
														 -Wsuggest-attribute=format \
														 -Wshadow=local \
														 -Wcast-align=strict \
														 -Wimplicit-fallthrough=5 \
														 -Wstrict-aliasing=2 \
														 -Wformat-overflow=2 \
														 -Wformat-truncation=2 \
														 -Wjump-misses-init \
														 -Wlogical-op \
														 -Wuseless-cast \
														 -Wduplicated-cond \
														 -Wduplicated-branches \
														 -Wswitch-unreachable \
														 -Wpacked-bitfield-compat \
														 -Wunsafe-loop-optimizations \
														 -Wtrampolines

GCC_LTO := $(if $(COMPILER_IS_GCC),-flto=auto)
GCC_AR := $(if $(COMPILER_IS_GCC),$(shell $(CC) -print-prog-name=gcc-ar),$(AR))

ifneq ($(OPTIMIZING_COMPILER),)
COMPILER_TARGET := $(shell $(CC) -dumpmachine 2>/dev/null)
LINUX_TARGET := $(findstring -linux,$(COMPILER_TARGET))
LINUX_X86 := $(and $(LINUX_TARGET),$(filter x86_64-% i386-% i486-% i586-% i686-%,$(COMPILER_TARGET)))

RELEASE_CFLAGS := -O3 $(GCC_LTO) -fstack-protector-strong
RELEASE_LDFLAGS := $(GCC_LTO)
ifneq ($(LINUX_TARGET),)
RELEASE_CFLAGS += -fno-semantic-interposition -fPIE -D_FORTIFY_SOURCE=2 -ffunction-sections -fdata-sections
RELEASE_LDFLAGS += -Wl,--gc-sections -Wl,--build-id=none -s -pie
endif
ifneq ($(LINUX_X86),)
RELEASE_CFLAGS += -fstack-clash-protection -fcf-protection
endif
endif

DEBUG_CFLAGS_COMMON := -g -Og -fno-omit-frame-pointer -fno-common $(GCC_LTO)
ANALYZER_FLAGS_GCC := -fanalyzer
SANITIZER_ASAN_FLAGS := -fsanitize=address,undefined,leak,float-cast-overflow,float-divide-by-zero
SANITIZER_TSAN_FLAGS := -fsanitize=thread
CFI_FLAGS := -flto=thin -fsanitize=cfi-icall -fsanitize-cfi-cross-dso -fno-sanitize-trap=cfi

COMMON_LDFLAGS := $(THREAD_FLAGS) $(PKG_LDFLAGS) $(AUDIO_LIBS) -lm

.DEFAULT_GOAL := all
.PHONY: all debug debug-threaded debug-memory debug-cfi memcheck test fuzz check clean install uninstall tidy iwyu format format-check lint-undef lint-endif lint-comments FORCE
.DELETE_ON_ERROR:

BUILD_ROOT := .build
CLANG_VARIANTS := debug-memory debug-cfi
BUILD_MODES := debug debug-threaded $(CLANG_VARIANTS)
VARIANTS := release debug fuzz $(CLANG_VARIANTS) debug-threaded
PORTABLE_VARIANTS := $(if $(OPTIMIZING_COMPILER),,release)
EXPLICIT_MODE := $(lastword $(filter all $(BUILD_MODES) $(TARGET),$(MAKECMDGOALS)))
OUTPUT_MODE := $(or $(filter $(BUILD_MODES),$(EXPLICIT_MODE)),release)

STRICT_COMPILER_FLAGS := $(if $(COMPILER_IS_CLANG),$(CLANG_SPECIFIC_STRICT_FLAGS))
STRICT_COMPILER_FLAGS += $(if $(COMPILER_IS_GCC),$(GCC_SPECIFIC_STRICT_FLAGS) $(ANALYZER_FLAGS_GCC))
CFLAGS_release := $(RELEASE_CFLAGS)
LDFLAGS_release := $(RELEASE_LDFLAGS)
CFLAGS_debug := $(STRICT_CFLAGS) $(STRICT_COMPILER_FLAGS) $(DEBUG_CFLAGS_COMMON) $(SANITIZER_ASAN_FLAGS) -fno-sanitize-recover=all
LDFLAGS_debug := -Wl,--fatal-warnings $(SANITIZER_ASAN_FLAGS) $(GCC_LTO) $(SANITIZER_LDFLAGS)
CFLAGS_debug-threaded := $(STRICT_CFLAGS) $(STRICT_COMPILER_FLAGS) $(DEBUG_CFLAGS_COMMON) $(SANITIZER_TSAN_FLAGS)
LDFLAGS_debug-threaded := -Wl,--fatal-warnings $(SANITIZER_TSAN_FLAGS) $(GCC_LTO) $(SANITIZER_LDFLAGS)

CLANG_DEBUG_CFLAGS := $(STRICT_CFLAGS) $(CLANG_SPECIFIC_STRICT_FLAGS) -g -Og -fno-omit-frame-pointer
CFLAGS_debug-memory := $(CLANG_DEBUG_CFLAGS)
LDFLAGS_debug-memory := -Wl,--fatal-warnings $(SANITIZER_LDFLAGS)
CFLAGS_debug-cfi := $(CLANG_DEBUG_CFLAGS) $(CFI_FLAGS) -fPIE -fvisibility=hidden
LDFLAGS_debug-cfi := --ld-path=$(LLD) -Wl,--fatal-warnings $(CFI_FLAGS) -pie $(SANITIZER_LDFLAGS)

CFLAGS_fuzz := $(CLANG_DEBUG_CFLAGS) $(SANITIZER_ASAN_FLAGS) -fsanitize=fuzzer-no-link -fno-sanitize-recover=all
FUZZ_SANITIZERS := $(SANITIZER_ASAN_FLAGS) -fsanitize=fuzzer -fno-sanitize-recover=all

shell_quote = '$(subst ','"'"',$(1))'

define build_variant
COMPILER_$(1) := $(if $(filter $(1),$(CLANG_VARIANTS) fuzz),$$(CLANG),$$(CC))
ARCHIVER_$(1) := $(if $(filter debug-cfi,$(1)),$$(LLVM_AR),$(if $(filter release debug debug-threaded,$(1)),$$(GCC_AR),$$(AR)))
INCLUDE_FLAGS_$(1) := $(if $(filter $(1),$(PORTABLE_VARIANTS)),$$(PORTABLE_CFLAGS),$$(CORE_CFLAGS))
DIALECT_FLAGS_$(1) := $(if $(filter $(1),$(PORTABLE_VARIANTS)),$$(C99_CFLAGS),$$(CHECK_C99_CFLAGS))
C99_ERRORS_$(1) := $(if $(filter $(1),$(PORTABLE_VARIANTS)),,-pedantic-errors)
DEP_FLAGS_$(1) := $(if $(filter $(1),$(PORTABLE_VARIANTS)),,$$(DEPFLAGS))
HEADER_PREREQS_$(1) := $(if $(filter $(1),$(PORTABLE_VARIANTS)),$$(PORTABLE_HEADERS))
LIB_OBJECTS_$(1) := $(patsubst %.c,$(BUILD_ROOT)/$(1)/%.o,$(APP_SRCS))
CLI_OBJECT_$(1) := $(BUILD_ROOT)/$(1)/$(MAIN_SRC:.c=.o)
-include $$(CLI_OBJECT_$(1):.o=.d) $$(LIB_OBJECTS_$(1):.o=.d)

$(BUILD_ROOT)/$(1)/flags: FORCE
	@mkdir -p $$(@D)
	@printf '%s\n' $$(call shell_quote,$$(COMPILER_$(1)) $$(ARCHIVER_$(1)) $$(LIB_OBJECTS_$(1)) $$(CPPFLAGS) $$(INCLUDE_FLAGS_$(1)) $$(DEP_FLAGS_$(1)) $$(CFLAGS) $$(CFLAGS_$(1)) $$(DIALECT_FLAGS_$(1)) $$(C99_ERRORS_$(1)) $$(COMMON_LDFLAGS) $$(LDFLAGS) $$(LDFLAGS_$(1)) $$(NIX_CFLAGS_COMPILE) $$(NIX_LDFLAGS)) > $$@.tmp
	@if cmp -s $$@.tmp $$@; then rm $$@.tmp; else mv $$@.tmp $$@; fi

$(BUILD_ROOT)/$(1)/%.o: %.c Makefile $(BUILD_ROOT)/$(1)/flags $$(HEADER_PREREQS_$(1))
	@mkdir -p $$(@D)
	$$(COMPILER_$(1)) $$(DEP_FLAGS_$(1)) $$(CPPFLAGS) $$(INCLUDE_FLAGS_$(1)) $$(CFLAGS) $$(CFLAGS_$(1)) $$(C99_ERRORS_$(1)) $$(DIALECT_FLAGS_$(1)) -c $$< -o $$@

$(BUILD_ROOT)/$(1)/$(LIBRARY): $$(LIB_OBJECTS_$(1)) $(BUILD_ROOT)/$(1)/flags
	@rm -f $$@.tmp
	$$(ARCHIVER_$(1)) rcs $$@.tmp $$(LIB_OBJECTS_$(1))
	@mv -f $$@.tmp $$@

$(BUILD_ROOT)/$(1)/$(TARGET): $$(CLI_OBJECT_$(1)) $(BUILD_ROOT)/$(1)/$(LIBRARY)
	@echo "  CCLD    $$@"
	$$(COMPILER_$(1)) $$^ -o $$@ $$(LDFLAGS) $$(LDFLAGS_$(1)) $$(COMMON_LDFLAGS)
endef

$(foreach variant,$(VARIANTS),$(eval $(call build_variant,$(variant))))

all: $(BUILD_ROOT)/release/$(TARGET) $(TARGET)
$(BUILD_MODES): %: $(BUILD_ROOT)/%/$(TARGET) $(TARGET)

$(TARGET): $(BUILD_ROOT)/$(OUTPUT_MODE)/$(TARGET) FORCE
	@if ! cmp -s $< $@; then cp "$<" "$@.tmp" && chmod 755 "$@.tmp" && mv -f "$@.tmp" "$@"; fi

IWYU ?= include-what-you-use
IWYU_CPPFLAGS ?=

memcheck: $(BUILD_ROOT)/debug-memory/$(TARGET)
	$(VALGRIND) --error-exitcode=1 --leak-check=full --show-leak-kinds=definite \
		--errors-for-leak-kinds=definite --track-origins=yes $< $(MEMCHECK_ARGS)

TEST_CFLAGS := -I. -g -Og $(STRICT_CFLAGS)
TEST_BINARY := $(BUILD_ROOT)/debug/test-vfetch
LUA_TEST_BINARY := $(BUILD_ROOT)/lua-tests
FUZZ_CASES := args cache display render settings
FUZZ_BINARIES := $(addprefix $(BUILD_ROOT)/fuzz/fuzz-,$(FUZZ_CASES))

$(TEST_BINARY): tests/unit.c $(BUILD_ROOT)/debug/$(LIBRARY) tests/temporary_stream.h
	$(CC) $(CPPFLAGS) $(CORE_CFLAGS) $(TEST_CFLAGS) $(STRICT_COMPILER_FLAGS) $(CHECK_C99_CFLAGS) $(SANITIZER_ASAN_FLAGS) \
		$< $(BUILD_ROOT)/debug/$(LIBRARY) -o $@ $(LDFLAGS) $(LDFLAGS_debug) $(COMMON_LDFLAGS)

$(BUILD_ROOT)/fuzz/fuzz-%: tests/fuzz_%.c tests/fuzz.h tests/temporary_stream.h $(BUILD_ROOT)/fuzz/$(LIBRARY)
	$(CLANG) $(CPPFLAGS) $(CORE_CFLAGS) $(TEST_CFLAGS) $(CLANG_SPECIFIC_STRICT_FLAGS) $(CHECK_C99_CFLAGS) $(FUZZ_SANITIZERS) \
		$< $(BUILD_ROOT)/fuzz/$(LIBRARY) -o $@ $(LDFLAGS) $(COMMON_LDFLAGS)

$(LUA_TEST_BINARY): tests/process.c Makefile
	@mkdir -p "$(@D)"
	$(CC) $(CPPFLAGS) $(BASE_CFLAGS) $(LUA_TEST_CFLAGS) $(STRICT_CFLAGS) $(STRICT_COMPILER_FLAGS) $(CHECK_C99_CFLAGS) $(CFLAGS) $< -o $@ $(LDFLAGS) $(LUA_TEST_LIBS) $(TEST_PTY_LIBS)

test: $(TEST_BINARY) $(LUA_TEST_BINARY) $(BUILD_ROOT)/debug/$(TARGET)
	TEST_LUA=$(if $(LUA_PKG),1,0) $(LUA_TEST_BINARY) tests/integration.lua $(BUILD_ROOT)/debug/$(TARGET) $(TEST_BINARY) "$(FFMPEG)"

fuzz: $(FUZZ_BINARIES) $(LUA_TEST_BINARY)
	$(LUA_TEST_BINARY) tests/fuzz.lua $(BUILD_ROOT)/fuzz $(FUZZ_RUNS) $(FUZZ_FLAGS)

check: test tidy iwyu format-check
	$(BUILD_ROOT)/debug/$(TARGET) --help >/dev/null

clean:
	@echo "Cleaning up..."
	rm -rf $(BUILD_ROOT)
	rm -f $(TARGET) $(TARGET).tmp $(SOURCES:.c=.o) $(SOURCES:.c=.d) .build-mode .build-mode.tmp
	@echo "Clean complete."

install: $(BUILD_ROOT)/release/$(TARGET) $(TARGET)
	@echo "Installing $(TARGET) to $(INSTALL_PATH)..."
	mkdir -p "$(INSTALL_PATH)"
	cp "$<" "$(INSTALL_PATH)/$(TARGET).tmp"
	chmod 755 "$(INSTALL_PATH)/$(TARGET).tmp"
	mv -f "$(INSTALL_PATH)/$(TARGET).tmp" "$(INSTALL_PATH)/$(TARGET)"
	@echo "Installation complete."

uninstall:
	@echo "Uninstalling $(TARGET)..."
	rm -f "$(INSTALL_PATH)/$(TARGET)"
	$(MAKE) clean
	@echo "Uninstall complete."

tidy:
	@echo "  TIDY    Running clang-tidy..."
	clang-tidy $(CHECK_SRCS) -- -I. $(CPPFLAGS) $(CORE_CFLAGS) $(LUA_TEST_CFLAGS) $(CHECK_C99_CFLAGS) $(STRICT_CFLAGS) $(CLANG_SPECIFIC_STRICT_FLAGS)

iwyu:
	@for file in $(CHECK_SRCS); do \
		echo "  IWYU    $$file"; \
		$(IWYU) -Xiwyu --error -Xiwyu --mapping_file=.iwyu.imp \
			-Xiwyu --check_also="src/*.h" \
			-I. $(CPPFLAGS) $(IWYU_CPPFLAGS) $(CORE_CFLAGS) $(LUA_TEST_CFLAGS) $(CHECK_C99_CFLAGS) $(STRICT_CFLAGS) $$file || exit 1; \
	done

format:
	@echo "  FORMAT  Applying source code formatting..."
	clang-format -i $(PROJECT_SRCS)

format-check: lint-undef lint-endif lint-comments
	@echo "  FORMAT  Checking source code formatting..."
	clang-format --dry-run -Werror $(PROJECT_SRCS)


lint-undef:
	$(LUA) tests/lint_comments.lua --undef $(PROJECT_SRCS)


lint-comments:
	$(LUA) tests/lint_comments.lua $(PROJECT_SRCS)


lint-endif:
	$(LUA) tests/lint_comments.lua --endif $(PROJECT_SRCS)
