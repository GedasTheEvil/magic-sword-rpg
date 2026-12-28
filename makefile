## Magic Sword RPG by Gedas The Evil
# Forked from the dungeon-crawl makefile (plan engine-bootstrap): the same flags, load gate, checks and tidy, without
# the level, sim and release parts that game has. docs/development.md explains the targets.
CXX=g++
MARCH=-march=native
RM=rm -f
PLATFORM_DEFINES=-D_GNU_SOURCE=1
# ccache in front of the compiler: a rebuild after a branch switch hits the cache. NO_CCACHE=1 opts out.
ifndef NO_CCACHE
CCACHE:=$(shell command -v ccache 2>/dev/null)
endif
SDL_CFLAGS:=$(shell pkg-config --cflags sdl3)
SDL_LIBS:=$(shell pkg-config --libs sdl3)
FT_CFLAGS:=$(shell pkg-config --cflags freetype2)
FT_LIBS:=$(shell pkg-config --libs freetype2)
# -Wno-missing-field-initializers: a table row in designated initializers leaves out what it does not need.
GLAD_CFLAGS=-isystem external/glad/include
CXXFLAGS=-std=c++23 -Wall -Wextra -Wno-missing-field-initializers -pedantic -Wold-style-cast -O3 $(MARCH) $(SDL_CFLAGS) $(FT_CFLAGS) $(GLAD_CFLAGS) $(PLATFORM_DEFINES) -MMD -MP
TIDY_CPPFLAGS=-std=c++23 $(SDL_CFLAGS) $(FT_CFLAGS) $(GLAD_CFLAGS) -D_GNU_SOURCE=1
GL_LIBS=-lGL -lm -ldl $(FT_LIBS)
# The game loads GL through SDL (SDL_GL_GetProcAddress): no libGL link.
GAME_LIBS=-lm -ldl $(FT_LIBS)

SOURCES=$(sort $(wildcard src/*/*.cpp src/*/*/*.cpp))
BUILD=build
BIN=bin
# stb (PNG, Ogg) has no GL: in the base library, so the GL-free ones decode PNGs (the region maps). glad in render.
STB_OBJECT=$(BUILD)/external/stb/stb.o
GLAD_OBJECT=$(BUILD)/external/glad/glad.o
# cgltf (the skinned .glb models, plan skeletal-models) has no GL: in the model library.
CGLTF_OBJECT=$(BUILD)/external/cgltf/cgltf.o
EXTERNAL_OBJECTS=$(STB_OBJECT) $(GLAD_OBJECT) $(CGLTF_OBJECT)

# Libraries, each on top of the ones before it: base <- model <- world <- rules <- render <- the game and the tools.
# tools/check_layers.sh (make layers) keeps them apart: base and model have no GL, no library has SDL, and each
# includes only its own headers and those of the libraries under it. One directory per library: a new file there is
# part of it. New libraries (world, rules, sim) get a row here and in `layers` (docs/development.md, Libraries).
BASE_LIB_SOURCES=$(sort $(wildcard src/core/*.cpp src/core/*/*.cpp))
BASE_LIB_HEADERS=$(wildcard src/core/*.h src/core/*/*.h)
MODEL_LIB_SOURCES=$(sort $(wildcard src/model/*.cpp src/model/*/*.cpp))
MODEL_LIB_HEADERS=$(wildcard src/model/*.h src/model/*/*.h)
WORLD_LIB_SOURCES=$(sort $(wildcard src/world/*.cpp src/world/*/*.cpp))
WORLD_LIB_HEADERS=$(wildcard src/world/*.h src/world/*/*.h)
RULES_LIB_SOURCES=$(sort $(wildcard src/rules/*.cpp src/rules/*/*.cpp))
RULES_LIB_HEADERS=$(wildcard src/rules/*.h src/rules/*/*.h)
RENDER_LIB_SOURCES=$(sort $(wildcard src/render/*.cpp src/render/*/*.cpp))
RENDER_LIB_HEADERS=$(wildcard src/render/*.h src/render/*/*.h)
BASE_LIB=$(BUILD)/libbase.a
MODEL_LIB=$(BUILD)/libmodel.a
WORLD_LIB=$(BUILD)/libworld.a
RULES_LIB=$(BUILD)/librules.a
RENDER_LIB=$(BUILD)/librender.a
BASE_LIB_OBJECTS=$(BASE_LIB_SOURCES:%.cpp=$(BUILD)/%.o) $(STB_OBJECT)
MODEL_LIB_OBJECTS=$(MODEL_LIB_SOURCES:%.cpp=$(BUILD)/%.o) $(CGLTF_OBJECT)
WORLD_LIB_OBJECTS=$(WORLD_LIB_SOURCES:%.cpp=$(BUILD)/%.o)
RULES_LIB_OBJECTS=$(RULES_LIB_SOURCES:%.cpp=$(BUILD)/%.o)
RENDER_LIB_OBJECTS=$(RENDER_LIB_SOURCES:%.cpp=$(BUILD)/%.o) $(GLAD_OBJECT)
LIBS=$(RENDER_LIB) $(RULES_LIB) $(WORLD_LIB) $(MODEL_LIB) $(BASE_LIB)

