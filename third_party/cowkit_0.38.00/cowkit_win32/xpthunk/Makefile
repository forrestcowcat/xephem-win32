# CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
# 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
# cowkit_win32/xpthunk
# Builds xpthunk.o (one relocatable object: link it into every module that
# must load on XP) for i686 (default) or x86_64:
#   make                       ->  i686/xpthunk.o
#   make ARCH=x86_64           ->  x86_64/xpthunk.o
#   make CROSS=                (native MinGW: g++ / ld from the PATH)
# Warnings are not hidden; the log is in $(ARCH)/build.log.
ARCH  ?= i686
CROSS ?= $(ARCH)-w64-mingw32-
CXX   := $(CROSS)g++
LD    := $(CROSS)ld
CXXFLAGS := -O2 -std=gnu++11 -Wall -Wextra -fno-exceptions -fno-rtti
SRCS  := $(wildcard src/*.cpp)
OBJS  := $(patsubst src/%.cpp,$(ARCH)/%.o,$(SRCS))

$(ARCH)/xpthunk.o: $(OBJS)
	$(LD) -r -o $@ $(OBJS)

$(ARCH)/%.o: src/%.cpp src/xpthunk.h | $(ARCH)
	$(CXX) $(CXXFLAGS) -c $< -o $@ 2>> $(ARCH)/build.log || (cat $(ARCH)/build.log; false)

$(ARCH):
	mkdir -p $(ARCH)

clean:
	rm -rf i686 x86_64
.PHONY: clean
