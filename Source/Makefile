.DEFAULT_GOAL := vst3
FILES_UI = Editor.cpp
ifeq ($(PORTABLE_UI),1)
UI_TYPE = opengl
else
UI_TYPE = cairo
include graphics.mk
endif
NAME = Foundry
FILES_DSP = Foundry.cpp
DPF_PATH = DPF
DPF_BUILD_DIR = build
DPF_TARGET_DIR = ../bin
ifeq ($(MULTI),1)
NAME = FoundryMulti
DPF_BUILD_DIR = build-multi
endif
include DPF/Makefile.plugins.mk
all: vst3
BUILD_CXX_FLAGS += -std=c++20
ifeq ($(PORTABLE_UI),1)
BUILD_CXX_FLAGS += -DFOUNDRY_PORTABLE_UI -DNOMINMAX
ifeq ($(WINDOWS),true)
EXTRA_UI_LIBS += -lole32 -lshell32 -luuid
endif
else
EXTRA_UI_LIBS += build/bgfx.o build/bimg.o build/bx.o -l:libcairo.so.2 -l:libX11.so.6 -l:libX11-xcb.so.1 -l:libxcb.so.1 -ldl -pthread -l:libXext.so.6 -l:libXrandr.so.2
BUILD_CXX_FLAGS += -Ivendor/bgfx/include
$(BUILD_DIR)/Editor.cpp.o: build/bgfx.o build/bimg.o build/bx.o
render-test: graphics
	$(CXX) -std=c++20 -O2 -Ivendor/bgfx/include -I. tests/render-test.cpp $(EXTRA_UI_LIBS) -Wl,--gc-sections -o build/render-test
	build/render-test
endif
ifeq ($(MULTI),1)
BUILD_CXX_FLAGS += -DFOUNDRY_MULTI
endif
