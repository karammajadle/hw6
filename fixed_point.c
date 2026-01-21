
#include "fixed_point.h"
#include <stdio.h>
#include <stdint.h>

/* Helper: power of two as int32_t */
static int32_t pow2_i32(int16_t q) {
    return (q <= 0) ? 1 : (1L << q);
}

void print_fixed(int16_t raw, int16_t q) {
    /* Print as signed decimal with exactly 6 digits after the decimal point.
       Truncation (not rounding) is achieved by integer division. */
    int32_t r = (int32_t)raw;

    if (q < 0) q = 0;
    if (q > 15) q = 15;

    int32_t denom = pow2_i32(q);

    /* Work with absolute value to control formatting. */
    int sign = (r < 0);
    int32_t absr = sign ? -r : r;

    int32_t ipart = absr / denom;
    int32_t frac_raw = absr % denom;

    /* frac = floor(frac_raw * 1e6 / denom) */
    int64_t frac_scaled = (int64_t)frac_raw * 1000000LL;
    int32_t fpart = (int32_t)(frac_scaled / denom);

    if (sign) {
        printf("-");
    }
    printf("%ld.%06ld", (long)ipart, (long)fpart);
}

int16_t add_fixed(int16_t a, int16_t b) {
    return (int16_t)((int32_t)a + (int32_t)b);
}

int16_t subtract_fixed(int16_t a, int16_t b) {
    return (int16_t)((int32_t)a - (int32_t)b);
}

int16_t multiply_fixed(int16_t a, int16_t b, int16_t q) {
    if (q < 0) q = 0;
    if (q > 15) q = 15;

    int32_t denom = pow2_i32(q);
    int64_t prod = (int64_t)a * (int64_t)b;

    /* Truncate toward 0 (C integer division rule). */
    int64_t out = prod / denom;
    return (int16_t)out;
}

void eval_poly_ax2_minus_bx_plus_c_fixed(int16_t x, int16_t a, int16_t b, int16_t c, int16_t q) {
    /* Evaluate: y = a*x^2 - b*x + c (all in same Q format). */
    int16_t x2 = multiply_fixed(x, x, q);
    int16_t ax2 = multiply_fixed(a, x2, q);
    int16_t bx = multiply_fixed(b, x, q);

    int16_t y = add_fixed(subtract_fixed(ax2, bx), c);

    printf("the polynomial output for a=");
    print_fixed(a, q);
    printf(", b=");
    print_fixed(b, q);
    printf(", c=");
    print_fixed(c, q);
    printf(" is ");
    print_fixed(y, q);
    
}
