# Task runner on top of CMake (Ninja does the real build).
# Recipes call only cmake, so they work whether make uses cmd or sh.
#
#   make                               build everything
#   make SSRApp                        build + run SSRApp
#   make SSRApp ARGS="--scene sponza"  build + run with arguments
#   make help                          list all commands

# ---- settings (override on the command line: make run APP=SSRApp ARGS="...") ----
BUILD ?= build
APP   ?= SSRApp
ARGS  ?=
APPS  := CubeMapReflectionApp PlanarReflectionApp SSRApp

.PHONY: all build configure run rebuild clean release help $(APPS)

all: build

# configure only if the build folder doesn't exist yet
$(BUILD)/build.ninja:
	cmake -B $(BUILD)

configure:
	cmake -B $(BUILD)

build: $(BUILD)/build.ninja
	cmake --build $(BUILD)

# build one app, then run it from the project root (so Shaders/ and Assets/ resolve)
run: $(BUILD)/build.ninja
	cmake --build $(BUILD) --target $(APP)
	cmake -E chdir . $(BUILD)/src/apps/$(APP).exe $(ARGS)

# shortcuts: make SSRApp, make PlanarReflectionApp, make CubeMapReflectionApp
$(APPS): $(BUILD)/build.ninja
	cmake --build $(BUILD) --target $@
	cmake -E chdir . $(BUILD)/src/apps/$@.exe $(ARGS)

rebuild: $(BUILD)/build.ninja
	cmake --build $(BUILD) --clean-first

# removes compiled objects only; keeps build/_deps (no re-download)
clean:
	cmake --build $(BUILD) --target clean

release:
	cmake -B build-release -DCMAKE_BUILD_TYPE=Release
	cmake --build build-release

help:
	@echo make / make build      - build everything
	@echo make SSRApp            - build + run SSRApp
	@echo make PlanarReflectionApp / make CubeMapReflectionApp
	@echo make run APP=X ARGS=.. - build + run X with arguments
	@echo make configure         - re-run cmake configure
	@echo make rebuild           - full rebuild of the project
	@echo make clean             - remove compiled objects, keep downloads
	@echo make release           - Release build in build-release/
