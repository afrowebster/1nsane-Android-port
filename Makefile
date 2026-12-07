CC ?= clang
OPT ?= -O2
CFLAGS = $(OPT) -g -fno-strict-aliasing -fwrapv -Wall -Wno-unused-label -Wno-unused-variable -Wno-unused-but-set-variable \
         -Wno-unused-function -Wno-parentheses-equality -Iruntime $(shell sdl2-config --cflags)
LDLIBS = $(shell sdl2-config --libs) -lGLESv2 -lm -lpthread -lz
GEN_SRC = $(wildcard gen/exe/*.c gen/ifc/*.c)
RT_SRC = runtime/rt.c runtime/heap.c runtime/game_glue.c $(wildcard win32/*.c) \
         platform/plat_sdl.c platform/settings.c platform/touch.c platform/fingers.c platform/clock.c platform/main_desktop.c platform/audio.c
OBJ = $(patsubst %.c,build/%.o,$(GEN_SRC) $(RT_SRC))

insane: $(OBJ)
	$(CC) -o $@ $(OBJ) $(LDLIBS)

build/gen/%.o: gen/%.c runtime/lifted.h runtime/cpu.h
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -I$(dir $<) -c -o $@ $<

build/%.o: %.c runtime/*.h win32/*.h platform/*.h
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c -o $@ $<

# tests of the modules that need neither the game nor a screen: make test
TESTS = widescreen install keys fingers clock drawqueue vertex
test: $(TESTS:%=build/tests/%)
	@set -e; for t in $^; do ./$$t; done
TEST_CC = @mkdir -p $(dir $@); $(CC) -g -O1 -Wall -fsanitize=address,undefined -Iruntime $(shell sdl2-config --cflags) -o $@ $(filter %.c,$^) -lm
build/tests/widescreen: tests/test_widescreen.c win32/widescreen.c win32/widescreen.h tests/test.h
	$(TEST_CC)
build/tests/install: tests/test_install.c platform/install.c platform/install.h tests/test.h
	$(TEST_CC)
build/tests/keys: tests/test_keys.c win32/keys.c win32/keys.h tests/test.h
	$(TEST_CC)
build/tests/fingers: tests/test_fingers.c platform/fingers.c win32/keys.c platform/fingers.h win32/keys.h tests/test.h
	$(TEST_CC)
build/tests/clock: tests/test_clock.c platform/clock.c platform/clock.h tests/test.h
	$(TEST_CC)
build/tests/drawqueue: tests/test_drawqueue.c win32/drawqueue.c win32/drawqueue.h win32/vertex.h tests/test.h
	$(TEST_CC)
build/tests/vertex: tests/test_vertex.c win32/vertex.c win32/widescreen.c win32/vertex.h win32/widescreen.h tests/test.h
	$(TEST_CC)

.PHONY: test clean
clean:
	rm -rf build insane