EXECUTABLE=$(BIN)/game
APP_SOURCES=$(filter-out $(BASE_LIB_SOURCES) $(MODEL_LIB_SOURCES) $(WORLD_LIB_SOURCES) $(RULES_LIB_SOURCES) $(RENDER_LIB_SOURCES),$(SOURCES))
APP_OBJECTS=$(APP_SOURCES:%.cpp=$(BUILD)/%.o)

# The SDL window with its GL context (src/game/gl_window.h): the game's; the tools link this file alone.
GL_WINDOW_OBJECT=$(BUILD)/src/game/gl_window.o

VIEWER_SOURCES=$(wildcard tools/model-viewer/*.cpp)
VIEWER_OBJECTS=$(VIEWER_SOURCES:%.cpp=$(BUILD)/%.o) $(GL_WINDOW_OBJECT)
VIEWER=$(BIN)/model-viewer

# bin/tablecheck (plan data-tables): every table, every map, every file they name. No GL: the GL-free libraries only.
TABLECHECK_SOURCES=$(wildcard tools/tablecheck/*.cpp)
TABLECHECK_OBJECTS=$(TABLECHECK_SOURCES:%.cpp=$(BUILD)/%.o)
TABLECHECK=$(BIN)/tablecheck

# bin/mapcheck (plan map-check): every map playable, on the GL-free libraries (the movement's own body). The render
# headers it reads are constants only (the flames' light, MAX_LIGHTS): no GL is linked.
MAPCHECK_SOURCES=$(wildcard tools/mapcheck/*.cpp)
MAPCHECK_OBJECTS=$(MAPCHECK_SOURCES:%.cpp=$(BUILD)/%.o)
MAPCHECK=$(BIN)/mapcheck

# bin/balance (plan balance-report): the numbers of tools/balance.py, by the game's own rules.
BALANCE_SOURCES=$(wildcard tools/balance/*.cpp)
BALANCE_OBJECTS=$(BALANCE_SOURCES:%.cpp=$(BUILD)/%.o)
BALANCE=$(BIN)/balance
# bin/fightsim (plan fight-sim): the tries of tools/fight_sim.py, by the game's own fight; bin/balance's party.
FIGHTSIM_SOURCES=$(wildcard tools/fightsim/*.cpp)
FIGHTSIM_OBJECTS=$(FIGHTSIM_SOURCES:%.cpp=$(BUILD)/%.o) $(BUILD)/tools/balance/party.o
FIGHTSIM=$(BIN)/fightsim

# Unit tests (doctest) of the library code, no GL context needed. The audio mixer runs on SDL's dummy driver.
UNIT_SOURCES=$(wildcard tests/unit/*.cpp)
UNIT_OBJECTS=$(UNIT_SOURCES:%.cpp=$(BUILD)/%.o) $(BUILD)/src/audio/mixer.o $(BUILD)/src/audio/sound.o
UNIT=$(BIN)/unit

TIDY_SOURCES=$(SOURCES) $(VIEWER_SOURCES) $(TABLECHECK_SOURCES) $(MAPCHECK_SOURCES) $(BALANCE_SOURCES) $(FIGHTSIM_SOURCES)
DEPS=$(patsubst %.cpp,$(BUILD)/%.d,$(TIDY_SOURCES) $(UNIT_SOURCES)) $(EXTERNAL_OBJECTS:.o=.d)

CLANG_TIDY?=clang-tidy

# Every real compile, link and clang-tidy goes through one load gate (tools/load_gate.sh): a job cap, idle-core, memory and
# swap floors, shared by all runs at once.
GATE=./tools/load_gate.sh run
# With ccache the gate sits behind it (tools/gate_compiler.sh): a cached object does not wait for a turn.
ifneq ($(CCACHE),)
COMPILE=CCACHE_PREFIX=$(CURDIR)/tools/gate_compiler.sh $(CCACHE) $(CXX)
else
COMPILE=$(GATE) $(CXX)
endif
ifeq ($(filter -j% j%,$(MAKEFLAGS)),)
MAKEFLAGS+=-j$(shell ./tools/load_gate.sh jobs) --output-sync=line
endif
# Where a job held back says so at once (plan gate-renders): the outermost make's own stderr, past --output-sync.
ifndef GATE_NOTE
export GATE_NOTE:=/proc/$(shell echo $$PPID)/fd/2
endif
export GATE_STATS:=$(BUILD)/.gate-build
$(shell rm -f $(GATE_STATS))
GATE_REPORT=@./tools/load_gate.sh report build

.PHONY: all check clean format format-check format-check-changed layers tidy tidy-push tidy-all complexity tidy-fix model-viewer run-model-viewer unit unit-serial shot test bench

# The game and every tool, so a change to shared code cannot break a tool unseen.
all: $(EXECUTABLE) $(VIEWER) $(UNIT) $(TABLECHECK) $(MAPCHECK) $(BALANCE) $(FIGHTSIM)
	$(GATE_REPORT)

$(EXECUTABLE): $(APP_OBJECTS) $(LIBS)
	@mkdir -p $(@D)
	$(GATE) $(CXX) $^ -o $@ $(GAME_LIBS) $(SDL_LIBS)

# Each archive also depends on the makefile: a file moved into a library is older than the archive.
$(BASE_LIB): $(BASE_LIB_OBJECTS) makefile
	$(RM) $@
	$(AR) rcs $@ $(filter %.o,$^)

$(MODEL_LIB): $(MODEL_LIB_OBJECTS) makefile
	$(RM) $@
	$(AR) rcs $@ $(filter %.o,$^)

$(WORLD_LIB): $(WORLD_LIB_OBJECTS) makefile
	$(RM) $@
	$(AR) rcs $@ $(filter %.o,$^)

$(RULES_LIB): $(RULES_LIB_OBJECTS) makefile
	$(RM) $@
	$(AR) rcs $@ $(filter %.o,$^)

$(RENDER_LIB): $(RENDER_LIB_OBJECTS) makefile
	$(RM) $@
	$(AR) rcs $@ $(filter %.o,$^)

$(BUILD)/%.o: %.cpp
	@mkdir -p $(@D)
	$(COMPILE) $(CXXFLAGS) -c $< -o $@

# The doctest runner: doctest's own code, without our warnings.
$(BUILD)/tests/unit/main.o: tests/unit/main.cpp
	@mkdir -p $(@D)
	$(COMPILE) $(CXXFLAGS) -w -c $< -o $@

$(BUILD)/external/%.o: external/%.cpp
	@mkdir -p $(@D)
	$(COMPILE) $(CXXFLAGS) -w -c $< -o $@

# The test sources themselves with -O1 (plan unit-tests-o1): a third less compile time. The libraries they test are the
# game's own objects.
$(BUILD)/tests/unit/%.o: CXXFLAGS := $(patsubst -O3,-O1,$(CXXFLAGS))

# The GL core path's matrices round as Mesa's: no fused multiply-add, or an edge pixel flips between machines.
$(BUILD)/src/render/gl/mat4.o: CXXFLAGS += -ffp-contract=off

clean:
	rm -rf $(BUILD) $(BIN)

FORMAT_FILES=$(wildcard src/*/*.h src/*/*.cpp src/*/*/*.h src/*/*/*.cpp tools/model-viewer/*.h tools/model-viewer/*.cpp tools/tablecheck/*.cpp tools/mapcheck/*.cpp tools/balance/*.h tools/balance/*.cpp tools/fightsim/*.h tools/fightsim/*.cpp tests/unit/*.cpp)

format:
	@clang-format -i $(FORMAT_FILES)

# Fails on a file `make format` would change, or one clang-format does not leave stable.
format-check:
	@./tools/check_format.sh $(FORMAT_FILES)

format-check-changed:
	@./tools/check_format.sh --changed $(FORMAT_FILES)

# `make layers` (run by every tidy): the libraries kept apart, and the legacy-GL ban (tools/gl_legacy.py).
layers:
	@./tools/check_layers.sh base $(BASE_LIB_SOURCES) $(BASE_LIB_HEADERS) -- model $(MODEL_LIB_SOURCES) $(MODEL_LIB_HEADERS) -- world $(WORLD_LIB_SOURCES) $(WORLD_LIB_HEADERS) -- rules $(RULES_LIB_SOURCES) $(RULES_LIB_HEADERS) -- render $(RENDER_LIB_SOURCES) $(RENDER_LIB_HEADERS)
	@python3 -I tools/gl_legacy.py check

tidy-fix: export GATE_STATS=$(BUILD)/.gate-tidy
tidy-fix:
	@mkdir -p $(BUILD)
	$(GATE) $(CLANG_TIDY) $(TIDY_SOURCES) --fix -- $(TIDY_CPPFLAGS); \
		code=$$?; ./tools/load_gate.sh report tidy-fix; exit $$code

# `make tidy`: clang-tidy on the sources changed since the merge base with main, and per changed header one source
# that includes it; `make tidy-push`: the changes since origin/main with every source that includes a changed header,
# run before a push; `make tidy-all`: every source. All fail on any warning: the tree is kept clean (tools/tidy.sh).
tidy: export GATE_STATS=$(BUILD)/.gate-tidy
tidy: layers
	@mkdir -p $(BUILD) && rm -f $(GATE_STATS)
	@./tools/tidy.sh changed $(TIDY_SOURCES) -- $(TIDY_CPPFLAGS); code=$$?; ./tools/load_gate.sh report tidy; exit $$code

tidy-push: export GATE_STATS=$(BUILD)/.gate-tidy
tidy-push: export TIDY_FANOUT=all
tidy-push: export TIDY_BASE=origin/main
tidy-push: layers
	@mkdir -p $(BUILD) && rm -f $(GATE_STATS)
	@./tools/tidy.sh changed $(TIDY_SOURCES) -- $(TIDY_CPPFLAGS); code=$$?; ./tools/load_gate.sh report tidy; exit $$code

tidy-all: export GATE_STATS=$(BUILD)/.gate-tidy
tidy-all: layers
	@mkdir -p $(BUILD) && rm -f $(GATE_STATS)
	@./tools/tidy.sh all $(TIDY_SOURCES) -- $(TIDY_CPPFLAGS); code=$$?; ./tools/load_gate.sh report tidy; exit $$code

# `make complexity [THRESHOLD=N]`: functions above a cognitive complexity, most complex first. A report, not a check.
complexity:
	@python3 -I tools/code_map.py complexity --threshold $(or $(THRESHOLD),25) $(TIDY_SOURCES) -- $(TIDY_CPPFLAGS)

# `make check`: everything a change needs before its commit (tools/check_stages.sh): build, plan and docs checks,
# format, then tidy and unit tests at the same time.
check:
	+@./tools/check_stages.sh

model-viewer: $(VIEWER)

$(VIEWER): $(VIEWER_OBJECTS) $(LIBS)
	@mkdir -p $(@D)
	$(GATE) $(CXX) $^ -o $@ $(GL_LIBS) $(SDL_LIBS)

run-model-viewer: $(VIEWER)
	$(VIEWER) $(ARGS)

$(TABLECHECK): $(TABLECHECK_OBJECTS) $(RULES_LIB) $(WORLD_LIB) $(MODEL_LIB) $(BASE_LIB)
	@mkdir -p $(@D)
	$(GATE) $(CXX) $^ -o $@ -lm

$(MAPCHECK): $(MAPCHECK_OBJECTS) $(RULES_LIB) $(WORLD_LIB) $(MODEL_LIB) $(BASE_LIB)
	@mkdir -p $(@D)
	$(GATE) $(CXX) $^ -o $@ -lm

$(BALANCE): $(BALANCE_OBJECTS) $(RULES_LIB) $(WORLD_LIB) $(MODEL_LIB) $(BASE_LIB)
	@mkdir -p $(@D)
	$(GATE) $(CXX) $^ -o $@ -lm

$(FIGHTSIM): $(FIGHTSIM_OBJECTS) $(RULES_LIB) $(WORLD_LIB) $(MODEL_LIB) $(BASE_LIB)
	@mkdir -p $(@D)
	$(GATE) $(CXX) $^ -o $@ -lm

$(UNIT): $(UNIT_OBJECTS) $(LIBS)
	@mkdir -p $(@D)
	$(GATE) $(CXX) $^ -o $@ $(SDL_LIBS) $(FT_LIBS)

# `make unit`: the unit tests in parallel shards (tools/unit_shards.sh); `make unit-serial` in one process.
unit: $(UNIT)
	$(GATE_REPORT)
	@./tools/unit_shards.sh $(UNIT)

unit-serial: $(UNIT)
	$(GATE_REPORT)
	$(UNIT)

# `make test [SCENARIO=tests/scenarios/x.txt ...]`: the unit tests, then the scenario scripts (default: every
# tests/scenarios/*.txt), headless and in parallel (tools/run_scenarios.sh; plan scenario-runner, docs/testing.md).
test: $(EXECUTABLE) unit
	@./tools/run_scenarios.sh $(SCENARIO)

# `make shot [OUT=tests/out/shot.png]`: the game's first frames, headless, to a PNG (docs/testing.md).
shot: $(EXECUTABLE)
	@mkdir -p tests/out
	xvfb-run -a -s "-screen 0 1280x1024x24" timeout -k 5 30 $(EXECUTABLE) --shot $(or $(OUT),tests/out/shot.png)

# `make bench [SIZE=2560x1440]`: every benchmark spot in a window, VSync off, about two minutes; the summary in
# tests/out/bench/summary.txt (tools/bench.sh, docs/development.md, Performance). HEADLESS=1 for agents.
bench: $(EXECUTABLE)
	@./tools/bench.sh $(if $(SIZE),--size $(SIZE))

-include $(DEPS)
