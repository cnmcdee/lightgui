CXX      ?= g++
CXXFLAGS ?= -O2 -Wall -Wextra -std=c++17
GTKFLAGS := $(shell pkg-config --cflags gtk+-3.0)
GTKLIBS  := $(shell pkg-config --libs gtk+-3.0)
NPROC    := $(shell nproc 2>/dev/null || echo 4)
# Short git commit, baked into the binary for Help -> About
# (LIGHTGUI_GIT_HASH); "unknown" when built outside a git checkout.
GIT_HASH := $(shell git rev-parse --short HEAD 2>/dev/null || echo unknown)

# LightGUI -- C++/GTK designer (src/) + XFrame widgets (widgets/).
#   make            build the lightgui binary and all widget demos
#   make lightgui   build ./lightgui only
#   make widgets    build widgets/build (all widget demos + palette + layout)
#   make test       run the layout -> LightGUI seam test (no display needed)
#   make clean      remove built artefacts
#   ./ide           start the combined IDE (designer + palette + layout)
.PHONY: all lightgui widgets test clean

all: lightgui widgets

lightgui: src/main.cpp src/generator.cpp src/cmake_build.cpp src/project_io.cpp src/debugger.cpp src/debugger_ui.cpp src/preferences.cpp src/theme.cpp src/codeview.cpp src/model.h src/props.h src/events.h src/generator.h src/cmake_build.h src/project_io.h src/debugger.h src/debugger_ui.h src/preferences.h src/theme.h src/codeview.h src/xframe_palette.h src/indicators.h src/indicators_embedded.h src/drawings.h src/drawings_embedded.h ui/designer.ui
	$(CXX) $(CXXFLAGS) -DLIGHTGUI_GIT_HASH='"$(GIT_HASH)"' -o $@ src/main.cpp src/generator.cpp src/cmake_build.cpp src/project_io.cpp src/debugger.cpp src/debugger_ui.cpp src/preferences.cpp src/theme.cpp src/codeview.cpp $(GTKFLAGS) $(GTKLIBS)
src/indicators_embedded.h: src/indicators.h tools/embed_indicators.sh
	sh tools/embed_indicators.sh src/indicators.h $@

src/drawings_embedded.h: src/drawings.h tools/embed_drawings.sh
	sh tools/embed_drawings.sh src/drawings.h $@

widgets:
	cmake -S widgets -B widgets/build
	cmake --build widgets/build -j$(NPROC)

test:
	python3 widgets/tests/test_layout_to_lightgui.py

clean:
	rm -f lightgui
	rm -rf widgets/build
