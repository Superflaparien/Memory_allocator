#.SILENT:


# Default target: build all binaries
all: clean test-ex01 test-ex02 test-ex03 test-ex04 test-traces

# Generate corresponding binary names
BINARIES1 := $(patsubst %.cpp,%,$(wildcard tests/tests-ex01/*.cpp))
BINARIES2 := $(patsubst %.cpp,%,$(wildcard tests/tests-ex02/*.cpp))
BINARIES3 := $(patsubst %.cpp,%,$(wildcard tests/tests-ex03/*.cpp))
BINARIES4 := $(patsubst %.cpp,%,$(wildcard tests/tests-ex04/*.cpp))
BINARIES_TRACES := $(patsubst %.cpp,%,$(wildcard tests/tests-traces/*.cpp))
BINARIES_SINGLE := $(patsubst %.cpp,%,$(wildcard tests/tests-single/*.cpp))

OBJS1 := $(patsubst %.cpp,%.o,$(wildcard tests/tests-ex01/*.cpp))
OBJS2 := $(patsubst %.cpp,%.o,$(wildcard tests/tests-ex02/*.cpp))
OBJS3 := $(patsubst %.cpp,%.o,$(wildcard tests/tests-ex03/*.cpp))
OBJS4 := $(patsubst %.cpp,%.o,$(wildcard tests/tests-ex04/*.cpp))
OBJS_TRACES := $(patsubst %.cpp,%.o,$(wildcard tests/tests-traces/*.cpp))
OBJS_SINGLE := $(patsubst %.cpp,%.o,$(wildcard tests/tests-single/*.cpp))
BINS1 := $(patsubst %.o,%.exe,$(wildcard tests/tests-ex01/*.o))
BINS2 := $(patsubst %.o,%.exe,$(wildcard tests/tests-ex02/*.o))
BINS3 := $(patsubst %.o,%.exe,$(wildcard tests/tests-ex03/*.o))
BINS4 := $(patsubst %.o,%.exe,$(wildcard tests/tests-ex04/*.o))
BINS_TRACES := $(patsubst %.o,%.exe,$(wildcard tests/tests-traces/*.o))

test-ex01: $(BINARIES1)
	@echo "Testing Exercise 1..."
	@./grading.sh ex01 5

test-ex02: $(BINARIES2)
	@echo "Testing Exercise 2..."
	@./grading.sh ex02 5

test-ex03: $(BINARIES3)
	@echo "Testing Exercise 3..."
	@./grading.sh ex03 5

test-ex04: $(BINARIES4)
	@echo "Testing Exercise 4..."
	@./grading.sh ex04 5

test-traces: $(BINARIES_TRACES)
	@echo "Testing trace..."
	@./grading.sh traces 60

test-single: $(BINARIES_SINGLE)
	@echo "Testing single trace"
	@echo $(TRACE)
	@./grading.sh single 20 $(TRACE)

build-ex01: $(BINARIES1)
build-ex02: $(BINARIES2)
build-ex03: $(BINARIES3)
build-ex04: $(BINARIES4)
build-traces: $(BINARIES_TRACES)
build-single: $(BINARIES_SINGLE)
build: build-ex01 build-ex02 build-ex03 build-ex04 build-traces build-single 

tests/tests-ex01/%.o: tests/tests-ex01/%.cpp
	@g++ -g0 -std=c++17 -Iinc -Itests -c $< -o $@
tests/tests-ex02/%.o: tests/tests-ex02/%.cpp
	@g++ -g0 -std=c++17 -Iinc -Itests -c $< -o $@
tests/tests-ex03/%.o: tests/tests-ex03/%.cpp
	@g++ -g0 -std=c++17 -Iinc -Itests -c $< -o $@
tests/tests-ex04/%.o: tests/tests-ex04/%.cpp
	@g++ -g0 -std=c++17 -Iinc -Itests -c $< -o $@
tests/tests-traces/%.o: tests/tests-traces/%.cpp
	@g++ -g0 -std=c++17 -Iinc -Itests -c $< -o $@
tests/tests-single/%.o: tests/tests-single/%.cpp
	@g++ -g0 -std=c++17 -Iinc -Itests -c $< -o $@

prepare_obj: lib/memlib.o lib/testlib.o $(OBJS1) $(OBJS2) $(OBJS3) $(OBJS4) $(OBJS_TRACES) $(OBJS_SINGLE)

lib/memlib.o:
	@gcc -g0 -Iinc -c lib/memlib.c -o lib/memlib.o

lib/testlib.o:
	@gcc -g0 -Iinc -c lib/testlib.c -o lib/testlib.o

lib/ex.o:
	@gcc -g0 -Iinc -c lib/mm-segregated.c -o lib/ex.o

tests/tests-ex01/%.exe: tests/tests-ex01/%.o
	@g++ -g0 -std=c++17 $< lib/ex.o lib/memlib.o lib/testlib.o -lgtest_main -lgtest -o $@
tests/tests-ex02/%.exe: tests/tests-ex02/%.o
	@g++ -g0 -std=c++17 $< lib/ex.o lib/memlib.o lib/testlib.o -lgtest_main -lgtest -o $@
tests/tests-ex03/%.exe: tests/tests-ex03/%.o
	@g++ -g0 -std=c++17 $< lib/ex.o lib/memlib.o lib/testlib.o -lgtest_main -lgtest -o $@
tests/tests-ex04/%.exe: tests/tests-ex04/%.o
	@g++ -g0 -std=c++17 $< lib/ex.o lib/memlib.o lib/testlib.o -lgtest_main -lgtest -o $@
tests/tests-traces/%.exe: tests/tests-traces/%.o
	@g++ -g0 -std=c++17 $< lib/ex.o lib/memlib.o lib/testlib.o -lgtest_main -lgtest -o $@

prepare: prepare_obj
	@rm -f lib/*.c
	@rm -f tests/tests-ex0[0-9]/test-ex0[0-9]-[0-9].cpp
	@rm -f tests/tests-traces/test-traces-[0-9].cpp
	@rm -f tests/tests.hpp

merge_obj: lib/ex.o
merge_exe: $(BINS1) $(BINS2) $(BINS3) $(BINS4) $(BINS_TRACES)
merge_build: merge_obj merge_exe

#####
# Pattern rule to compile binaries
$(BINARIES1): %: %.cpp lib/mm-segregated.c lib/memlib.c lib/testlib.c
	@gcc -g -Iinc -c lib/mm-segregated.c -o lib/ex.o
	@gcc -g -Iinc -c lib/memlib.c -o lib/memlib.o
	@gcc -g -Iinc -c lib/testlib.c -o lib/testlib.o
	@g++ -g -std=c++17 -Iinc -Itests $< lib/ex.o lib/memlib.o lib/testlib.o -lgtest_main -lgtest -o $@

$(BINARIES2): %: %.cpp lib/mm-segregated.c lib/memlib.c lib/testlib.c
	@gcc -g -Iinc -c lib/mm-segregated.c -o lib/ex.o
	@gcc -g -Iinc -c lib/memlib.c -o lib/memlib.o
	@gcc -g -Iinc -c lib/testlib.c -o lib/testlib.o
	@g++ -g -std=c++17 -Iinc -Itests $< lib/ex.o lib/memlib.o lib/testlib.o -lgtest_main -lgtest -o $@

$(BINARIES3): %: %.cpp lib/mm-segregated.c lib/memlib.c lib/testlib.c
	@gcc -g -Iinc -c lib/mm-segregated.c -o lib/ex.o
	@gcc -g -Iinc -c lib/memlib.c -o lib/memlib.o
	@gcc -g -Iinc -c lib/testlib.c -o lib/testlib.o
	@g++ -g -std=c++17 -Iinc -Itests $< lib/ex.o lib/memlib.o lib/testlib.o -lgtest_main -lgtest -o $@

$(BINARIES4): %: %.cpp lib/mm-segregated.c lib/memlib.c lib/testlib.c
	@gcc -g -Iinc -c lib/mm-segregated.c -o lib/ex.o
	@gcc -g -Iinc -c lib/memlib.c -o lib/memlib.o
	@gcc -g -Iinc -c lib/testlib.c -o lib/testlib.o
	@g++ -g -std=c++17 -Iinc -Itests $< lib/ex.o lib/memlib.o lib/testlib.o -lgtest_main -lgtest -o $@

$(BINARIES_TRACES): %: %.cpp lib/mm-segregated.c lib/memlib.c lib/testlib.c
	@gcc -g -Iinc -c lib/mm-segregated.c -o lib/ex.o
	@gcc -g -Iinc -c lib/memlib.c -o lib/memlib.o
	@gcc -g -Iinc -c lib/testlib.c -o lib/testlib.o
	@g++ -g -std=c++17 -Iinc -Itests $< lib/ex.o lib/memlib.o lib/testlib.o -lgtest_main -lgtest -o $@

$(BINARIES_SINGLE): %: %.cpp lib/mm-segregated.c lib/memlib.c lib/testlib.c
	@gcc -g -Iinc -c lib/mm-segregated.c -o lib/ex.o
	@gcc -g -Iinc -c lib/memlib.c -o lib/memlib.o
	@gcc -g -Iinc -c lib/testlib.c -o lib/testlib.o
	@g++ -g -std=c++17 -Iinc -Itests $< lib/ex.o lib/memlib.o lib/testlib.o -lgtest_main -lgtest -o $@

# Clean target: remove compiled binaries
clean:
	@rm -f tests/tests-ex0[0-9]/test-ex0[0-9]-[0-9]
	@rm -f tests/tests-ex0[0-9]/test-ex0[0-9]-[0-9][0-9]
	@rm -f tests/tests-ex0[0-9]/test-ex0[0-9]-[0-9].o
	@rm -f tests/tests-ex0[0-9]/test-ex0[0-9]-[0-9][0-9].o
	@rm -f tests/tests-ex0[0-9]/test-ex0[0-9]-[0-9].exe
	@rm -f tests/tests-ex0[0-9]/test-ex0[0-9]-[0-9][0-9].exe
	@rm -f tests/tests-traces/test-traces-[0-9]
	@rm -f tests/tests-traces/test-traces-[0-9].o
	@rm -f tests/tests-traces/test-traces-[0-9].exe
	@rm -f tests/tests-single/test-single-[0-9]
	@rm -f tests/tests-single/test-single-[0-9].o
	@rm -f tests/tests.o
	@rm -f lib/*.o

.PHONY: all clean
