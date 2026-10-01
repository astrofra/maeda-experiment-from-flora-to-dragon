#include "flora.h"
#include "stb_image.h"
#include <stdlib.h>
#include <string.h>

static bool load(Image *image, const char *directory, const char *name, char *error, size_t error_size) {
    size_t length = strlen(directory) + strlen(name) + 6;
    char *filename = malloc(length);
    if (!filename) { snprintf(error, error_size, "Out of memory loading %s", name); return false; }
    snprintf(filename, length, "%s/%s.gif", directory, name);
    int channels;
    image->rgba = stbi_load(filename, &image->width, &image->height, &channels, 4);
    bool ok = image->rgba != NULL;
    if (!ok) snprintf(error, error_size, "Cannot decode asset %s: %s", filename, stbi_failure_reason());
    free(filename);
    return ok;
}

bool assets_load(Assets *assets, const char *directory, char *error, size_t error_size) {
    *assets = (Assets){0};
    for (int i = 0; i < 10; ++i) {
        char name[3] = {'b', (char)('0'+i), '\0'};
        if (!load(&assets->black[i], directory, name, error, error_size)) goto failure;
        name[0] = 'r';
        if (!load(&assets->red[i], directory, name, error, error_size)) goto failure;
    }
    if (!load(&assets->shiseido, directory, "shiseido", error, error_size) ||
        !load(&assets->maeda, directory, "maeda2", error, error_size)) goto failure;
    return true;
failure:
    assets_free(assets);
    return false;
}

void assets_free(Assets *assets) {
    for (int i = 0; i < 10; ++i) {
        stbi_image_free(assets->black[i].rgba);
        stbi_image_free(assets->red[i].rgba);
    }
    stbi_image_free(assets->shiseido.rgba);
    stbi_image_free(assets->maeda.rgba);
    *assets = (Assets){0};
}
