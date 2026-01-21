
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include "fixed_point.h"

int main(int argc, char **argv) {
    /* The homework tests provide the 5 integers via stdin.
       For convenience, we also support passing them as argv. */
    int32_t x_i = 0, a_i = 0, b_i = 0, c_i = 0, q_i = 0;

    if (argc == 6) {
        x_i = (int32_t)strtol(argv[1], NULL, 10);
        a_i = (int32_t)strtol(argv[2], NULL, 10);
        b_i = (int32_t)strtol(argv[3], NULL, 10);
        c_i = (int32_t)strtol(argv[4], NULL, 10);
        q_i = (int32_t)strtol(argv[5], NULL, 10);
    } else {
        if (scanf("%d %d %d %d %d", (int*)&x_i, (int*)&a_i, (int*)&b_i, (int*)&c_i, (int*)&q_i) != 5) {
            printf("Usage: %s <x_raw> <a_raw> <b_raw> <c_raw> <q>\n", argv[0]);
            return 0;
        }
    }

    int16_t x = (int16_t)x_i;
    int16_t a = (int16_t)a_i;
    int16_t b = (int16_t)b_i;
    int16_t c = (int16_t)c_i;
    int16_t q = (int16_t)q_i;

    eval_poly_ax2_minus_bx_plus_c_fixed(x, a, b, c, q);
    return 0;
}
