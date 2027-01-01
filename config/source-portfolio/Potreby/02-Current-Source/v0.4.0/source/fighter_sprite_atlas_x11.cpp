#include "fighter_sprite_atlas_x11.hpp"

#include <png.h>
#include <X11/Xutil.h>

#include <algorithm>
#include <bit>
#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

namespace potreby {
namespace {
unsigned long packChannel(unsigned char value, unsigned long mask) noexcept
{
    if (mask == 0) return 0;
    const unsigned shift = std::countr_zero(mask);
    const unsigned long maximum = mask >> shift;
    const unsigned long scaled = (static_cast<unsigned long>(value) * maximum + 127UL) / 255UL;
    return (scaled << shift) & mask;
}

bool validFrame(const SpriteFrame& frame, unsigned int atlas_width,
                unsigned int atlas_height) noexcept
{
    if (frame.x < 0 || frame.y < 0 || frame.width <= 0 || frame.height <= 0) return false;
    const auto right = static_cast<unsigned long long>(frame.x) +
                       static_cast<unsigned long long>(frame.width);
    const auto bottom = static_cast<unsigned long long>(frame.y) +
                        static_cast<unsigned long long>(frame.height);
    return right <= atlas_width && bottom <= atlas_height;
}
} // namespace

std::size_t FighterSpriteAtlasX11::ScaledKeyHash::operator()(const ScaledKey& key) const noexcept
{
    std::size_t value = 0xcbf29ce484222325ULL;
    const auto mix = [&value](int part) {
        value ^= static_cast<std::size_t>(static_cast<unsigned int>(part));
        value *= static_cast<std::size_t>(0x100000001b3ULL);
    };
    mix(key.x); mix(key.y); mix(key.width); mix(key.height);
    mix(key.destination_width); mix(key.destination_height);
    mix(key.flip_horizontal ? 1 : 0);
    return value;
}

FighterSpriteAtlasX11::~FighterSpriteAtlasX11() { reset(); }

bool FighterSpriteAtlasX11::load(Display* display, int screen,
                                 const std::filesystem::path& path,
                                 std::string* error)
{
    reset();
    const auto fail = [error](const std::string& message) {
        if (error) *error = message;
        return false;
    };
    if (!display) return fail("X11 display is null");

    png_image png{};
    png.version = PNG_IMAGE_VERSION;
    const std::string filename = path.string();
    if (!png_image_begin_read_from_file(&png, filename.c_str()))
        return fail("cannot open sprite atlas: " + filename);

    const unsigned int png_width = png.width;
    const unsigned int png_height = png.height;
    if (png_width < static_cast<unsigned int>(kSpriteAtlasWidth) ||
        png_height < static_cast<unsigned int>(kSpriteAtlasHeight)) {
        png_image_free(&png);
        return fail("sprite atlas dimensions must be at least " +
                    std::to_string(kSpriteAtlasWidth) + "x" +
                    std::to_string(kSpriteAtlasHeight));
    }

    png.format = PNG_FORMAT_RGBA;
    std::vector<png_byte> rgba(PNG_IMAGE_SIZE(png));
    if (!png_image_finish_read(&png, nullptr, rgba.data(), 0, nullptr)) {
        png_image_free(&png);
        return fail("cannot decode sprite atlas PNG");
    }

    Visual* visual = DefaultVisual(display, screen);
    const unsigned int depth = static_cast<unsigned int>(DefaultDepth(display, screen));
    XImage* image = XCreateImage(display, visual, depth, ZPixmap, 0, nullptr,
                                 png_width, png_height, 32, 0);
    if (!image) {
        png_image_free(&png);
        return fail("XCreateImage failed for sprite atlas");
    }
    const auto bytes = static_cast<std::size_t>(image->bytes_per_line) * image->height;
    image->data = static_cast<char*>(std::calloc(bytes, 1));
    if (!image->data) {
        image->data = nullptr;
        XDestroyImage(image);
        png_image_free(&png);
        return fail("out of memory allocating X11 sprite pixels");
    }

    const int bitmap_stride = (static_cast<int>(png_width) + 7) / 8;
    std::vector<char> mask_bits(static_cast<std::size_t>(bitmap_stride) * png_height, 0);
    std::vector<unsigned char> alpha_values(static_cast<std::size_t>(png_width) * png_height, 0);
    for (unsigned int y = 0; y < png_height; ++y) {
        for (unsigned int x = 0; x < png_width; ++x) {
            const std::size_t offset = (static_cast<std::size_t>(y) * png_width + x) * 4U;
            const unsigned char red = rgba[offset];
            const unsigned char green = rgba[offset + 1U];
            const unsigned char blue = rgba[offset + 2U];
            const unsigned char alpha = rgba[offset + 3U];
            const unsigned long pixel =
                packChannel(red, visual->red_mask) |
                packChannel(green, visual->green_mask) |
                packChannel(blue, visual->blue_mask);
            XPutPixel(image, static_cast<int>(x), static_cast<int>(y), pixel);
            alpha_values[static_cast<std::size_t>(y) * png_width + x] = alpha;
            if (alpha >= 128U) {
                const std::size_t mask_offset = static_cast<std::size_t>(y) *
                                                static_cast<std::size_t>(bitmap_stride) + x / 8U;
                mask_bits[mask_offset] = static_cast<char>(
                    static_cast<unsigned char>(mask_bits[mask_offset]) |
                    static_cast<unsigned char>(1U << (x & 7U)));
            }
        }
    }

    const Pixmap mask = XCreateBitmapFromData(display, RootWindow(display, screen),
                                               mask_bits.data(), png_width, png_height);
    png_image_free(&png);
    if (mask == 0) {
        XDestroyImage(image);
        return fail("XCreateBitmapFromData failed for sprite alpha mask");
    }

    display_ = display;
    screen_ = screen;
    image_ = image;
    alpha_mask_ = mask;
    width_ = png_width;
    height_ = png_height;
    alpha_ = std::move(alpha_values);
    if (error) error->clear();
    return true;
}

void FighterSpriteAtlasX11::reset() noexcept
{
    if (display_) {
        for (auto& entry : scaled_frames_) {
            if (entry.second.alpha_mask != 0) XFreePixmap(display_, entry.second.alpha_mask);
            if (entry.second.image) XDestroyImage(entry.second.image);
        }
        if (alpha_mask_ != 0) XFreePixmap(display_, alpha_mask_);
    }
    scaled_frames_.clear();
    if (image_) XDestroyImage(image_);
    image_ = nullptr;
    alpha_mask_ = 0;
    display_ = nullptr;
    screen_ = 0;
    width_ = 0;
    height_ = 0;
    alpha_.clear();
}

bool FighterSpriteAtlasX11::loaded() const noexcept
{
    return display_ != nullptr && image_ != nullptr && alpha_mask_ != 0;
}

bool FighterSpriteAtlasX11::draw(Drawable target, GC graphics_context,
                                 const SpriteFrame& frame, int center_x,
                                 int baseline_y) const noexcept
{
    if (!loaded() || !graphics_context || !validFrame(frame, width_, height_)) return false;
    const int destination_x = center_x - frame.width / 2;
    const int destination_y = baseline_y - frame.height;
    XSetClipMask(display_, graphics_context, alpha_mask_);
    XSetClipOrigin(display_, graphics_context,
                   destination_x - frame.x, destination_y - frame.y);
    XPutImage(display_, target, graphics_context, image_,
              frame.x, frame.y, destination_x, destination_y,
              static_cast<unsigned int>(frame.width),
              static_cast<unsigned int>(frame.height));
    XSetClipMask(display_, graphics_context, None);
    XSetClipOrigin(display_, graphics_context, 0, 0);
    return true;
}

const FighterSpriteAtlasX11::ScaledFrame* FighterSpriteAtlasX11::getScaledFrame(
    const SpriteFrame& frame, int destination_width, int destination_height,
    bool flip_horizontal) const noexcept
{
    if (!loaded() || !validFrame(frame, width_, height_) ||
        destination_width <= 0 || destination_height <= 0 ||
        destination_width > 2048 || destination_height > 2048) return nullptr;

    const ScaledKey key{frame.x, frame.y, frame.width, frame.height,
                        destination_width, destination_height, flip_horizontal};
    const auto found = scaled_frames_.find(key);
    if (found != scaled_frames_.end()) return &found->second;

    XImage* scaled_image = XCreateImage(display_, DefaultVisual(display_, screen_),
                                        static_cast<unsigned int>(DefaultDepth(display_, screen_)),
                                        ZPixmap, 0, nullptr,
                                        static_cast<unsigned int>(destination_width),
                                        static_cast<unsigned int>(destination_height), 32, 0);
    if (!scaled_image) return nullptr;
    const auto bytes = static_cast<std::size_t>(scaled_image->bytes_per_line) * scaled_image->height;
    scaled_image->data = static_cast<char*>(std::calloc(bytes, 1));
    if (!scaled_image->data) {
        scaled_image->data = nullptr;
        XDestroyImage(scaled_image);
        return nullptr;
    }

    const int bitmap_stride = (destination_width + 7) / 8;
    std::vector<char> mask_bits(static_cast<std::size_t>(bitmap_stride) *
                                static_cast<std::size_t>(destination_height), 0);
    for (int y = 0; y < destination_height; ++y) {
        const int source_y = frame.y + (y * frame.height) / destination_height;
        for (int x = 0; x < destination_width; ++x) {
            const int scaled_x = flip_horizontal ? destination_width - 1 - x : x;
            const int source_x = frame.x + (scaled_x * frame.width) / destination_width;
            XPutPixel(scaled_image, x, y, XGetPixel(image_, source_x, source_y));
            const auto alpha_index = static_cast<std::size_t>(source_y) * width_ +
                                     static_cast<std::size_t>(source_x);
            if (alpha_index < alpha_.size() && alpha_[alpha_index] >= 128U) {
                const std::size_t mask_offset = static_cast<std::size_t>(y) *
                                                static_cast<std::size_t>(bitmap_stride) +
                                                static_cast<std::size_t>(x / 8);
                mask_bits[mask_offset] = static_cast<char>(
                    static_cast<unsigned char>(mask_bits[mask_offset]) |
                    static_cast<unsigned char>(1U << (static_cast<unsigned int>(x) & 7U)));
            }
        }
    }

    const Pixmap scaled_mask = XCreateBitmapFromData(display_, RootWindow(display_, screen_),
                                                      mask_bits.data(),
                                                      static_cast<unsigned int>(destination_width),
                                                      static_cast<unsigned int>(destination_height));
    if (scaled_mask == 0) {
        XDestroyImage(scaled_image);
        return nullptr;
    }

    const auto [inserted, success] =
        scaled_frames_.emplace(key, ScaledFrame{scaled_image, scaled_mask});
    if (!success) {
        XFreePixmap(display_, scaled_mask);
        XDestroyImage(scaled_image);
        return &inserted->second;
    }
    return &inserted->second;
}

bool FighterSpriteAtlasX11::drawScaled(Drawable target, GC graphics_context,
                                       const SpriteFrame& frame, int center_x,
                                       int baseline_y, int destination_width,
                                       int destination_height,
                                       bool flip_horizontal) const noexcept
{
    if (!graphics_context) return false;
    const ScaledFrame* scaled = getScaledFrame(frame, destination_width,
                                               destination_height, flip_horizontal);
    if (!scaled || !scaled->image || scaled->alpha_mask == 0) return false;
    const int destination_x = center_x - destination_width / 2;
    const int destination_y = baseline_y - destination_height;
    XSetClipMask(display_, graphics_context, scaled->alpha_mask);
    XSetClipOrigin(display_, graphics_context, destination_x, destination_y);
    XPutImage(display_, target, graphics_context, scaled->image,
              0, 0, destination_x, destination_y,
              static_cast<unsigned int>(destination_width),
              static_cast<unsigned int>(destination_height));
    XSetClipMask(display_, graphics_context, None);
    XSetClipOrigin(display_, graphics_context, 0, 0);
    return true;
}

} // namespace potreby
