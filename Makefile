# FunyunOS build
#
#   make web      build the browser version into build/web/ (uses the fake SD card)
#   make serve    build it, then serve it at http://localhost:8000
#   make sdcard   rebuild the fake SD card in test/sdcard/
#   make clean    delete build/
#
# The browser build needs Emscripten in tools/emsdk (see CLAUDE.md).

SRC := src/main.c src/platform_sdl.c src/library.c src/level.c src/player.c src/search.c \
	src/character.c src/launch.c src/font.c src/style.c
HEADERS := $(wildcard src/*.h)

EMSDK := tools/emsdk
EMCC := $(EMSDK)/upstream/emscripten/emcc
# emcc needs Python 3.10 or newer; the Mac's own is 3.9, so use emsdk's.
# Full paths, because emcc changes folders while it works. (The project
# folder has a space in its path, so these are quoted where used.)
export EMSDK_PYTHON := $(CURDIR)/$(EMSDK)/python/3.13.3_64bit/bin/python3
export EM_CONFIG := $(CURDIR)/$(EMSDK)/.emscripten

WEB_FLAGS := -O2 -std=c99 -Wall -Wextra \
	-sUSE_SDL=1 -sSTB_IMAGE=1 -sALLOW_MEMORY_GROWTH=1 \
	-sEXPORTED_FUNCTIONS=_main,_funyun_test_frames,_funyun_test_search -sEXPORTED_RUNTIME_METHODS=ccall -sMINIFY_HTML=0 \
	--embed-file test/sdcard@/mnt/SDCARD \
	--shell-file web/shell.html

.PHONY: web serve sdcard dump clean

web: build/web/index.html

build/web/index.html: $(SRC) $(HEADERS) web/shell.html test/sdcard/Roms/recentlist.json
	@mkdir -p build/web
	"$(CURDIR)/$(EMCC)" $(SRC) $(WEB_FLAGS) -o $@

test/sdcard/Roms/recentlist.json: tools/make_fake_sdcard.py
	python3 tools/make_fake_sdcard.py

sdcard:
	python3 tools/make_fake_sdcard.py

serve: web
	@echo "Open http://localhost:8000 in your browser. Press Ctrl+C here to stop."
	python3 -m http.server 8000 --bind 127.0.0.1 --directory build/web

# Lists what FunyunOS reads from a card, on the Mac: make dump CARD=/Volumes/SDCARD
CARD ?= test/sdcard
dump:
	@mkdir -p build
	cc -std=c99 -Wall -Wextra -o build/dump test/dump_library.c src/library.c
	./build/dump "$(CARD)"

clean:
	rm -rf build
