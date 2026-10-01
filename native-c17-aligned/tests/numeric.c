#include "flora.h"
#include <inttypes.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv) {
    if (argc != 2) return EXIT_FAILURE;
    FILE *input = fopen(argv[1],"r");
    if (!input) return EXIT_FAILURE;
    FloatTween f; IntTween i;
    float_tween_init(&f); int_tween_init(&i);
    int64_t time;
    int releases, target_i;
    float target_f;
    while (fscanf(input,"%" SCNd64 " %d %f %d",&time,&releases,&target_f,&target_i) == 4) {
        for (int n = 0; n < releases; ++n) {
            float_tween_next(&f,target_f); int_tween_next(&i,target_i);
        }
        float value = float_tween_value(&f,time);
        uint32_t bits;
        memcpy(&bits,&value,sizeof bits);
        printf("%08" PRIx32 " %d\n",bits,int_tween_value(&i,time));
    }
    bool ok = feof(input) && !ferror(input);
    if (fclose(input) != 0) ok = false;
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
