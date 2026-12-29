// Host check for the edge cases of bsec_float_shims.c (values from libgcc's soft-float helpers):
//   cc -std=c2x -O2 -ffast-math hardfloat/test_bsec_float_shims.c hardfloat/bsec_float_shims.c -lm && ./a.out
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

int32_t __wrap___fixsfsi(uint32_t);
uint32_t __wrap___fixunssfsi(uint32_t);
int __wrap___eqsf2(uint32_t, uint32_t);
int __wrap___nesf2(uint32_t, uint32_t);
int __wrap___ltsf2(uint32_t, uint32_t);
int __wrap___lesf2(uint32_t, uint32_t);
int __wrap___gtsf2(uint32_t, uint32_t);
int __wrap___gesf2(uint32_t, uint32_t);
uint32_t __wrap___addsf3(uint32_t, uint32_t);

enum : uint32_t {
  ONE = 0x3f800000, TWO = 0x40000000, NEG_ONE = 0xbf800000, PZERO = 0, NZERO = 0x80000000,
  INF = 0x7f800000, NINF = 0xff800000, NAN_ = 0x7fc00000, NNAN = 0xffc00000,
};

int main(void) {
  // float -> int32: truncate, saturate by sign (NaN included)
  assert(__wrap___fixsfsi(0x3ff33333) == 1);             // 1.9
  assert(__wrap___fixsfsi(0xbff33333) == -1);            // -1.9
  assert(__wrap___fixsfsi(0x4effffff) == 2147483520);    // largest float below 2^31
  assert(__wrap___fixsfsi(0x4f000000) == INT32_MAX);     // 2^31
  assert(__wrap___fixsfsi(0xcf000000) == INT32_MIN);     // -2^31
  assert(__wrap___fixsfsi(0xcf000001) == INT32_MIN);
  assert(__wrap___fixsfsi(INF) == INT32_MAX && __wrap___fixsfsi(NINF) == INT32_MIN);
  assert(__wrap___fixsfsi(NAN_) == INT32_MAX && __wrap___fixsfsi(NNAN) == INT32_MIN);
  // float -> uint32: negatives give 0, too large / inf / +NaN give UINT32_MAX
  assert(__wrap___fixunssfsi(0x406ccccd) == 3);          // 3.7
  assert(__wrap___fixunssfsi(0xbf000000) == 0);          // -0.5
  assert(__wrap___fixunssfsi(NEG_ONE) == 0 && __wrap___fixunssfsi(NZERO) == 0);
  assert(__wrap___fixunssfsi(0x4f7fffff) == 4294967040u);  // largest float below 2^32
  assert(__wrap___fixunssfsi(0x4f800000) == UINT32_MAX);   // 2^32
  assert(__wrap___fixunssfsi(INF) == UINT32_MAX && __wrap___fixunssfsi(NINF) == 0);
  assert(__wrap___fixunssfsi(NAN_) == UINT32_MAX && __wrap___fixunssfsi(NNAN) == 0);
  // comparisons, including NaN on either side and signed zeros
  assert(__wrap___eqsf2(ONE, ONE) == 0 && __wrap___eqsf2(PZERO, NZERO) == 0 && __wrap___eqsf2(ONE, TWO) != 0);
  assert(__wrap___nesf2(ONE, TWO) != 0 && __wrap___nesf2(TWO, TWO) == 0);
  assert(__wrap___ltsf2(ONE, TWO) < 0 && __wrap___ltsf2(TWO, ONE) > 0 && __wrap___lesf2(TWO, TWO) == 0);
  assert(__wrap___gtsf2(TWO, ONE) > 0 && __wrap___gesf2(ONE, TWO) < 0);
  const uint32_t nans[] = {NAN_, NNAN};
  for (int i = 0; i < 2; i++) {
    const uint32_t n = nans[i];
    assert(__wrap___eqsf2(n, ONE) == 1 && __wrap___eqsf2(ONE, n) == 1 && __wrap___eqsf2(n, n) == 1);
    assert(__wrap___nesf2(n, ONE) == 1 && __wrap___nesf2(ONE, n) == 1);
    assert(__wrap___ltsf2(n, ONE) == 2 && __wrap___ltsf2(ONE, n) == 2 && __wrap___lesf2(n, n) == 2);
    assert(__wrap___gtsf2(n, ONE) == -2 && __wrap___gtsf2(ONE, n) == -2 && __wrap___gesf2(n, n) == -2);
  }
  assert(__wrap___addsf3(ONE, ONE) == TWO);
  puts("bsec_float_shims: all checks passed");
  return 0;
}
