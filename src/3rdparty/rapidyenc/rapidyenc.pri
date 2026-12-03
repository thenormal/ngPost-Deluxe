# rapidyenc (yEnc encoder and CRC32 with SIMD), see README.md in this folder.
#
# Only the encoder and the CRC32 are built (no decoder, no crcutil).
# Each kernel is in its own file and needs its own compiler flags (-mavx2...):
# the program checks the CPU when it starts and uses the best kernel it can,
# so the binary still runs on any x86 CPU (SSE2 or the generic code).
# A file built without its flags only contains an empty init function, so
# a compiler that does not know a flag only loses that kernel.

RAPIDYENC_DIR = $$PWD

INCLUDEPATH += $$RAPIDYENC_DIR
HEADERS     += $$RAPIDYENC_DIR/rapidyenc.h
DEFINES     += RAPIDYENC_DISABLE_DECODE=1 YENC_DISABLE_CRCUTIL=1

RY_IS_X86   = 0
RY_IS_ARM64 = 0
RY_IS_ARM32 = 0
contains(QT_ARCH, x86_64)|contains(QT_ARCH, i386): RY_IS_X86 = 1
contains(QT_ARCH, arm64)|contains(QT_ARCH, aarch64): RY_IS_ARM64 = 1
else: contains(QT_ARCH, arm): RY_IS_ARM32 = 1

msvc {
    RY_GROUP_PLAIN  = rapidyenc.cc src/platform.cc src/encoder.cc src/crc.cc \
                      src/encoder_sse2.cc src/encoder_ssse3.cc src/crc_folding.cc \
                      src/encoder_neon.cc src/encoder_rvv.cc src/crc_arm.cc src/crc_arm_pmull.cc src/crc_riscv.cc
    RY_GROUP_AVX    = src/encoder_avx.cc
    RY_FLAGS_AVX    = /arch:AVX
    RY_GROUP_AVX2   = src/encoder_avx2.cc src/crc_folding_256.cc
    RY_FLAGS_AVX2   = /arch:AVX2
    RY_GROUP_VBMI2  = src/encoder_vbmi2.cc
    RY_FLAGS_VBMI2  = /arch:AVX512
    RY_GROUPS = PLAIN AVX AVX2 VBMI2
} else:equals(RY_IS_X86, 1) {
    RY_GROUP_PLAIN  = rapidyenc.cc src/platform.cc src/encoder.cc src/crc.cc \
                      src/encoder_neon.cc src/encoder_rvv.cc src/crc_arm.cc src/crc_arm_pmull.cc src/crc_riscv.cc
    RY_GROUP_SSE2   = src/encoder_sse2.cc
    RY_FLAGS_SSE2   = -msse2
    RY_GROUP_SSSE3  = src/encoder_ssse3.cc
    RY_FLAGS_SSSE3  = -mssse3
    RY_GROUP_AVX    = src/encoder_avx.cc
    RY_FLAGS_AVX    = -mavx -mpopcnt
    RY_GROUP_AVX2   = src/encoder_avx2.cc
    RY_FLAGS_AVX2   = -mavx2 -mpopcnt -mbmi -mbmi2 -mlzcnt
    RY_GROUP_VBMI2  = src/encoder_vbmi2.cc
    RY_FLAGS_VBMI2  = -mavx512vbmi2 -mavx512vl -mavx512bw -mpopcnt -mbmi -mbmi2 -mlzcnt
    RY_GROUP_CLMUL  = src/crc_folding.cc
    RY_FLAGS_CLMUL  = -mssse3 -msse4.1 -mpclmul
    RY_GROUP_VCLMUL = src/crc_folding_256.cc
    RY_FLAGS_VCLMUL = -mavx2 -mvpclmulqdq -mpclmul
    RY_GROUPS = PLAIN SSE2 SSSE3 AVX AVX2 VBMI2 CLMUL VCLMUL
} else:equals(RY_IS_ARM64, 1) {
    RY_GROUP_PLAIN  = rapidyenc.cc src/platform.cc src/encoder.cc src/crc.cc \
                      src/encoder_sse2.cc src/encoder_ssse3.cc src/encoder_avx.cc src/encoder_avx2.cc \
                      src/encoder_vbmi2.cc src/crc_folding.cc src/crc_folding_256.cc \
                      src/encoder_neon.cc src/encoder_rvv.cc src/crc_riscv.cc
    RY_GROUP_ARMCRC = src/crc_arm.cc
    RY_FLAGS_ARMCRC = -march=armv8-a+crc
    RY_GROUP_PMULL  = src/crc_arm_pmull.cc
    RY_FLAGS_PMULL  = -march=armv8-a+crypto+crc
    RY_GROUPS = PLAIN ARMCRC PMULL
} else:equals(RY_IS_ARM32, 1) {
    RY_GROUP_PLAIN  = rapidyenc.cc src/platform.cc src/encoder.cc src/crc.cc \
                      src/encoder_sse2.cc src/encoder_ssse3.cc src/encoder_avx.cc src/encoder_avx2.cc \
                      src/encoder_vbmi2.cc src/crc_folding.cc src/crc_folding_256.cc \
                      src/encoder_rvv.cc src/crc_riscv.cc
    RY_GROUP_NEON   = src/encoder_neon.cc
    RY_FLAGS_NEON   = -mfpu=neon -march=armv7-a
    RY_GROUP_ARMCRC = src/crc_arm.cc
    RY_FLAGS_ARMCRC = -march=armv8-a+crc -mfpu=fp-armv8
    RY_GROUP_PMULL  = src/crc_arm_pmull.cc
    RY_FLAGS_PMULL  = -march=armv8-a+crypto+crc -mfpu=neon
    RY_GROUPS = PLAIN NEON ARMCRC PMULL
} else {
    # other CPUs: the generic code only
    RY_GROUP_PLAIN  = rapidyenc.cc src/platform.cc src/encoder.cc src/crc.cc \
                      src/encoder_sse2.cc src/encoder_ssse3.cc src/encoder_avx.cc src/encoder_avx2.cc \
                      src/encoder_vbmi2.cc src/crc_folding.cc src/crc_folding_256.cc \
                      src/encoder_neon.cc src/encoder_rvv.cc src/crc_arm.cc src/crc_arm_pmull.cc src/crc_riscv.cc
    RY_GROUPS = PLAIN
}

