#include "assets.h"
#include <SDL.h>
#include <stb_image.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Assets assets;
static bool loaded;

static char *asset_directory(char *error, size_t error_size) {
    char *base = SDL_GetBasePath();
    if (!base) {
        snprintf(error, error_size, "Cannot locate application assets: %s", SDL_GetError());
        return NULL;
    }
    size_t length = strlen(base) + sizeof "assets/ims/";
    char *directory = malloc(length);
    if (directory) snprintf(directory, length, "%sassets/ims/", base);
    else snprintf(error, error_size, "Cannot allocate asset directory");
    SDL_free(base);
    return directory;
}

static bool decode(Sprite *sprite, const char *directory, const char *name, char *error, size_t error_size) {
    size_t length = strlen(directory) + strlen(name) + 1;
    char *path = malloc(length);
    if (!path) { snprintf(error, error_size, "Cannot allocate GIF path"); return false; }
    snprintf(path, length, "%s%s", directory, name);
    int components = 0;
    stbi_uc *rgba = stbi_load(path, &sprite->width, &sprite->height, &components, 4);
    if (!rgba) {
        snprintf(error, error_size, "Cannot load GIF %s: %s", path, stbi_failure_reason());
        free(path);
        return false;
    }
    free(path);
    if (sprite->width <= 0 || sprite->height <= 0 ||
        (size_t)sprite->width > SIZE_MAX / (size_t)sprite->height / sizeof(uint32_t)) {
        snprintf(error, error_size, "Invalid GIF dimensions: %s", name);
        stbi_image_free(rgba);
        return false;
    }
    size_t count = (size_t)sprite->width * (size_t)sprite->height;
    sprite->pixels = malloc(count * sizeof *sprite->pixels);
    if (!sprite->pixels) {
        snprintf(error, error_size, "Cannot allocate GIF pixels: %s", name);
        stbi_image_free(rgba);
        return false;
    }
    for (size_t i = 0; i < count; ++i) {
        const stbi_uc *p = rgba + 4*i;
        sprite->pixels[i] = ((uint32_t)p[3]<<24) | ((uint32_t)p[0]<<16) |
                            ((uint32_t)p[1]<<8) | (uint32_t)p[2];
    }
    stbi_image_free(rgba);
    return true;
}

void media_shutdown(void) {
    free(assets.shiseido.pixels);
    free(assets.maeda2.pixels);
    for (int i = 0; i < 10; ++i) {
        free(assets.r_digits[i].pixels);
        free(assets.b_digits[i].pixels);
    }
    assets = (Assets){0};
    loaded = false;
}

const Assets *media_images(char *error, size_t error_size) {
    if (loaded) return &assets;
    char *directory = asset_directory(error, error_size);
    if (!directory) return NULL;
    bool ok = decode(&assets.shiseido, directory, "shiseido.gif", error, error_size) &&
              decode(&assets.maeda2, directory, "maeda2.gif", error, error_size);
    for (int i = 0; i < 10 && ok; ++i) {
        char name[] = "r0.gif";
        name[1] = (char)('0'+i);
        ok = decode(&assets.r_digits[i], directory, name, error, error_size);
        name[0] = 'b';
        if (ok) ok = decode(&assets.b_digits[i], directory, name, error, error_size);
    }
    free(directory);
    if (!ok) { media_shutdown(); return NULL; }
    loaded = true;
    return &assets;
}
