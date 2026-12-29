// Float shims for Bosch's esp32c3 libalgobsec.a on RISC-V targets with an FPU
// (see bundle_libalgobsec.py, which points the library's float calls here with ld --wrap).
// The library is soft-float: it passes and expects floats as
// their bits in integer registers. The single-float ABI passes uint32_t there too, so each
// shim takes the bits, does the operation in hardware and returns the result's bits.
#include <math.h>
#include <stdint.h>
#include <string.h>

static inline float f_(uint32_t u) {
  float x;
  memcpy(&x, &u, sizeof x);
  return x;
}
static inline uint32_t u_(float x) {
  uint32_t u;
  memcpy(&u, &x, sizeof u);
  return u;
}

#define UNARY(name) \
  uint32_t __wrap_##name(uint32_t a) { return u_(name(f_(a))); }
#define BINARY(name) \
  uint32_t __wrap_##name(uint32_t a, uint32_t b) { return u_(name(f_(a), f_(b))); }
UNARY(atanf)
UNARY(expf)
UNARY(fabsf)
UNARY(floorf)
UNARY(log10f)
UNARY(logf)
UNARY(roundf)
UNARY(sinf)
UNARY(sqrtf)
BINARY(fmaxf)
BINARY(fminf)
BINARY(powf)

uint32_t __wrap___addsf3(uint32_t a, uint32_t b) { return u_(f_(a) + f_(b)); }
uint32_t __wrap___subsf3(uint32_t a, uint32_t b) { return u_(f_(a) - f_(b)); }
uint32_t __wrap___mulsf3(uint32_t a, uint32_t b) { return u_(f_(a) * f_(b)); }
uint32_t __wrap___divsf3(uint32_t a, uint32_t b) { return u_(f_(a) / f_(b)); }

// libgcc comparison results: eq/ne return 0 when equal; lt/le/gt/ge return <0, 0, >0 for
// less, equal, greater. Unordered (NaN) returns 1 for eq/ne, 2 for lt/le (so a < b is false)
// and -2 for gt/ge (so a > b is false). NaN is checked on the bits so -ffast-math can't drop it.
static inline int is_nan_(uint32_t u) { return (u & 0x7fffffffu) > 0x7f800000u; }
static int cmp_(uint32_t a, uint32_t b, int unordered) {
  if (is_nan_(a) || is_nan_(b))
    return unordered;
  const float x = f_(a), y = f_(b);
  return x < y ? -1 : x > y ? 1 : 0;
}
int __wrap___eqsf2(uint32_t a, uint32_t b) { return cmp_(a, b, 1) != 0; }
int __wrap___nesf2(uint32_t a, uint32_t b) { return cmp_(a, b, 1) != 0; }
int __wrap___ltsf2(uint32_t a, uint32_t b) { return cmp_(a, b, 2); }
int __wrap___lesf2(uint32_t a, uint32_t b) { return cmp_(a, b, 2); }
int __wrap___gtsf2(uint32_t a, uint32_t b) { return cmp_(a, b, -2); }
int __wrap___gesf2(uint32_t a, uint32_t b) { return cmp_(a, b, -2); }

// Out-of-range inputs, infinities and NaNs saturate by sign like libgcc's soft-float helpers,
// decided on the bits because the C cast is undefined there.
int32_t __wrap___fixsfsi(uint32_t a) {
  if ((a & 0x7fffffffu) >= 0x4f000000u)  // |x| >= 2^31, inf or NaN
    return (a >> 31) ? INT32_MIN : INT32_MAX;
  return (int32_t) f_(a);
}
uint32_t __wrap___fixunssfsi(uint32_t a) {
  if (a >> 31)  // negative (truncates to 0 or below), -inf or -NaN
    return 0;
  if (a >= 0x4f800000u)  // x >= 2^32, inf or NaN
    return UINT32_MAX;
  return (uint32_t) f_(a);
}
uint32_t __wrap___floatsisf(int32_t a) { return u_((float) a); }
uint32_t __wrap___floatunsisf(uint32_t a) { return u_((float) a); }
uint32_t __wrap___floatdisf(int64_t a) { return u_((float) a); }
uint32_t __wrap___truncdfsf2(double a) { return u_((float) a); }

// Referenced with -u in CMakeLists.txt: libalgobsec.a comes after this component's archive on
// the link line, so without it ld has already passed the shims when the library needs them.
void bsec_float_shims_anchor(void) {}
