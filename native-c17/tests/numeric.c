#include "flora.h"
#include <inttypes.h>
#include <stdlib.h>
#include <string.h>

static uint32_t bits(float value) {
    uint32_t result;
    _Static_assert(sizeof result == sizeof value, "This experiment requires binary32 float");
    memcpy(&result, &value, sizeof result);
    return result;
}

int main(int argc, char **argv) {
    if (argc != 2) return EXIT_FAILURE;
    FILE *input = fopen(argv[1], "r");
    if (!input) return EXIT_FAILURE;
    FloatEase f = {.start = -1, .duration = 2000};
    IntEase i = {.start = -1, .duration = 2000};
    int64_t now;
    int releases;
    float ft;
    int32_t it;
    while (fscanf(input, "%" SCNd64 " %d %f %" SCNd32, &now, &releases, &ft, &it) == 4) {
        for (int n = 0; n < releases; ++n) { float_next(&f, ft); int_next(&i, it); }
        float fv = float_value(&f, now);
        int32_t iv = int_value(&i, now);
        printf("%08" PRIx32 " %08" PRIx32 " %08" PRIx32 " %08" PRIx32 " %" PRId64
               " %d %" PRId32 " %" PRId32 " %" PRId32 " %" PRId32 " %" PRId64 " %d\n",
               bits(fv), bits(f.from), bits(f.to), bits(f.current), f.start, f.done,
               iv, i.from, i.to, i.current, i.start, i.done);
    }
    bool ok = feof(input) && !ferror(input);
    if (fclose(input) != 0) ok = false;
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
