#include "FLOAT.h"
#include <stdint.h>
#include <assert.h>

FLOAT F_mul_F(FLOAT a, FLOAT b) {
  // assert(0);
  // return 0;
  // return (FLOAT)(((int64_t)a * b) / (1 << 16));
  uint32_t ua = (a < 0 ? -(uint32_t)a : (uint32_t)a);
  uint32_t ub = (b < 0 ? -(uint32_t)b : (uint32_t)b);

  uint32_t a_hi = ua >> 16;
  uint32_t a_lo = ua & 0xffff;
  uint32_t b_hi = ub >> 16;
  uint32_t b_lo = ub & 0xffff;

  uint32_t result = (a_hi * b_hi << 16)
                  + a_hi * b_lo
                  + a_lo * b_hi
                  + ((a_lo * b_lo) >> 16);

  if ((a < 0) ^ (b < 0)) {
    assert(result <= 0x80000000u);
    return -(FLOAT)result;
  } else {
    assert(result <= 0x7fffffffu);
    return (FLOAT)result;
  }
}


static uint32_t div_u64_u32(uint32_t hi, uint32_t lo, uint32_t divisor) {
  uint32_t quotient = 0;
  uint32_t remainder = 0;
  int i;

  assert(divisor != 0);

  for (i = 47; i >= 0; i --) {
    uint32_t bit;

    if (i >= 32) {
      bit = (hi >> (i - 32)) & 1;
    } else {
      bit = (lo >> i) & 1;
    }

    remainder = (remainder << 1) | bit;
    if (remainder >= divisor) {
      remainder -= divisor;
      if (i < 32) {
        quotient |= 1u << i;
      } else {
        assert(0);
      }
    }
  }

  return quotient;
}


FLOAT F_div_F(FLOAT a, FLOAT b) {
  // assert(0);
  // return 0;
  assert(b != 0);
  // return (FLOAT)(((int64_t)a * (1 << 16)) / b);

  uint32_t ua = (a < 0 ? -(uint32_t)a : (uint32_t)a);
  uint32_t ub = (b < 0 ? -(uint32_t)b : (uint32_t)b);
  uint32_t quotient = div_u64_u32(ua >> 16, ua << 16, ub);

  if ((a < 0) ^ (b < 0)) {
    assert(quotient <= 0x80000000u);
    return -(FLOAT)quotient;
  } else {
    assert(quotient <= 0x7fffffffu);
    return (FLOAT)quotient;
  }
}

FLOAT f2F(float a) {
  /* You should figure out how to convert `a' into FLOAT without
   * introducing x87 floating point instructions. Else you can
   * not run this code in NEMU before implementing x87 floating
   * point instructions, which is contrary to our expectation.
   *
   * Hint: The bit representation of `a' is already on the
   * stack. How do you retrieve it to another variable without
   * performing arithmetic operations on it directly?
   */

  // assert(0);
  // return 0;
  union {
    float f;
    uint32_t u;
  } conv;

  conv.f = a;

  uint32_t bits = conv.u;
  uint32_t sign = bits >> 31;
  uint32_t exp_raw = (bits >> 23) & 0xff;
  uint32_t frac = bits & 0x7fffff;

  if (exp_raw == 0 && frac == 0) {
    return 0;
  }

  assert(exp_raw != 0xff);

  int exp;
  uint32_t mant;
  if (exp_raw == 0) {
    exp = -126;
    mant = frac;
  } else {
    exp = (int)exp_raw - 127;
    mant = (1 << 23) | frac;
  }

  int shift = exp - 7;
  // uint64_t val = shift >= 0 ? ((uint64_t)mant << shift)
  //                           : ((uint64_t)mant >> -shift);
  uint32_t val;
  if (shift >= 0) {
    assert(shift < 8);
    val = mant << shift;
  } else {
    int rshift = -shift;
    if (rshift >= 32) {
      val = 0;
    } else {
      val = mant >> rshift;
    }
  }

  // assert(val <= 0x7fffffff);
  assert(val <= 0x7fffffffu);
  return sign ? -(FLOAT)val : (FLOAT)val;
}

FLOAT Fabs(FLOAT a) {
  // assert(0);
  // return 0;
  return a < 0 ? -a : a;
}

/* Functions below are already implemented */

FLOAT Fsqrt(FLOAT x) {
  FLOAT dt, t = int2F(2);

  do {
    dt = F_div_int((F_div_F(x, t) - t), 2);
    t += dt;
  } while(Fabs(dt) > f2F(1e-4));

  return t;
}

FLOAT Fpow(FLOAT x, FLOAT y) {
  /* we only compute x^0.333 */
  FLOAT t2, dt, t = int2F(2);

  do {
    t2 = F_mul_F(t, t);
    dt = (F_div_F(x, t2) - t) / 3;
    t += dt;
  } while(Fabs(dt) > f2F(1e-4));

  return t;
}
