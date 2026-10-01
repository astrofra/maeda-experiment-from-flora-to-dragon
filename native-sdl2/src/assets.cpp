#include "assets.hpp"
#include "gif_data.hpp"
#include <stb_image.h>
#include <memory>
#include <stdexcept>
#include <string>

namespace flora { namespace media {
namespace {
Sprite decode(const encoded::Gif& gif) {
    Sprite sprite;
    int components = 0;
    std::unique_ptr<stbi_uc, void(*)(void*)> rgba(
        stbi_load_from_memory(gif.data, gif.length, &sprite.width, &sprite.height, &components, 4),
        stbi_image_free);
    if (!rgba) throw std::runtime_error(std::string("Cannot decode archived GIF: ") + stbi_failure_reason());
    sprite.pixels.reserve(sprite.width * sprite.height);
    for (int i = 0; i < sprite.width * sprite.height; ++i) {
        const stbi_uc* p = rgba.get() + 4*i;
        sprite.pixels.push_back((std::uint32_t(p[3])<<24) | (std::uint32_t(p[0])<<16) |
                                (std::uint32_t(p[1])<<8) | std::uint32_t(p[2]));
    }
    return sprite;
}
}
Assets::Assets() : shiseido(decode(encoded::shiseido)), maeda2(decode(encoded::maeda2)) {
    for (int i = 0; i < 10; ++i) {
        r_digits[i] = decode(encoded::r_digits[i]);
        b_digits[i] = decode(encoded::b_digits[i]);
    }
}
const Assets& images() { static const Assets assets; return assets; }
} }
