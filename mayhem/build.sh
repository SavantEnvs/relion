#!/usr/bin/env bash
# mayhem/build.sh — relion: sanitized relion_lib + libFuzzer harnesses, and a normal-flags
# relion_lib + upstream catch2 test + known-answer oracle for mayhem/test.sh.
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
: "${STANDALONE_FUZZ_MAIN:=/opt/mayhem/StandaloneFuzzTargetMain.c}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS

cd "$SRC"
R123=/opt/toolchains/deps/random123-1.14.0/src

# relion's CMake replaces the compiler with mpicc/mpicxx (CMakeLists.txt SET(CMAKE_CXX_COMPILER
# ${MPI_CXX_COMPILER})); point Open MPI's wrappers at our clang, by name.
export OMPI_CC="$CC" OMPI_CXX="$CXX"

configure() { # <builddir> <c/cxx flags>
	cmake -S . -B "$1" -DGUI=OFF -DCUDA=OFF -DALTCPU=OFF -DFETCH_WEIGHTS=OFF \
		-DBUILD_SHARED_LIBS=OFF -DCMAKE_BUILD_TYPE=Release \
		-DCMAKE_C_FLAGS_RELEASE="-O1" -DCMAKE_CXX_FLAGS_RELEASE="-O1" \
		-DCMAKE_C_FLAGS="$2" -DCMAKE_CXX_FLAGS="$2" \
		-DFETCHCONTENT_SOURCE_DIR_RANDOM123="$R123" -DFETCHCONTENT_FULLY_DISCONNECTED=ON
}

# 1) sanitized + coverage-instrumented relion_lib (the fuzzed code). Build dirs match the upstream
#    .gitignore `build-*`. UBSan's alignment check is relaxed: relion reads binary formats by casting
#    byte buffers (e.g. renderEER.cpp:436 loads an unsigned int at any byte offset of the EER strip),
#    which halts on every real EER frame; all other ASan/UBSan checks stay on and halting.
FUZZ_CFLAGS="$SANITIZER_FLAGS -fno-sanitize=alignment -fsanitize=fuzzer-no-link $DEBUG_FLAGS"
configure build-fuzz "$FUZZ_CFLAGS"
cmake --build build-fuzz -j"$MAYHEM_JOBS" --target relion_lib

# Compile flags relion_lib was built with (definitions, include dirs incl. the generated
# macros/config headers in the build dir).
flags_of() { sed -n "s/^CXX_$2 = //p" "$1/src/apps/CMakeFiles/relion_lib.dir/flags.make"; }
MPI_LINK=$(mpicxx --showme:link)

build_harness() { # <name> <source> [extra cxxflags]
	local name=$1 src=$2; shift 2
	local defs incs
	defs=$(flags_of build-fuzz DEFINES); incs=$(flags_of build-fuzz INCLUDES)
	# shellcheck disable=SC2086
	$CXX $FUZZ_CFLAGS -O1 -std=c++14 -fopenmp $defs $incs -I"$SRC" "$@" \
		-c "$src" -o "build-fuzz/$name.o"
	# shellcheck disable=SC2086
	$CXX $FUZZ_CFLAGS $LIB_FUZZING_ENGINE -fopenmp "build-fuzz/$name.o" \
		build-fuzz/lsan_off.o build-fuzz/lib/librelion_lib.a $LIBS -o "/mayhem/$name"
	# shellcheck disable=SC2086
	$CXX $FUZZ_CFLAGS -fopenmp "build-fuzz/$name.o" build-fuzz/standalone_main.o \
		build-fuzz/lsan_off.o build-fuzz/lib/librelion_lib.a $LIBS -o "/mayhem/$name-standalone"
}
# A file-input target (Mayhemfile `<binary> @@`): its own main(), no libFuzzer runtime; it is its
# own reproducer, so no -standalone.
build_file_target() { # <name> <source>
	local name=$1 src=$2; shift 2
	local defs incs
	defs=$(flags_of build-fuzz DEFINES); incs=$(flags_of build-fuzz INCLUDES)
	# shellcheck disable=SC2086
	$CXX $FUZZ_CFLAGS -O1 -std=c++14 -fopenmp $defs $incs -I"$SRC" "$@" \
		-c "$src" -o "build-fuzz/$name.o"
	# shellcheck disable=SC2086
	$CXX $FUZZ_CFLAGS -fopenmp "build-fuzz/$name.o" \
		build-fuzz/lsan_off.o build-fuzz/lib/librelion_lib.a $LIBS -o "/mayhem/$name"
}
LIBS="-lfftw3 -lfftw3f -ltiff -lpng -ljpeg -lz $MPI_LINK -lpthread -lm"
$CXX $SANITIZER_FLAGS $DEBUG_FLAGS -c mayhem/lsan_off.cc -o build-fuzz/lsan_off.o
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o build-fuzz/standalone_main.o

H=mayhem/harnesses
build_harness fuzz_star        $H/fuzz_star.cpp
build_harness fuzz_mrc         $H/fuzz_image.cpp -DFUZZ_IMG_EXT='".mrcs"'
build_harness fuzz_spider      $H/fuzz_image.cpp -DFUZZ_IMG_EXT='".spi"'
build_harness fuzz_tiff        $H/fuzz_image.cpp -DFUZZ_IMG_EXT='".tif"'
build_harness fuzz_imagic      $H/fuzz_imagic.cpp
build_harness fuzz_eer         $H/fuzz_eer.cpp
build_harness fuzz_pdb         $H/fuzz_pdb.cpp
build_harness fuzz_scheme      $H/fuzz_scheme.cpp
build_harness fuzz_job         $H/fuzz_job.cpp
build_harness fuzz_micrograph  $H/fuzz_micrograph.cpp
build_harness fuzz_obsmodel    $H/fuzz_obsmodel.cpp
build_harness fuzz_tomoset     $H/fuzz_tomoset.cpp
build_file_target fuzz_symmetry $H/fuzz_symmetry.cpp
build_file_target fuzz_localsym $H/fuzz_localsym.cpp
build_harness fuzz_helix       $H/fuzz_helix.cpp
build_harness fuzz_imod        $H/fuzz_imod.cpp

# 2) normal-flags relion_lib + the upstream catch2 test (tests/ctf.cpp) + mayhem's known-answer
#    oracle (mayhem/tests/oracle.cpp) for mayhem/test.sh.
configure build-test "$COVERAGE_FLAGS"
cmake --build build-test -j"$MAYHEM_JOBS" --target relion_lib
TDEFS=$(flags_of build-test DEFINES); TINCS=$(flags_of build-test INCLUDES)
# shellcheck disable=SC2086
# catch2 v2 in tests/catch2 predates glibc 2.34's non-constant SIGSTKSZ; skip its signal handler.
$CXX -O1 -std=c++17 -fopenmp -DCATCH_CONFIG_NO_POSIX_SIGNALS $COVERAGE_FLAGS $TDEFS $TINCS -I"$SRC" -I"$SRC/tests" \
	tests/tests.cpp build-test/lib/librelion_lib.a $LIBS -o build-test/relion_catch2_tests
# shellcheck disable=SC2086
$CXX -O1 -std=c++14 -fopenmp $COVERAGE_FLAGS $TDEFS $TINCS -I"$SRC" \
	mayhem/tests/oracle.cpp build-test/lib/librelion_lib.a $LIBS -o build-test/relion_oracle