# flags for all the files of rapidyenc (no warnings: it is not our code)
msvc {
    RY_COMMON_FLAGS = /W0
} else {
    RY_COMMON_FLAGS = -w -fno-exceptions -fwrapv
    !contains(QMAKE_COMPILER, clang):equals(RY_IS_X86, 1): RY_COMMON_FLAGS += -mno-avx256-split-unaligned-load -mno-avx256-split-unaligned-store
}

# MinGW (GCC on Windows) can't align the stack on 32 bytes (GCC bug 54412): a 256-bit AVX
# register saved on the stack could crash the program. The 256-bit kernels are not built
# there (AVX with 128-bit registers is used instead, about 10 % slower), and on 32 bit
# Windows, where the stack may come aligned on 4 bytes only, each function realigns it.
mingw {
    DEFINES += YENC_DISABLE_AVX256=1
    contains(QT_ARCH, i386): RY_COMMON_FLAGS += -mstackrealign
}

# one extra compiler for each group of flags
for(group, RY_GROUPS) {
    ry_files = $$eval(RY_GROUP_$${group})
    RY_SOURCES_$${group} =
    for(f, ry_files): RY_SOURCES_$${group} += $$RAPIDYENC_DIR/$$f

    ry_flags = $$RY_COMMON_FLAGS $$eval(RY_FLAGS_$${group})
    ry_compiler = rapidyenc_$$lower($$group)

    $${ry_compiler}.name = rapidyenc $$lower($$group) ${QMAKE_FILE_IN}
    $${ry_compiler}.input = RY_SOURCES_$${group}
    $${ry_compiler}.dependency_type = TYPE_C
    $${ry_compiler}.variable_out = OBJECTS
    $${ry_compiler}.output = ${QMAKE_VAR_OBJECTS_DIR}ry_${QMAKE_FILE_IN_BASE}$$first(QMAKE_EXT_OBJ)
    msvc: $${ry_compiler}.commands = $$QMAKE_CXX -c $(CXXFLAGS) $$ry_flags $(INCPATH) -Fo${QMAKE_FILE_OUT} ${QMAKE_FILE_IN}
    else: $${ry_compiler}.commands = $$QMAKE_CXX -c $(CXXFLAGS) $$ry_flags $(INCPATH) ${QMAKE_FILE_IN} -o ${QMAKE_FILE_OUT}
    QMAKE_EXTRA_COMPILERS += $$ry_compiler
}
