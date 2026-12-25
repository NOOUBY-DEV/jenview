APP_NAME ?= app
UI_DIR ?= source/ui
BUILD_DIR := build
CFLAGS ?= -std=c11 -Wall -Wextra -g


# --- Recursive wildcard helpers (portable across Linux/macOS/Windows) ---
rwildcard = $(foreach d,$(wildcard $(1:=/*)),$(call rwildcard,$d,$2) $(filter $(subst *,%,$2),$d))
rfiles = $(foreach d,$(wildcard $(1:=/*)),$(if $(wildcard $d/.),$(call rfiles,$d),$(d)))


# --- OS detection ---
ifeq ($(OS),Windows_NT)
DETECTED_OS := Windows
EXE_EXT := .exe
else
DETECTED_OS := $(shell uname -s 2>/dev/null)
EXE_EXT :=
endif

APP_BIN := $(BUILD_DIR)/$(APP_NAME)$(EXE_EXT)


# --- Shell-aware executable lookup ---
ifneq ($(filter %sh %sh.exe,$(SHELL)),)
FIND_TOOL = $(strip $(shell command -v $(1) 2>/dev/null))
else
FIND_TOOL = $(strip $(shell where $(1) 2>NUL))
endif


# --- Compiler detection (respects explicit CC= overrides) ---
ifeq ($(origin CC),default)
CC := $(firstword $(foreach c,gcc clang cc,$(if $(call FIND_TOOL,$(c)),$(c))))
endif


# --- Only validate toolchain when compiling ---
NEED_TOOLCHAIN := $(if $(MAKECMDGOALS),$(filter-out clean init run,$(MAKECMDGOALS)),build)

ifneq ($(NEED_TOOLCHAIN),)
ifeq ($(strip $(CC)),)
$(error No C compiler found (tried gcc, clang, cc). Install a compiler or pass CC=<compiler>)
endif
ifeq ($(call FIND_TOOL,$(CC)),)
$(error Compiler '$(CC)' not found in PATH)
endif
endif


# --- Platform-specific bindings and flags ---
ifeq ($(DETECTED_OS),Linux)
OS_SRC := jenview/source/os-bindings/linux.c
ifneq ($(NEED_TOOLCHAIN),)
ifeq ($(call FIND_TOOL,pkg-config),)
$(error pkg-config is required on Linux to locate webkit2gtk-4.1)
endif
ifneq ($(shell pkg-config --exists webkit2gtk-4.1 && echo ok),ok)
$(error webkit2gtk-4.1 development package not found via pkg-config)
endif
OS_CFLAGS := $(shell pkg-config --cflags webkit2gtk-4.1)
OS_LDFLAGS := $(shell pkg-config --libs webkit2gtk-4.1)
endif
else ifeq ($(DETECTED_OS),Darwin)
OS_SRC := jenview/source/os-bindings/macos.c
OS_CFLAGS := -x objective-c -fobjc-arc
OS_LDFLAGS := -framework Cocoa -framework WebKit
else ifeq ($(DETECTED_OS),Windows)
OS_SRC := jenview/source/os-bindings/windows.c
OS_CFLAGS := -DUNICODE -D_UNICODE -DCOBJMACROS
OS_LDFLAGS := -luser32 -lgdi32 -lole32 -lshell32 -lshlwapi -lwindowscodecs -ladvapi32 -luuid
else
ifneq ($(NEED_TOOLCHAIN),)
$(error Unsupported platform: $(DETECTED_OS))
endif
endif


# --- Sources and objects ---
SYSWRAP_OBJ := $(BUILD_DIR)/core/syswrap.o
CORE_SRCS := \
	jenview/source/syswrap.c \
	jenview/source/lifecycle.c \
	jenview/source/assets.c \
	jenview/source/bridge.c \
	jenview/source/for-user.c
CORE_OBJS := $(patsubst jenview/source/%.c,$(BUILD_DIR)/core/%.o,$(CORE_SRCS))
OS_OBJ := $(BUILD_DIR)/os-binding.o

USER_SRCS := $(call rwildcard,source,*.c)
USER_OBJS := $(patsubst source/%.c,$(BUILD_DIR)/user/%.o,$(USER_SRCS))

BAKER_BIN := $(BUILD_DIR)/tools/baker$(EXE_EXT)

GEN_DIR := $(BUILD_DIR)/generated

UI_FILES := $(sort $(call rfiles,$(UI_DIR)))
ASSETS_H := $(GEN_DIR)/jenview_assets.h
ASSETS_C := $(GEN_DIR)/baked_assets.c
ASSETS_O := $(GEN_DIR)/baked_assets.o
ASSETS_MANIFEST := $(GEN_DIR)/.user.manifest

BAKED_TEST_UI_DIR := testing/baked-test/ui
BAKED_TEST_UI_FILES := $(sort $(call rfiles,$(BAKED_TEST_UI_DIR)))
BAKED_TEST_ASSETS_H := $(GEN_DIR)/baked_test_assets.h
BAKED_TEST_ASSETS_C := $(GEN_DIR)/baked_test_assets.c
BAKED_TEST_ASSETS_O := $(GEN_DIR)/baked_test_assets.o
BAKED_TEST_MANIFEST := $(GEN_DIR)/.baked_test.manifest

CELEBRATION_UI_DIR := testing/celebration/ui
CELEBRATION_UI_FILES := $(sort $(call rfiles,$(CELEBRATION_UI_DIR)))
CELEBRATION_ASSETS_H := $(GEN_DIR)/celebration_assets.h
CELEBRATION_ASSETS_C := $(GEN_DIR)/celebration_assets.c
CELEBRATION_ASSETS_O := $(GEN_DIR)/celebration_assets.o
CELEBRATION_MANIFEST := $(GEN_DIR)/.celebration.manifest

TEST_BINS := \
	$(BUILD_DIR)/window-test$(EXE_EXT) \
	$(BUILD_DIR)/lifecycle-test$(EXE_EXT) \
	$(BUILD_DIR)/assets-test$(EXE_EXT) \
	$(BUILD_DIR)/bindmem-test$(EXE_EXT) \
	$(BUILD_DIR)/baked-test$(EXE_EXT) \
	$(BUILD_DIR)/bridge-test$(EXE_EXT) \
	$(BUILD_DIR)/invoke-test$(EXE_EXT) \
	$(BUILD_DIR)/dispatch-test$(EXE_EXT) \
	$(BUILD_DIR)/hooks-test$(EXE_EXT) \
	$(BUILD_DIR)/controls-test$(EXE_EXT) \
	$(BUILD_DIR)/dialog-test$(EXE_EXT) \
	$(BUILD_DIR)/links-test$(EXE_EXT) \
	$(BUILD_DIR)/error-test$(EXE_EXT) \
	$(BUILD_DIR)/helloworld$(EXE_EXT)

DEPS := $(CORE_OBJS:.o=.d) $(OS_OBJ:.o=.d) $(USER_OBJS:.o=.d)




.PHONY: \
	FORCE \
	build run build-run test init clean \
	window-test run-window-test \
	lifecycle-test run-lifecycle-test \
	assets-test run-assets-test \
	bindmem-test run-bindmem-test \
	baked-test run-baked-test \
	bridge-test run-bridge-test \
	invoke-test run-invoke-test \
	dispatch-test run-dispatch-test \
	hooks-test run-hooks-test \
	controls-test run-controls-test \
	dialog-test run-dialog-test \
	links-test run-links-test \
	error-test run-error-test \
	helloworld run-helloworld \
	celebration run-celebration


build:
	@if [ -z "$(strip $(USER_SRCS))" ]; then \
		echo "error: no .c files found in source/ (run 'make init' first)"; \
		exit 1; \
	fi
	@$(MAKE) --no-print-directory $(APP_BIN)


run:
	@if [ ! -f "$(APP_BIN)" ]; then \
		echo "error: $(APP_BIN) not found (run 'make build' or 'make build-run' first)"; \
		exit 1; \
	fi
	./$(APP_BIN)


build-run: build
	./$(APP_BIN)


test:
	@if [ ! -d testing ]; then \
		echo "error: testing/ directory not found (removed by 'make init')"; \
		exit 1; \
	fi
	@$(MAKE) --no-print-directory $(TEST_BINS)
	@echo "[test] window-test" && ./$(BUILD_DIR)/window-test$(EXE_EXT)
	@echo "[test] lifecycle-test" && ./$(BUILD_DIR)/lifecycle-test$(EXE_EXT)
	@echo "[test] assets-test" && ./$(BUILD_DIR)/assets-test$(EXE_EXT)
	@echo "[test] bindmem-test" && ./$(BUILD_DIR)/bindmem-test$(EXE_EXT)
	@echo "[test] baked-test" && ./$(BUILD_DIR)/baked-test$(EXE_EXT) --self-test
	@echo "[test] bridge-test" && ./$(BUILD_DIR)/bridge-test$(EXE_EXT)
	@echo "[test] invoke-test" && ./$(BUILD_DIR)/invoke-test$(EXE_EXT)
	@echo "[test] dispatch-test" && ./$(BUILD_DIR)/dispatch-test$(EXE_EXT)
	@echo "[test] hooks-test" && ./$(BUILD_DIR)/hooks-test$(EXE_EXT)
	@echo "[test] controls-test" && ./$(BUILD_DIR)/controls-test$(EXE_EXT)
	@echo "[test] dialog-test" && ./$(BUILD_DIR)/dialog-test$(EXE_EXT)
	@echo "[test] links-test" && ./$(BUILD_DIR)/links-test$(EXE_EXT)
	@echo "[test] error-test" && ./$(BUILD_DIR)/error-test$(EXE_EXT)
	@echo "[test] helloworld" && ./$(BUILD_DIR)/helloworld$(EXE_EXT)


init:
	@rm -rf testing compile_flags.txt LICENSE README.md .git .gitignore
	@mkdir -p source/ui
	@if [ ! -f source/main.c ]; then \
		printf '%s\n' \
			'#include "../jenview/include/jenview.h"' \
			'' \
			'#include <stdio.h>' \
			'' \
			'' \
			'' \
			'' \
			'int main(void)' \
			'{' \
			'        if (!jenview_init("jenview app", 800, 600))' \
			'        {' \
			'                fprintf(stderr, "failed to initialize jenview: %s\n", jenview_last_error());' \
			'                return 1;' \
			'        }' \
			'' \
			'        jenview_navigate(' \
			'                "data:text/html,<!doctype html><html>"' \
			'                "<body style=\"font-family:sans-serif;background:#181a1f;color:#e6e8ec;padding:32px\">"' \
			'                "<h1>jenview ready</h1>"' \
			'                "<p>Edit source/main.c or add UI files to source/ui/ and run <code>make build-run</code>.</p>"' \
			'                "</body></html>"' \
			'        );' \
			'' \
			'        jenview_run();' \
			'        jenview_destroy();' \
			'' \
			'        return 0;' \
			'}' > source/main.c; \
		echo "created source/main.c"; \
	fi
	@echo "initialized workspace (removed testing, compile_flags.txt, LICENSE, README.md, .git, .gitignore)"


clean:
	rm -rf $(BUILD_DIR)




# --- Individual test shortcuts ---
window-test: $(BUILD_DIR)/window-test$(EXE_EXT)
run-window-test: window-test
	./$(BUILD_DIR)/window-test$(EXE_EXT)

lifecycle-test: $(BUILD_DIR)/lifecycle-test$(EXE_EXT)
run-lifecycle-test: lifecycle-test
	./$(BUILD_DIR)/lifecycle-test$(EXE_EXT)

assets-test: $(BUILD_DIR)/assets-test$(EXE_EXT)
run-assets-test: assets-test
	./$(BUILD_DIR)/assets-test$(EXE_EXT)

bindmem-test: $(BUILD_DIR)/bindmem-test$(EXE_EXT)
run-bindmem-test: bindmem-test
	./$(BUILD_DIR)/bindmem-test$(EXE_EXT)

baked-test: $(BUILD_DIR)/baked-test$(EXE_EXT)
run-baked-test: baked-test
	./$(BUILD_DIR)/baked-test$(EXE_EXT)

bridge-test: $(BUILD_DIR)/bridge-test$(EXE_EXT)
run-bridge-test: bridge-test
	./$(BUILD_DIR)/bridge-test$(EXE_EXT)

invoke-test: $(BUILD_DIR)/invoke-test$(EXE_EXT)
run-invoke-test: invoke-test
	./$(BUILD_DIR)/invoke-test$(EXE_EXT)

dispatch-test: $(BUILD_DIR)/dispatch-test$(EXE_EXT)
run-dispatch-test: dispatch-test
	./$(BUILD_DIR)/dispatch-test$(EXE_EXT)

hooks-test: $(BUILD_DIR)/hooks-test$(EXE_EXT)
run-hooks-test: hooks-test
	./$(BUILD_DIR)/hooks-test$(EXE_EXT) --interactive

controls-test: $(BUILD_DIR)/controls-test$(EXE_EXT)
run-controls-test: controls-test
	./$(BUILD_DIR)/controls-test$(EXE_EXT) --interactive

dialog-test: $(BUILD_DIR)/dialog-test$(EXE_EXT)
run-dialog-test: dialog-test
	./$(BUILD_DIR)/dialog-test$(EXE_EXT) --interactive

links-test: $(BUILD_DIR)/links-test$(EXE_EXT)
run-links-test: links-test
	./$(BUILD_DIR)/links-test$(EXE_EXT) --interactive

error-test: $(BUILD_DIR)/error-test$(EXE_EXT)
run-error-test: error-test
	./$(BUILD_DIR)/error-test$(EXE_EXT)

helloworld: $(BUILD_DIR)/helloworld$(EXE_EXT)
run-helloworld: helloworld
	./$(BUILD_DIR)/helloworld$(EXE_EXT)

celebration: $(BUILD_DIR)/celebration$(EXE_EXT)
run-celebration: celebration
	./$(BUILD_DIR)/celebration$(EXE_EXT)




# --- Asset baker & generated assets ---
$(BAKER_BIN): jenview/tools/baker.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $< -o $@


$(ASSETS_MANIFEST): FORCE
	@mkdir -p $(dir $@)
	@printf '%s:%s\n' '$(UI_DIR)' '$(UI_FILES)' > $@.tmp
	@if ! cmp -s $@.tmp $@ 2>/dev/null; then mv $@.tmp $@; else rm -f $@.tmp; fi


$(ASSETS_C): $(BAKER_BIN) $(UI_FILES) $(ASSETS_MANIFEST)
	@mkdir -p $(GEN_DIR)
	./$(BAKER_BIN) $(ASSETS_H) $(ASSETS_C) $(UI_DIR) $(UI_FILES)


$(ASSETS_H): $(ASSETS_C)
	@:


$(ASSETS_O): $(ASSETS_C) $(ASSETS_H)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $(ASSETS_C) -o $@


$(BAKED_TEST_MANIFEST): FORCE
	@mkdir -p $(dir $@)
	@printf '%s:%s\n' '$(BAKED_TEST_UI_DIR)' '$(BAKED_TEST_UI_FILES)' > $@.tmp
	@if ! cmp -s $@.tmp $@ 2>/dev/null; then mv $@.tmp $@; else rm -f $@.tmp; fi


$(BAKED_TEST_ASSETS_C): $(BAKER_BIN) $(BAKED_TEST_UI_FILES) $(BAKED_TEST_MANIFEST)
	@mkdir -p $(GEN_DIR)
	./$(BAKER_BIN) $(BAKED_TEST_ASSETS_H) $(BAKED_TEST_ASSETS_C) $(BAKED_TEST_UI_DIR) $(BAKED_TEST_UI_FILES)


$(BAKED_TEST_ASSETS_H): $(BAKED_TEST_ASSETS_C)
	@:


$(BAKED_TEST_ASSETS_O): $(BAKED_TEST_ASSETS_C) $(BAKED_TEST_ASSETS_H)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $(BAKED_TEST_ASSETS_C) -o $@


$(CELEBRATION_MANIFEST): FORCE
	@mkdir -p $(dir $@)
	@printf '%s:%s\n' '$(CELEBRATION_UI_DIR)' '$(CELEBRATION_UI_FILES)' > $@.tmp
	@if ! cmp -s $@.tmp $@ 2>/dev/null; then mv $@.tmp $@; else rm -f $@.tmp; fi


$(CELEBRATION_ASSETS_C): $(BAKER_BIN) $(CELEBRATION_UI_FILES) $(CELEBRATION_MANIFEST)
	@mkdir -p $(GEN_DIR)
	./$(BAKER_BIN) $(CELEBRATION_ASSETS_H) $(CELEBRATION_ASSETS_C) $(CELEBRATION_UI_DIR) $(CELEBRATION_UI_FILES)


$(CELEBRATION_ASSETS_H): $(CELEBRATION_ASSETS_C)
	@:


$(CELEBRATION_ASSETS_O): $(CELEBRATION_ASSETS_C) $(CELEBRATION_ASSETS_H)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $(CELEBRATION_ASSETS_C) -o $@




# --- Compile & link rules ---
$(OS_OBJ): $(OS_SRC)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(OS_CFLAGS) -MMD -MP -c $< -o $@


$(BUILD_DIR)/core/%.o: jenview/source/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@


$(BUILD_DIR)/user/%.o: source/%.c | $(ASSETS_H)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@


$(APP_BIN): $(USER_OBJS) $(ASSETS_O) $(CORE_OBJS) $(OS_OBJ)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(USER_OBJS) $(ASSETS_O) $(CORE_OBJS) $(OS_OBJ) $(OS_LDFLAGS) -o $@


$(BUILD_DIR)/window-test$(EXE_EXT): testing/window-test/window-test.c $(OS_OBJ) $(SYSWRAP_OBJ)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $< $(OS_OBJ) $(SYSWRAP_OBJ) $(OS_LDFLAGS) -o $@


$(BUILD_DIR)/lifecycle-test$(EXE_EXT): testing/lifecycle-test/lifecycle-test.c $(CORE_OBJS) $(OS_OBJ)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $< $(CORE_OBJS) $(OS_OBJ) $(OS_LDFLAGS) -o $@


$(BUILD_DIR)/assets-test$(EXE_EXT): testing/assets-test/assets-test.c $(CORE_OBJS) $(OS_OBJ)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $< $(CORE_OBJS) $(OS_OBJ) $(OS_LDFLAGS) -o $@


$(BUILD_DIR)/bindmem-test$(EXE_EXT): testing/bindmem-test/bindmem-test.c $(CORE_OBJS) $(OS_OBJ)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $< $(CORE_OBJS) $(OS_OBJ) $(OS_LDFLAGS) -o $@


$(BUILD_DIR)/baked-test$(EXE_EXT): testing/baked-test/baked-test.c $(BAKED_TEST_ASSETS_O) $(CORE_OBJS) $(OS_OBJ) | $(BAKED_TEST_ASSETS_H)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $< $(BAKED_TEST_ASSETS_O) $(CORE_OBJS) $(OS_OBJ) $(OS_LDFLAGS) -o $@


$(BUILD_DIR)/bridge-test$(EXE_EXT): testing/bridge-test/bridge-test.c $(CORE_OBJS) $(OS_OBJ)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $< $(CORE_OBJS) $(OS_OBJ) $(OS_LDFLAGS) -o $@


$(BUILD_DIR)/invoke-test$(EXE_EXT): testing/invoke-test/invoke-test.c $(CORE_OBJS) $(OS_OBJ)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $< $(CORE_OBJS) $(OS_OBJ) $(OS_LDFLAGS) -o $@


$(BUILD_DIR)/dispatch-test$(EXE_EXT): testing/dispatch-test/dispatch-test.c $(CORE_OBJS) $(OS_OBJ)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $< $(CORE_OBJS) $(OS_OBJ) $(OS_LDFLAGS) -o $@


$(BUILD_DIR)/hooks-test$(EXE_EXT): testing/hooks-test/hooks-test.c $(CORE_OBJS) $(OS_OBJ)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $< $(CORE_OBJS) $(OS_OBJ) $(OS_LDFLAGS) -o $@


$(BUILD_DIR)/controls-test$(EXE_EXT): testing/controls-test/controls-test.c $(CORE_OBJS) $(OS_OBJ)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $< $(CORE_OBJS) $(OS_OBJ) $(OS_LDFLAGS) -o $@


$(BUILD_DIR)/dialog-test$(EXE_EXT): testing/dialog-test/dialog-test.c $(CORE_OBJS) $(OS_OBJ)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $< $(CORE_OBJS) $(OS_OBJ) $(OS_LDFLAGS) -o $@


$(BUILD_DIR)/links-test$(EXE_EXT): testing/links-test/links-test.c $(CORE_OBJS) $(OS_OBJ)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $< $(CORE_OBJS) $(OS_OBJ) $(OS_LDFLAGS) -o $@


$(BUILD_DIR)/error-test$(EXE_EXT): testing/error-test/error-test.c $(CORE_OBJS) $(OS_OBJ)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $< $(CORE_OBJS) $(OS_OBJ) $(OS_LDFLAGS) -o $@


$(BUILD_DIR)/helloworld$(EXE_EXT): testing/helloworld/helloworld.c $(CORE_OBJS) $(OS_OBJ)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $< $(CORE_OBJS) $(OS_OBJ) $(OS_LDFLAGS) -o $@


$(BUILD_DIR)/celebration$(EXE_EXT): testing/celebration/celebration.c $(CELEBRATION_ASSETS_O) $(CORE_OBJS) $(OS_OBJ) | $(CELEBRATION_ASSETS_H)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $< $(CELEBRATION_ASSETS_O) $(CORE_OBJS) $(OS_OBJ) $(OS_LDFLAGS) -o $@


-include $(DEPS)
