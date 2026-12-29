#!/usr/bin/env python3
"""Link Bosch's soft-float esp32c3 libalgobsec.a for RISC-V targets with an FPU, unmodified.

Bosch ships no BSEC2 build for the ESP32-S31, P4 or H4, and their esp32c3 build uses the
soft-float ABI (floats passed in integer registers), while ESP-IDF builds the single-float
ABI (ilp32f) for chips with an FPU. The BSEC2 API only passes pointers and integers, so a
float only crosses between the two ABIs where the library calls single-precision libm
functions or libgcc's float helpers. This script:
  1. checks every outside call is one of those or known not to pass a float, and stops
     otherwise, so a new Bosch release can't silently pass a float the wrong way,
  2. links the library into one relocatable object with `ld -r --wrap=<name>` for each float
     call, which points them at __wrap_<name> in bsec_float_shims.c: those take and return
     the float's bits as uint32_t and do the maths on the FPU,
  3. keeps only the bsec_* API global in that object.
Bosch's archive is only read. The firmware link needs --no-warn-mismatch, since the
library's objects are still marked soft-float.

Usage: bundle_libalgobsec.py <cc> <nm> <objcopy> <libalgobsec.a> <output .o>
"""
import os
import subprocess
import sys

# Calls with a single-precision float argument or result: sent to __wrap_<name>.
WRAPPED = [
    "atanf", "expf", "fabsf", "floorf", "fmaxf", "fminf", "log10f", "logf", "powf",
    "roundf", "sinf", "sqrtf",
    "__addsf3", "__subsf3", "__mulsf3", "__divsf3",
    "__eqsf2", "__nesf2", "__ltsf2", "__lesf2", "__gtsf2", "__gesf2",
    "__fixsfsi", "__fixunssfsi", "__floatsisf", "__floatunsisf", "__floatdisf", "__truncdfsf2",
]
# Calls whose arguments and results are integers, pointers or doubles: the same under both ABIs.
ABI_NEUTRAL = {
    "memcpy", "memmove", "memset", "ceil", "fabs", "floor", "fmod", "pow", "trunc",
    "__adddf3", "__subdf3", "__muldf3", "__divdf3",
    "__eqdf2", "__nedf2", "__ltdf2", "__ledf2", "__gtdf2", "__gedf2",
    "__fixdfsi", "__fixdfdi", "__fixunsdfsi", "__floatsidf", "__floatunsidf", "__floatdidf",
}


def symbols(nm, path, *flags):
    out = subprocess.run([nm, *flags, path], capture_output=True, text=True, check=True).stdout
    return {line.split()[-1] for line in out.splitlines() if len(line.split()) >= 2}


def main(cc, nm, objcopy, src, dst):
    # Global definitions only: a local symbol in one object can't satisfy another object's import.
    external = symbols(nm, src, "-u") - symbols(nm, src, "-g", "--defined-only")
    unknown = external - set(WRAPPED) - ABI_NEUTRAL
    if unknown:
        sys.exit("libalgobsec.a calls functions with no known float ABI: " + ", ".join(sorted(unknown)))

    tmp = dst + ".tmp"
    wraps = [f"-Wl,--wrap={name}" for name in WRAPPED]
    subprocess.run([cc, "-nostdlib", "-r", "-o", tmp, *wraps,
                    "-Wl,--whole-archive", src, "-Wl,--no-whole-archive"], check=True)
    left = symbols(nm, tmp, "-u") & set(WRAPPED)
    if left:
        sys.exit("ld --wrap left float calls unredirected: " + ", ".join(sorted(left)))
    subprocess.run([objcopy, "--wildcard", "--keep-global-symbol=bsec_*", tmp, dst], check=True)
    os.remove(tmp)


if __name__ == "__main__":
    if len(sys.argv) != 6:
        sys.exit(__doc__)
    main(*sys.argv[1:])
