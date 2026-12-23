# FunyunOS build
#
#   make web      build the browser version into build/web/ (uses the fake SD card)
#   make device   build the Miyoo app into build/device/ (inside the Miyoo
#                 toolchain container; GitHub Actions does this on each push)
#   make serve    build it, then serve it at http://localhost:8000
#   make sdcard   rebuild the fake SD card in test/sdcard/
#   make test     run the tests on this computer (GitHub runs them on each push)
#   make nettest  put together the small Miyoo network test in build/nettest/
#   make clean    delete build/
#
# The browser build needs Emscripten in tools/emsdk (see CLAUDE.md).

SRC := src/main.c src/platform_sdl.c src/paint.c src/library.c src/level.c src/player.c src/search.c \
	src/desk.c src/character.c src/appicon.c src/icons.c src/launch.c src/update.c src/wifi.c src/clock.c src/program.c src/font.c src/style.c src/computer.c src/scenery.c src/sound.c src/music.c src/vorbis.c src/sprites.c
HEADERS := $(wildcard src/*.h)

# The version is the one line in the file VERSION. To build one that says it's
# another version, for trying out updates: make device VERSION=0.3.0
VERSION := $(shell cat VERSION)
VERSION_FLAG := -DFUNYUN_VERSION='"$(VERSION)"'

EMSDK := tools/emsdk
EMCC := $(EMSDK)/upstream/emscripten/emcc
# emcc needs Python 3.10 or newer; the Mac's own is 3.9, so use emsdk's.
# Full paths, because emcc changes folders while it works. (The project
# folder has a space in its path, so these are quoted where used.)
export EMSDK_PYTHON := $(CURDIR)/$(EMSDK)/python/3.13.3_64bit/bin/python3
export EM_CONFIG := $(CURDIR)/$(EMSDK)/.emscripten

WEB_FLAGS := $(EXTRA) $(VERSION_FLAG) -O2 -std=c99 -Wall -Wextra \
	-sUSE_SDL=1 -sSTB_IMAGE=1 -sALLOW_MEMORY_GROWTH=1 \
	-sEXPORTED_FUNCTIONS=_main,_funyun_test_frames,_funyun_test_search,_funyun_test_hour,_funyun_test_battery,_funyun_test_update -sEXPORTED_RUNTIME_METHODS=ccall -sMINIFY_HTML=0 \
	--embed-file test/sdcard@/mnt/SDCARD --embed-file web/desk@/desk --embed-file web/desk2026@/desk2026 --embed-file web/music@/music \
	--shell-file web/shell.html

.PHONY: web device serve sdcard dump test test-game test-scripts test-update nettest clean

web: build/web/index.html

build/web/index.html: $(SRC) $(HEADERS) VERSION web/shell.html $(wildcard web/desk/*.png web/desk2026/*.png) $(wildcard web/music/*) test/sdcard/Roms/recentlist.json build/web/sqlite3.o
	@mkdir -p build/web
	"$(CURDIR)/$(EMCC)" $(SRC) build/web/sqlite3.o $(WEB_FLAGS) -o $@

# SQLite reads Onion's play-time database. It's big, so it's compiled once.
SQLITE_FLAGS := -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_OMIT_DEPRECATED \
	-DSQLITE_DEFAULT_MEMSTATUS=0 -DSQLITE_DQS=0
build/web/sqlite3.o: third-party/sqlite3/sqlite3.c
	@mkdir -p build/web
	"$(CURDIR)/$(EMCC)" -O2 -w $(SQLITE_FLAGS) -c $< -o $@

# ---- the Miyoo build ----
# CROSS_COMPILE and the SDL 1.2 libraries come from the toolchain container
# Onion uses (aemiii91/miyoomini-toolchain). The CPU flags are Onion's.
DEVICE := build/device
DEVICE_FLAGS := -O2 -std=gnu99 -Wall -marm -mtune=cortex-a7 -mfpu=neon-vfpv4 \
	-mfloat-abi=hard -march=armv7ve -Wl,-rpath=/mnt/SDCARD/.tmp_update/lib
DEVICE_LIBS := -lSDL -lSDL_image -lm -lpthread -ldl

device: $(SRC) $(HEADERS) VERSION third-party/sqlite3/sqlite3.c
	@mkdir -p $(DEVICE)/obj $(DEVICE)/App/FunyunOS
	$(CROSS_COMPILE)gcc -O2 -w $(SQLITE_FLAGS) -marm -mtune=cortex-a7 -mfpu=neon-vfpv4 \
		-mfloat-abi=hard -march=armv7ve -c third-party/sqlite3/sqlite3.c -o $(DEVICE)/obj/sqlite3.o
	$(CROSS_COMPILE)gcc $(DEVICE_FLAGS) $(VERSION_FLAG) $(SRC) $(DEVICE)/obj/sqlite3.o $(DEVICE_LIBS) \
		-o $(DEVICE)/App/FunyunOS/funyunos
	$(CROSS_COMPILE)strip $(DEVICE)/App/FunyunOS/funyunos
	cp device/App/FunyunOS/* $(DEVICE)/App/FunyunOS/
	cp -r web/desk $(DEVICE)/App/FunyunOS/desk
	cp -r web/desk2026 $(DEVICE)/App/FunyunOS/desk2026
	cp -r web/music $(DEVICE)/App/FunyunOS/music
	cp README.md LICENSE $(DEVICE)/App/FunyunOS/
	rm -rf $(DEVICE)/obj
	sh tools/make_files_list.sh $(DEVICE)/App/FunyunOS $(VERSION)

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
	$(MAKE) build/sqlite3-host.o
	cc -std=c99 -Wall -Wextra -o build/dump test/dump_library.c src/library.c build/sqlite3-host.o
	./build/dump "$(CARD)"

# ---- tests ----
# The game code minus main.c and SDL, with a stand-in screen, against the
# fake card. The sanitizers stop the test at any memory mistake.
TEST_SRC := $(filter-out src/main.c src/platform_sdl.c src/paint.c,$(SRC)) test/platform_stub.c test/test.c
TEST_FLAGS := -std=gnu99 -O1 -g -Wall -Wextra -fsanitize=address,undefined -fno-omit-frame-pointer

build/sqlite3-host.o: third-party/sqlite3/sqlite3.c
	@mkdir -p build
	cc -O1 -w $(SQLITE_FLAGS) -c $< -o $@

# "make -j3 test" runs the parts side by side.
test: test-game test-scripts test-update

test-game: build/sqlite3-host.o test/sdcard/Roms/recentlist.json
	cc $(TEST_FLAGS) $(VERSION_FLAG) $(TEST_SRC) build/sqlite3-host.o -lm -lpthread -o build/test
	./build/test

test-scripts:
	sh test/boot_test.sh
	sh test/clock_test.sh

test-update:
	sh test/update_test.sh

# A one-off app for the Miyoo: does Onion's curl reach GitHub with our
# certificate list? Copy build/nettest/FunyunNetTest into App on the card.
nettest:
	rm -rf build/nettest
	mkdir -p build/nettest/FunyunNetTest
	cp test/device/FunyunNetTest/* device/App/FunyunOS/cacert.pem device/App/FunyunOS/icon.png build/nettest/FunyunNetTest/

clean:
	rm -rf build
