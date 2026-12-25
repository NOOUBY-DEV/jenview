APP_NAME ?= app
BUILD_DIR := build
CFLAGS ?= -std=c11 -Wall -Wextra -g


# --- Recursive wildcard helper (portable across Linux/macOS/Windows) ---
rwildcard = $(foreach d,$(wildcard $(1:=/*)),$(call rwildcard,$d,$2) $(filter $(subst *,%,$2),$d))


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
OS_CFLAGS :=
OS_LDFLAGS := -framework Cocoa -framework WebKit
else ifeq ($(DETECTED_OS),Windows)
OS_SRC := jenview/source/os-bindings/windows.c
OS_CFLAGS :=
OS_LDFLAGS := -luser32 -lole32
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

TEST_BINS := \
	$(BUILD_DIR)/window-test$(EXE_EXT) \
	$(BUILD_DIR)/lifecycle-test$(EXE_EXT) \
	$(BUILD_DIR)/assets-test$(EXE_EXT) \
	$(BUILD_DIR)/bindmem-test$(EXE_EXT) \
	$(BUILD_DIR)/bridge-test$(EXE_EXT) \
	$(BUILD_DIR)/dispatch-test$(EXE_EXT) \
	$(BUILD_DIR)/helloworld$(EXE_EXT)

DEPS := $(CORE_OBJS:.o=.d) $(OS_OBJ:.o=.d) $(USER_OBJS:.o=.d)




.PHONY: \
	build run build-run test init clean \
	window-test run-window-test \
	lifecycle-test run-lifecycle-test \
	assets-test run-assets-test \
	bindmem-test run-bindmem-test \
	bridge-test run-bridge-test \
	dispatch-test run-dispatch-test \
	helloworld run-helloworld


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
	@echo "[test] bridge-test" && ./$(BUILD_DIR)/bridge-test$(EXE_EXT)
	@echo "[test] dispatch-test" && ./$(BUILD_DIR)/dispatch-test$(EXE_EXT)
	@echo "[test] helloworld" && ./$(BUILD_DIR)/helloworld$(EXE_EXT)


init:
	@rm -rf testing compile-flags.txt .git .gitignore
	@mkdir -p source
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
			'                fprintf(stderr, "failed to initialize jenview\n");' \
			'                return 1;' \
			'        }' \
			'' \
			'        jenview_navigate(' \
			'                "data:text/html,<!doctype html><html>"' \
			'                "<body style=\"font-family:sans-serif;background:#181a1f;color:#e6e8ec;padding:32px\">"' \
			'                "<h1>jenview ready</h1>"' \
			'                "<p>Edit source/main.c and run <code>make build-run</code>.</p>"' \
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
	@echo "initialized workspace (removed testing, compile-flags.txt, .git, .gitignore)"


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

bridge-test: $(BUILD_DIR)/bridge-test$(EXE_EXT)
run-bridge-test: bridge-test
	./$(BUILD_DIR)/bridge-test$(EXE_EXT)

dispatch-test: $(BUILD_DIR)/dispatch-test$(EXE_EXT)
run-dispatch-test: dispatch-test
	./$(BUILD_DIR)/dispatch-test$(EXE_EXT)

helloworld: $(BUILD_DIR)/helloworld$(EXE_EXT)
run-helloworld: helloworld
	./$(BUILD_DIR)/helloworld$(EXE_EXT)




# --- Compile & link rules ---
$(OS_OBJ): $(OS_SRC)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(OS_CFLAGS) -MMD -MP -c $< -o $@


$(BUILD_DIR)/core/%.o: jenview/source/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@


$(BUILD_DIR)/user/%.o: source/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@


$(APP_BIN): $(USER_OBJS) $(CORE_OBJS) $(OS_OBJ)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(USER_OBJS) $(CORE_OBJS) $(OS_OBJ) $(OS_LDFLAGS) -o $@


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


$(BUILD_DIR)/bridge-test$(EXE_EXT): testing/bridge-test/bridge-test.c $(CORE_OBJS) $(OS_OBJ)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $< $(CORE_OBJS) $(OS_OBJ) $(OS_LDFLAGS) -o $@


$(BUILD_DIR)/dispatch-test$(EXE_EXT): testing/dispatch-test/dispatch-test.c $(CORE_OBJS) $(OS_OBJ)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $< $(CORE_OBJS) $(OS_OBJ) $(OS_LDFLAGS) -o $@


$(BUILD_DIR)/helloworld$(EXE_EXT): testing/helloworld/helloworld.c $(CORE_OBJS) $(OS_OBJ)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $< $(CORE_OBJS) $(OS_OBJ) $(OS_LDFLAGS) -o $@


-include $(DEPS)
