# rapidyenc (yEnc encoder and CRC32)

Fast yEnc encoding and CRC32 of the Articles, with the SIMD instructions of the CPU
(SSE2, SSSE3, AVX, AVX2, AVX-512 VBMI2, NEON, RISC-V vector; PCLMUL / VPCLMUL / ARM CRC for the CRC32).
The best kernel is chosen when the program starts; the generic code runs on any other CPU.

- Origin: https://github.com/animetosho/rapidyenc (by Anime Tosho, the author of Nyuu and ParPar)
- Version: 1.1.1, commit `d223ecc92aa20e95e86827f341a7019ba7b62ecb` (8 October 2026)
- Used by ngPost Deluxe through `src/utils/Yenc.cpp` only; built by `rapidyenc.pri` (included by `src/ngPost.pri`)

## What is included

Only the encoder and the CRC32, the files unchanged:

- `rapidyenc.h`, `rapidyenc.cc`
- `src/`: `platform.cc`, `encoder*.cc`, `crc.cc`, `crc_folding.cc`, `crc_folding_256.cc`, `crc_arm.cc`,
  `crc_arm_pmull.cc`, `crc_riscv.cc` and the headers they need

Not included: the decoder (`RAPIDYENC_DISABLE_DECODE`), the crcutil library (`YENC_DISABLE_CRCUTIL`:
the generic CRC32 of rapidyenc, slice-by-4, is used instead on the CPUs without PCLMUL), the tools and the CMake files.

With MinGW (Windows), `YENC_DISABLE_AVX256` is defined: GCC there can't align the stack on 32 bytes
(GCC bug 54412), so the kernels with 256-bit registers are replaced by their 128-bit versions.
On 32 bit Windows the files are also built with `-mstackrealign`.

## Update

Copy the same files from a newer version, build, and run `python3 tests/run_tests.py <ngPost>`:
the test `test_yenc_unit` checks the output (decoding, CRC32, yEnc rules) and that every kernel
the CPU can run gives the same bytes.

## Licences

rapidyenc is Public Domain, or [CC0](https://creativecommons.org/publicdomain/zero/1.0/legalcode)
where Public Domain is not recognised.

`src/crc_folding.cc` and `src/crc_folding_256.cc` come from [zlib-ng](https://github.com/zlib-ng/zlib-ng)
(Intel's CRC32 folding with PCLMULQDQ, Copyright (C) 2013 Intel Corporation), under the zlib licence:

```
This software is provided 'as-is', without any express or implied
warranty.  In no event will the authors be held liable for any damages
arising from the use of this software.

Permission is granted to anyone to use this software for any purpose,
including commercial applications, and to alter it and redistribute it
freely, subject to the following restrictions:

1. The origin of this software must not be misrepresented; you must not
   claim that you wrote the original software. If you use this software
   in a product, an acknowledgment in the product documentation would be
   appreciated but is not required.
2. Altered source versions must be plainly marked as such, and must not be
   misrepresented as being the original software.
3. This notice may not be removed or altered from any source distribution.
```

Both licences are compatible with the GPL v3 of ngPost Deluxe.
