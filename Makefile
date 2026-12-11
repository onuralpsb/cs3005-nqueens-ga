CC      ?= cc
CFLAGS  ?= -std=c11 -O2 -g -Wall -Wextra -Wpedantic -Wshadow -D_POSIX_C_SOURCE=200809L
LDLIBS  = -lm
SRC_LIB = src/rng.c src/util.c src/individual.c src/validator.c src/config.c \
          src/selection.c src/crossover.c src/mutation.c src/result.c src/ga.c \
          src/logger.c src/stats.c src/experiment.c
SRC_UI  = src/ui.c src/main.c

all: build/nqueens

build:
	mkdir -p build

build/nqueens: $(SRC_LIB) $(SRC_UI) src/*.h | build
	$(CC) $(CFLAGS) -Isrc $(SRC_LIB) $(SRC_UI) -o $@ $(LDLIBS)

build/run_tests: $(SRC_LIB) src/ui.c tests/test_main.c src/*.h | build
	$(CC) $(CFLAGS) -Isrc $(SRC_LIB) src/ui.c tests/test_main.c -o $@ $(LDLIBS)

test: build/run_tests
	./build/run_tests

# Sanitizer build: overflows, use-after-free, undefined behaviour (+ leaks on Linux;
# on macOS use: leaks --atExit -- ./build/run_tests).
test-asan:
	mkdir -p build
	$(CC) -std=c11 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer \
	  -Wall -Wextra -Wpedantic -Wshadow -D_POSIX_C_SOURCE=200809L -Isrc \
	  $(SRC_LIB) src/ui.c tests/test_main.c -o build/run_tests_asan $(LDLIBS)
	ASAN_OPTIONS=detect_leaks=$(if $(filter Linux,$(shell uname -s)),1,0) ./build/run_tests_asan

# Warnings treated as errors (used to prove the code is warning-free).
strict:
	mkdir -p build
	$(CC) $(CFLAGS) -Werror -Isrc $(SRC_LIB) $(SRC_UI) -o build/nqueens_strict $(LDLIBS)

clean:
	rm -rf build

.PHONY: all test test-asan strict clean
