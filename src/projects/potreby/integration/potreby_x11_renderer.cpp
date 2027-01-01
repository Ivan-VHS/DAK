#define GL_GLEXT_PROTOTYPES 1

#include "potreby_x11_renderer.hpp"

#include <X11/Xatom.h>
#include <X11/Xlib.h>
#include <X11/keysym.h>
#include <GL/gl.h>
#include <GL/glext.h>
#include <GL/glx.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <limits>
#include <map>
#include <new>
#include <sstream>
#include <string>
#include <utility>
#include <vector>
#include <set>

namespace potreby {
namespace {

constexpr double kQ16One = 65536.0;
constexpr float kTau = 6.28318530717958647692F;
constexpr std::size_t kTimingWindow = 512U;

struct Vec2 {
    float x{};
    float y{};
};

struct Vertex {
    float x{};
    float y{};
    float u{};
    float v{};
    float tint_r{};
    float tint_g{};
    float tint_b{};
    float tint_a{};
    float depth{};
    GLint texture_layer{};
    GLint palette_layer{};
};

struct TextureArray {
    std::uint32_t texture_set_id{};
    std::uint16_t pixel_format{};
    std::uint32_t depth{};
    GLuint texture{};
};

struct PageLayout {
    std::uint32_t page_id{};
    std::uint32_t width{};
    std::uint32_t height{};
    std::uint16_t mip_levels{};
    std::uint16_t alpha_mode{};
    std::uint16_t pixel_format{};
};

struct PaletteLayer {
    std::uint32_t palette_id{};
    GLint layer{};
};

struct TextureSetBuild {
    std::uint32_t texture_set_id{};
    std::uint32_t width{};
    std::uint32_t height{};
    std::uint16_t mip_levels{};
    std::uint16_t alpha_mode{};
    std::uint16_t pixel_format{};
    std::uint32_t depth{};
    std::vector<const DakGameRenderPage *> pages;
};

float q16(std::int32_t value) {
    return static_cast<float>(static_cast<double>(value) / kQ16One);
}

bool multiplyFits(std::size_t a, std::size_t b, std::size_t &result) {
    if (b != 0U && a > std::numeric_limits<std::size_t>::max() / b) return false;
    result = a * b;
    return true;
}

std::string shaderLog(GLuint shader) {
    GLint length = 0;
    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);
    if (length <= 1) return {};
    std::string message(static_cast<std::size_t>(length), '\0');
    GLsizei written = 0;
    glGetShaderInfoLog(shader, length, &written, message.data());
    message.resize(static_cast<std::size_t>(std::max<GLsizei>(written, 0)));
    return message;
}

std::string programLog(GLuint program) {
    GLint length = 0;
    glGetProgramiv(program, GL_INFO_LOG_LENGTH, &length);
    if (length <= 1) return {};
    std::string message(static_cast<std::size_t>(length), '\0');
    GLsizei written = 0;
    glGetProgramInfoLog(program, length, &written, message.data());
    message.resize(static_cast<std::size_t>(std::max<GLsizei>(written, 0)));
    return message;
}

GLuint compileShader(GLenum kind, const char *source, std::string &error) {
    const GLuint shader = glCreateShader(kind);
    if (shader == 0U) {
        error = "glCreateShader returned zero";
        return 0U;
    }

    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);
    GLint compiled = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (compiled != GL_TRUE) {
        error = shaderLog(shader);
        glDeleteShader(shader);
        return 0U;
    }
    return shader;
}

GLuint createProgram(std::string &error) {
    static constexpr char vertex_source[] = R"GLSL(
#version 330 core
layout(location = 0) in vec2 a_position;
layout(location = 1) in vec2 a_uv;
layout(location = 2) in vec4 a_tint;
layout(location = 3) in float a_depth;
layout(location = 4) in int a_texture_layer;
layout(location = 5) in int a_palette_layer;

out vec2 v_uv;
out vec4 v_tint;
flat out int v_texture_layer;
flat out int v_palette_layer;

void main() {
    gl_Position = vec4(a_position, a_depth * 2.0 - 1.0, 1.0);
    v_uv = a_uv;
    v_tint = a_tint;
    v_texture_layer = a_texture_layer;
    v_palette_layer = a_palette_layer;
}
)GLSL";

    static constexpr char fragment_source[] = R"GLSL(
#version 330 core
in vec2 v_uv;
in vec4 v_tint;
flat in int v_texture_layer;
flat in int v_palette_layer;

uniform sampler2DArray u_rgba_atlas;
uniform usampler2DArray u_index_atlas;
uniform sampler2DArray u_palette_atlas;
uniform int u_indexed_page;

out vec4 out_color;

void main() {
    vec4 sample_color;
    if (u_indexed_page != 0) {
        uint palette_index = texture(
            u_index_atlas, vec3(v_uv, float(v_texture_layer))
        ).r;
        sample_color = texelFetch(
            u_palette_atlas, ivec3(int(palette_index), 0, v_palette_layer), 0
        );
    } else {
        sample_color = texture(
            u_rgba_atlas, vec3(v_uv, float(v_texture_layer))
        );
    }

    /* Atlas RGB is premultiplied before filtering and mip generation. */
    out_color = vec4(
        sample_color.rgb * v_tint.rgb * v_tint.a,
        sample_color.a * v_tint.a
    );
}
)GLSL";

    const GLuint vertex = compileShader(GL_VERTEX_SHADER, vertex_source, error);
    if (vertex == 0U) return 0U;
    const GLuint fragment = compileShader(GL_FRAGMENT_SHADER, fragment_source, error);
    if (fragment == 0U) {
        glDeleteShader(vertex);
        return 0U;
    }

    const GLuint program = glCreateProgram();
    if (program == 0U) {
        error = "glCreateProgram returned zero";
        glDeleteShader(vertex);
        glDeleteShader(fragment);
        return 0U;
    }

    glAttachShader(program, vertex);
    glAttachShader(program, fragment);
    glLinkProgram(program);
    glDeleteShader(vertex);
    glDeleteShader(fragment);

    GLint linked = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &linked);
    if (linked != GL_TRUE) {
        error = programLog(program);
        glDeleteProgram(program);
        return 0U;
    }

    glUseProgram(program);
    glUniform1i(glGetUniformLocation(program, "u_rgba_atlas"), 0);
    glUniform1i(glGetUniformLocation(program, "u_index_atlas"), 0);
    glUniform1i(glGetUniformLocation(program, "u_palette_atlas"), 1);
    return program;
}

bool setBlendState(std::uint16_t mode, std::string &error) {
    switch (mode) {
    case DAK_RENDER_OPAQUE:
        glDisable(GL_BLEND);
        glDepthMask(GL_TRUE);
        return true;
    case DAK_RENDER_PREMULTIPLIED:
        glEnable(GL_BLEND);
        glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        return true;
    case DAK_RENDER_ADDITIVE:
        glEnable(GL_BLEND);
        glBlendFunc(GL_ONE, GL_ONE);
        glDepthMask(GL_FALSE);
        return true;
    case DAK_RENDER_MULTIPLY:
        glEnable(GL_BLEND);
        glBlendFunc(GL_DST_COLOR, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        return true;
    case DAK_RENDER_SCREEN:
        glEnable(GL_BLEND);
        glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_COLOR);
        glDepthMask(GL_FALSE);
        return true;
    default:
        error = "render batch contains an unknown blend mode";
        return false;
    }
}

} // namespace

struct PotrebyX11Renderer::Impl {
    Display *display{};
    Window window{};
    Colormap colormap{};
    GLXContext context{};
    Atom wm_delete{};
    bool open{};
    std::uint32_t width{};
    std::uint32_t height{};
    std::size_t max_sprites{};
    GLuint program{};
    GLuint vao{};
    GLuint vertex_buffer{};
    GLuint samplers[3]{};
    GLuint palette_texture{};
    GLint indexed_uniform{-1};
    GLint texture_size_uniform{-1};
    std::string renderer_name;
    std::vector<TextureArray> texture_arrays;
    std::vector<PaletteLayer> palette_layers;
    std::map<std::pair<std::uint32_t, std::uint32_t>, PageLayout> page_layouts;
    std::set<std::pair<std::uint32_t, std::uint32_t>> resident_pages;
    std::vector<Vertex> vertices;
    std::array<double, kTimingWindow> frame_times{};
    std::size_t timing_count{};
    std::size_t timing_cursor{};
    std::uint64_t frames_rendered{};
    double last_frame_ms{};

    bool makeCurrent(std::string &error) const {
        if (display == nullptr || window == 0U || context == nullptr ||
            glXMakeCurrent(display, window, context) == False) {
            error = "cannot make the Potreby GLX context current";
            return false;
        }
        return true;
    }

    const TextureArray *findTextureArray(std::uint32_t set_id) const {
        const auto it = std::lower_bound(
            texture_arrays.begin(), texture_arrays.end(), set_id,
            [](const TextureArray &entry, std::uint32_t value) {
                return entry.texture_set_id < value;
            }
        );
        return it != texture_arrays.end() && it->texture_set_id == set_id ? &*it : nullptr;
    }

    GLint findPaletteLayer(std::uint32_t palette_id) const {
        const auto it = std::lower_bound(
            palette_layers.begin(), palette_layers.end(), palette_id,
            [](const PaletteLayer &entry, std::uint32_t value) {
                return entry.palette_id < value;
            }
        );
        return it != palette_layers.end() && it->palette_id == palette_id ? it->layer : -1;
    }

    void releaseAssets() {
        if (display == nullptr || context == nullptr || glXGetCurrentContext() != context) return;
        for (const TextureArray &array : texture_arrays) {
            if (array.texture != 0U) glDeleteTextures(1, &array.texture);
        }
        if (palette_texture != 0U) glDeleteTextures(1, &palette_texture);
        texture_arrays.clear();
        palette_layers.clear();
        page_layouts.clear();
        resident_pages.clear();
        palette_texture = 0U;
    }

    void destroy() noexcept {
        const bool has_current_context =
            display != nullptr && context != nullptr && window != 0U &&
            glXMakeCurrent(display, window, context) != False;
        if (has_current_context) {
            releaseAssets();
            if (program != 0U) glDeleteProgram(program);
            if (vertex_buffer != 0U) glDeleteBuffers(1, &vertex_buffer);
            if (vao != 0U) glDeleteVertexArrays(1, &vao);
            glDeleteSamplers(3, samplers);
            (void)glXMakeCurrent(display, None, nullptr);
        }
        if (display != nullptr && window != 0U) XDestroyWindow(display, window);
        if (display != nullptr && colormap != 0U) XFreeColormap(display, colormap);
        if (display != nullptr && context != nullptr) glXDestroyContext(display, context);
        if (display != nullptr) XCloseDisplay(display);
        display = nullptr;
        window = 0U;
        colormap = 0U;
        context = nullptr;
        open = false;
    }

    bool isResident(std::uint32_t set_id, std::uint32_t layer) const {
        return resident_pages.find({set_id, layer}) != resident_pages.end();
    }

    void recordFrame(double milliseconds) {
        last_frame_ms = milliseconds;
        frame_times[timing_cursor] = milliseconds;
        timing_cursor = (timing_cursor + 1U) % frame_times.size();
        timing_count = std::min(timing_count + 1U, frame_times.size());
        ++frames_rendered;
    }
};

PotrebyX11Renderer::PotrebyX11Renderer() noexcept = default;

PotrebyX11Renderer::~PotrebyX11Renderer() {
    close();
}

PotrebyX11Renderer::PotrebyX11Renderer(PotrebyX11Renderer &&) noexcept = default;

PotrebyX11Renderer &PotrebyX11Renderer::operator=(PotrebyX11Renderer &&) noexcept = default;

bool PotrebyX11Renderer::create(const X11RendererConfig &config, std::string &error) {
    close();
    if (config.width == 0U || config.height == 0U || config.max_sprites == 0U ||
        config.width > static_cast<std::uint32_t>(std::numeric_limits<int>::max()) ||
        config.height > static_cast<std::uint32_t>(std::numeric_limits<int>::max())) {
        error = "renderer dimensions and sprite capacity must be positive and bounded";
        return false;
    }

    std::size_t vertex_capacity = 0U;
    if (!multiplyFits(config.max_sprites, 6U, vertex_capacity) ||
        vertex_capacity > std::vector<Vertex>().max_size()) {
        error = "renderer sprite capacity overflows the vertex buffer";
        return false;
    }

    impl_ = std::make_unique<Impl>();
    Impl &state = *impl_;
    state.width = config.width;
    state.height = config.height;
    state.max_sprites = config.max_sprites;
    state.vertices.reserve(vertex_capacity);

    state.display = XOpenDisplay(nullptr);
    if (state.display == nullptr) {
        error = "XOpenDisplay failed; an X11 server or Xvfb is required";
        close();
        return false;
    }

    const int screen = DefaultScreen(state.display);
    const int fb_attributes[] = {
        GLX_X_RENDERABLE, True,
        GLX_DRAWABLE_TYPE, GLX_WINDOW_BIT,
        GLX_RENDER_TYPE, GLX_RGBA_BIT,
        GLX_X_VISUAL_TYPE, GLX_TRUE_COLOR,
        GLX_RED_SIZE, 8,
        GLX_GREEN_SIZE, 8,
        GLX_BLUE_SIZE, 8,
        GLX_ALPHA_SIZE, 8,
        GLX_DEPTH_SIZE, 24,
        GLX_DOUBLEBUFFER, True,
        None
    };

    int fb_count = 0;
    GLXFBConfig *fb_configs = glXChooseFBConfig(state.display, screen, fb_attributes, &fb_count);
    if (fb_configs == nullptr || fb_count == 0) {
        if (fb_configs != nullptr) XFree(fb_configs);
        error = "no double-buffered GLX framebuffer with a depth buffer is available";
        close();
        return false;
    }

    GLXFBConfig chosen = nullptr;
    XVisualInfo *visual = nullptr;
    for (int index = 0; index < fb_count; ++index) {
        XVisualInfo *candidate = glXGetVisualFromFBConfig(state.display, fb_configs[index]);
        if (candidate != nullptr) {
            chosen = fb_configs[index];
            visual = candidate;
            break;
        }
    }
    XFree(fb_configs);
    if (chosen == nullptr || visual == nullptr) {
        error = "GLX returned no usable X11 visual";
        close();
        return false;
    }

    using CreateContextAttribs = GLXContext (*)(
        Display *, GLXFBConfig, GLXContext, Bool, const int *
    );
    const auto create_context = reinterpret_cast<CreateContextAttribs>(
        glXGetProcAddressARB(reinterpret_cast<const GLubyte *>("glXCreateContextAttribsARB"))
    );
    if (create_context == nullptr) {
        XFree(visual);
        error = "GLX_ARB_create_context is required for the OpenGL 3.3 backend";
        close();
        return false;
    }

    const int context_attributes[] = {
        GLX_CONTEXT_MAJOR_VERSION_ARB, 3,
        GLX_CONTEXT_MINOR_VERSION_ARB, 3,
        GLX_CONTEXT_PROFILE_MASK_ARB, GLX_CONTEXT_CORE_PROFILE_BIT_ARB,
        None
    };
    state.context = create_context(state.display, chosen, nullptr, True, context_attributes);
    if (state.context == nullptr) {
        XFree(visual);
        error = "OpenGL 3.3 core context creation failed";
        close();
        return false;
    }

    state.colormap = XCreateColormap(
        state.display, RootWindow(state.display, visual->screen), visual->visual, AllocNone
    );
    XSetWindowAttributes window_attributes{};
    window_attributes.colormap = state.colormap;
    window_attributes.event_mask = StructureNotifyMask | ExposureMask | KeyPressMask;

    state.window = XCreateWindow(
        state.display,
        RootWindow(state.display, visual->screen),
        0, 0,
        config.width, config.height,
        0,
        visual->depth,
        InputOutput,
        visual->visual,
        CWColormap | CWEventMask,
        &window_attributes
    );
    XFree(visual);
    if (state.window == 0U) {
        error = "XCreateWindow failed for the GLX visual";
        close();
        return false;
    }

    state.wm_delete = XInternAtom(state.display, "WM_DELETE_WINDOW", False);
    XSetWMProtocols(state.display, state.window, &state.wm_delete, 1);
    XStoreName(state.display, state.window, config.title.c_str());
    XMapWindow(state.display, state.window);
    XSync(state.display, False);

    if (!state.makeCurrent(error)) {
        close();
        return false;
    }

    const auto *renderer = glGetString(GL_RENDERER);
    state.renderer_name = renderer != nullptr
        ? reinterpret_cast<const char *>(renderer) : "Unknown OpenGL renderer";

    state.program = createProgram(error);
    if (state.program == 0U) {
        close();
        return false;
    }
    state.indexed_uniform = glGetUniformLocation(state.program, "u_indexed_page");

    glGenVertexArrays(1, &state.vao);
    glBindVertexArray(state.vao);
    glGenBuffers(1, &state.vertex_buffer);
    glBindBuffer(GL_ARRAY_BUFFER, state.vertex_buffer);

    glEnableVertexAttribArray(0U);
    glVertexAttribPointer(0U, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<const void *>(offsetof(Vertex, x)));
    glEnableVertexAttribArray(1U);
    glVertexAttribPointer(1U, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<const void *>(offsetof(Vertex, u)));
    glEnableVertexAttribArray(2U);
    glVertexAttribPointer(2U, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<const void *>(offsetof(Vertex, tint_r)));
    glEnableVertexAttribArray(3U);
    glVertexAttribPointer(3U, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<const void *>(offsetof(Vertex, depth)));
    glEnableVertexAttribArray(4U);
    glVertexAttribIPointer(4U, 1, GL_INT, sizeof(Vertex),
                           reinterpret_cast<const void *>(offsetof(Vertex, texture_layer)));
    glEnableVertexAttribArray(5U);
    glVertexAttribIPointer(5U, 1, GL_INT, sizeof(Vertex),
                           reinterpret_cast<const void *>(offsetof(Vertex, palette_layer)));

    glGenSamplers(3, state.samplers);
    glSamplerParameteri(state.samplers[0], GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glSamplerParameteri(state.samplers[0], GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glSamplerParameteri(state.samplers[1], GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glSamplerParameteri(state.samplers[1], GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glSamplerParameteri(state.samplers[2], GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glSamplerParameteri(state.samplers[2], GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    for (GLuint sampler : state.samplers) {
        glSamplerParameteri(sampler, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glSamplerParameteri(sampler, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }

    glDisable(GL_CULL_FACE);
    glDisable(GL_DITHER);
    glDisable(GL_MULTISAMPLE);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glDepthMask(GL_TRUE);
    glClearDepth(1.0);
    glViewport(0, 0, static_cast<GLsizei>(state.width), static_cast<GLsizei>(state.height));

    const GLenum gl_error = glGetError();
    if (gl_error != GL_NO_ERROR) {
        std::ostringstream message;
        message << "OpenGL setup failed with error 0x" << std::hex << gl_error;
        error = message.str();
        close();
        return false;
    }

    state.open = true;
    return true;
}

bool PotrebyX11Renderer::uploadCatalog(
    const DakGameRenderCatalog &catalog,
    std::span<const AtlasPagePixels> page_uploads,
    std::span<const PalettePixels> palette_uploads,
    std::string &error) {
    if (!impl_ || !impl_->open) {
        error = "create the X11 renderer before uploading assets";
        return false;
    }
    Impl &state = *impl_;
    if (!state.makeCurrent(error)) return false;

    if (dak_game_render_catalog_validate(&catalog) != DAK_GAME_OK) {
        error = "DAK render catalog validation failed";
        return false;
    }
    std::size_t resident_page_count = 0U;
    for (std::size_t index = 0U; index < catalog.page_count; ++index) {
        if (catalog.pages[index].resident != 0U) ++resident_page_count;
    }
    if (page_uploads.size() != resident_page_count) {
        error = "upload one pixel payload for each resident page and omit evicted pages";
        return false;
    }

    std::vector<const AtlasPagePixels *> uploads;
    uploads.reserve(page_uploads.size());
    for (const AtlasPagePixels &upload : page_uploads) uploads.push_back(&upload);
    std::sort(uploads.begin(), uploads.end(), [](const auto *a, const auto *b) {
        return a->page_id < b->page_id;
    });
    for (std::size_t index = 0U; index < uploads.size(); ++index) {
        if (uploads[index]->page_id == 0U ||
            (index != 0U && uploads[index - 1U]->page_id >= uploads[index]->page_id)) {
            error = "atlas pixel uploads must have unique, increasing page IDs";
            return false;
        }
    }

    std::map<std::uint32_t, TextureSetBuild> groups;
    GLint max_array_layers = 0;
    GLint max_texture_size = 0;
    glGetIntegerv(GL_MAX_ARRAY_TEXTURE_LAYERS, &max_array_layers);
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &max_texture_size);

    for (std::size_t index = 0U; index < catalog.page_count; ++index) {
        const DakGameRenderPage &page = catalog.pages[index];
        if (page.width > static_cast<std::uint32_t>(max_texture_size) ||
            page.height > static_cast<std::uint32_t>(max_texture_size) ||
            page.texture_layer >= static_cast<std::uint32_t>(max_array_layers)) {
            error = "atlas page exceeds the OpenGL texture or array-layer limit";
            return false;
        }

        auto [it, inserted] = groups.try_emplace(page.texture_set_id);
        TextureSetBuild &group = it->second;
        if (inserted) {
            group.texture_set_id = page.texture_set_id;
            group.width = page.width;
            group.height = page.height;
            group.mip_levels = page.mip_levels;
            group.alpha_mode = page.alpha_mode;
            group.pixel_format = page.pixel_format;
        } else if (group.width != page.width || group.height != page.height ||
                   group.mip_levels != page.mip_levels ||
                   group.alpha_mode != page.alpha_mode ||
                   group.pixel_format != page.pixel_format) {
            error = "pages in a texture-array set must have identical storage formats";
            return false;
        }
        group.depth = std::max(group.depth, page.texture_layer + 1U);
        group.pages.push_back(&page);

        if (page.resident != 0U) {
            const auto upload_it = std::lower_bound(
                uploads.begin(), uploads.end(), page.page_id,
                [](const AtlasPagePixels *upload, std::uint32_t id) {
                    return upload->page_id < id;
                }
            );
            if (upload_it == uploads.end() || (*upload_it)->page_id != page.page_id) {
                error = "resident catalog page is missing its pixel upload";
                return false;
            }
            const AtlasPagePixels &upload = **upload_it;
            if (upload.levels.size() != page.mip_levels) {
                error = "atlas upload mip count does not match its catalog page";
                return false;
            }
            for (std::size_t level = 0U; level < upload.levels.size(); ++level) {
                const MipLevelPixels &mip = upload.levels[level];
                const std::uint32_t expected_width = std::max(1U, page.width >> level);
                const std::uint32_t expected_height = std::max(1U, page.height >> level);
                const std::size_t channels =
                    page.pixel_format == DAK_RENDER_PIXEL_INDEX8 ? 1U : 4U;
                std::size_t expected_bytes = 0U;
                if (mip.width != expected_width || mip.height != expected_height ||
                    !multiplyFits(expected_width, expected_height, expected_bytes) ||
                    !multiplyFits(expected_bytes, channels, expected_bytes) ||
                    mip.bytes.size() != expected_bytes) {
                    error = "atlas mip dimensions or byte count do not match the pixel format";
                    return false;
                }
            }
        }
    }

    for (const auto &entry : groups) {
        if (entry.second.depth > static_cast<std::uint32_t>(max_array_layers)) {
            error = "texture-array set exceeds GL_MAX_ARRAY_TEXTURE_LAYERS";
            return false;
        }
    }

    std::vector<const PalettePixels *> palettes;
    palettes.reserve(palette_uploads.size());
    for (const PalettePixels &palette : palette_uploads) palettes.push_back(&palette);
    std::sort(palettes.begin(), palettes.end(), [](const auto *a, const auto *b) {
        return a->palette_id < b->palette_id;
    });
    for (std::size_t index = 0U; index < palettes.size(); ++index) {
        if (palettes[index]->palette_id == 0U ||
            palettes[index]->rgba.size() != 256U * 4U ||
            (index != 0U && palettes[index - 1U]->palette_id == palettes[index]->palette_id)) {
            error = "each palette requires a unique nonzero ID and exactly 256 RGBA8 entries";
            return false;
        }
    }

    const bool has_indexed_page = std::any_of(
        catalog.pages, catalog.pages + catalog.page_count,
        [](const DakGameRenderPage &page) {
            return page.pixel_format == DAK_RENDER_PIXEL_INDEX8;
        }
    );
    if (has_indexed_page && palettes.empty()) {
        error = "INDEX8 atlas pages require at least one uploaded palette";
        return false;
    }
    if (palettes.size() > static_cast<std::size_t>(max_array_layers)) {
        error = "palette table exceeds GL_MAX_ARRAY_TEXTURE_LAYERS";
        return false;
    }

    state.releaseAssets();
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    for (const auto &[set_id, group] : groups) {
        GLuint texture = 0U;
        glGenTextures(1, &texture);
        if (texture == 0U) {
            error = "cannot allocate an OpenGL texture-array object";
            state.releaseAssets();
            return false;
        }
        glBindTexture(GL_TEXTURE_2D_ARRAY, texture);
        const GLenum internal_format = group.pixel_format == DAK_RENDER_PIXEL_INDEX8
            ? GL_R8UI : GL_RGBA8;
        const GLenum external_format = group.pixel_format == DAK_RENDER_PIXEL_INDEX8
            ? GL_RED_INTEGER : GL_RGBA;
        const GLenum data_type = GL_UNSIGNED_BYTE;

        for (std::uint16_t level = 0U; level < group.mip_levels; ++level) {
            const GLsizei level_width = static_cast<GLsizei>(std::max(1U, group.width >> level));
            const GLsizei level_height = static_cast<GLsizei>(std::max(1U, group.height >> level));
            glTexImage3D(GL_TEXTURE_2D_ARRAY, static_cast<GLint>(level),
                         static_cast<GLint>(internal_format), level_width, level_height,
                         static_cast<GLsizei>(group.depth), 0, external_format,
                         data_type, nullptr);
        }

        for (const DakGameRenderPage *page : group.pages) {
            if (page->resident == 0U) continue;
            const auto upload_it = std::lower_bound(
                uploads.begin(), uploads.end(), page->page_id,
                [](const AtlasPagePixels *upload, std::uint32_t id) {
                    return upload->page_id < id;
                }
            );
            if (upload_it == uploads.end() || (*upload_it)->page_id != page->page_id) {
                error = "resident page disappeared while preparing the GPU catalog";
                glDeleteTextures(1, &texture);
                state.releaseAssets();
                return false;
            }
            const AtlasPagePixels &upload = **upload_it;
            for (std::uint16_t level = 0U; level < page->mip_levels; ++level) {
                const MipLevelPixels &mip = upload.levels[level];
                glTexSubImage3D(GL_TEXTURE_2D_ARRAY, static_cast<GLint>(level),
                                0, 0, static_cast<GLint>(page->texture_layer),
                                static_cast<GLsizei>(mip.width), static_cast<GLsizei>(mip.height),
                                1, external_format, data_type, mip.bytes.data());
            }
        }

        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_BASE_LEVEL, 0);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_LEVEL,
                        static_cast<GLint>(group.mip_levels - 1U));
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        state.texture_arrays.push_back({set_id, group.pixel_format, group.depth, texture});
    }

    for (std::size_t index = 0U; index < catalog.page_count; ++index) {
        const DakGameRenderPage &page = catalog.pages[index];
        const auto key = std::make_pair(page.texture_set_id, page.texture_layer);
        state.page_layouts.emplace(key, PageLayout{
            page.page_id, page.width, page.height, page.mip_levels,
            page.alpha_mode, page.pixel_format
        });
        if (page.resident != 0U) state.resident_pages.insert(key);
    }

    if (!palettes.empty()) {
        glGenTextures(1, &state.palette_texture);
        if (state.palette_texture == 0U) {
            error = "cannot allocate the OpenGL palette-array object";
            state.releaseAssets();
            return false;
        }
        glBindTexture(GL_TEXTURE_2D_ARRAY, state.palette_texture);
        glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_RGBA8, 256, 1,
                     static_cast<GLsizei>(palettes.size()), 0, GL_RGBA,
                     GL_UNSIGNED_BYTE, nullptr);
        for (std::size_t index = 0U; index < palettes.size(); ++index) {
            glTexSubImage3D(GL_TEXTURE_2D_ARRAY, 0, 0, 0,
                            static_cast<GLint>(index), 256, 1, 1,
                            GL_RGBA, GL_UNSIGNED_BYTE, palettes[index]->rgba.data());
            state.palette_layers.push_back({
                palettes[index]->palette_id, static_cast<GLint>(index)
            });
        }
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }

    const GLenum upload_error = glGetError();
    if (upload_error != GL_NO_ERROR) {
        std::ostringstream message;
        message << "OpenGL atlas upload failed with error 0x" << std::hex << upload_error;
        error = message.str();
        state.releaseAssets();
        return false;
    }
    glBindTexture(GL_TEXTURE_2D_ARRAY, 0U);
    return true;
}

bool PotrebyX11Renderer::streamPage(
    const DakGameRenderPage &page,
    std::span<const MipLevelPixels> levels,
    std::string &error) {
    if (!impl_ || !impl_->open) {
        error = "X11 renderer is not open";
        return false;
    }
    Impl &state = *impl_;
    if (!state.makeCurrent(error)) return false;
    if (page.resident == 0U) {
        error = "streamPage requires a page metadata snapshot marked resident";
        return false;
    }

    const auto key = std::make_pair(page.texture_set_id, page.texture_layer);
    const auto layout_it = state.page_layouts.find(key);
    const TextureArray *texture = state.findTextureArray(page.texture_set_id);
    if (layout_it == state.page_layouts.end() || texture == nullptr ||
        layout_it->second.page_id != page.page_id ||
        layout_it->second.width != page.width ||
        layout_it->second.height != page.height ||
        layout_it->second.mip_levels != page.mip_levels ||
        layout_it->second.alpha_mode != page.alpha_mode ||
        layout_it->second.pixel_format != page.pixel_format ||
        page.texture_layer >= texture->depth) {
        error = "streamed atlas page does not match the immutable GPU catalog layout";
        return false;
    }
    if (levels.size() != page.mip_levels) {
        error = "streamed page mip count does not match the catalog";
        return false;
    }

    const std::size_t channels =
        page.pixel_format == DAK_RENDER_PIXEL_INDEX8 ? 1U : 4U;
    for (std::size_t level = 0U; level < levels.size(); ++level) {
        const MipLevelPixels &mip = levels[level];
        const std::uint32_t expected_width = std::max(1U, page.width >> level);
        const std::uint32_t expected_height = std::max(1U, page.height >> level);
        std::size_t expected_bytes = 0U;
        if (mip.width != expected_width || mip.height != expected_height ||
            !multiplyFits(expected_width, expected_height, expected_bytes) ||
            !multiplyFits(expected_bytes, channels, expected_bytes) ||
            mip.bytes.size() != expected_bytes) {
            error = "streamed mip has invalid dimensions or byte length";
            return false;
        }
    }

    const GLenum external_format = page.pixel_format == DAK_RENDER_PIXEL_INDEX8
        ? GL_RED_INTEGER : GL_RGBA;
    /* A failed replacement must not leave a partially updated page drawable. */
    state.resident_pages.erase(key);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glBindTexture(GL_TEXTURE_2D_ARRAY, texture->texture);
    for (std::uint16_t level = 0U; level < page.mip_levels; ++level) {
        const MipLevelPixels &mip = levels[level];
        glTexSubImage3D(
            GL_TEXTURE_2D_ARRAY, static_cast<GLint>(level),
            0, 0, static_cast<GLint>(page.texture_layer),
            static_cast<GLsizei>(mip.width), static_cast<GLsizei>(mip.height), 1,
            external_format, GL_UNSIGNED_BYTE, mip.bytes.data()
        );
    }
    glBindTexture(GL_TEXTURE_2D_ARRAY, 0U);
    const GLenum result = glGetError();
    if (result != GL_NO_ERROR) {
        std::ostringstream message;
        message << "streamed atlas upload failed with OpenGL error 0x"
                << std::hex << result;
        error = message.str();
        return false;
    }

    state.resident_pages.insert(key);
    return true;
}

bool PotrebyX11Renderer::evictPage(
    std::uint32_t texture_set_id,
    std::uint32_t texture_layer,
    std::string &error) {
    if (!impl_ || !impl_->open) {
        error = "X11 renderer is not open";
        return false;
    }
    Impl &state = *impl_;
    if (!state.makeCurrent(error)) return false;

    const auto key = std::make_pair(texture_set_id, texture_layer);
    const auto layout_it = state.page_layouts.find(key);
    const TextureArray *texture = state.findTextureArray(texture_set_id);
    if (layout_it == state.page_layouts.end() || texture == nullptr ||
        texture_layer >= texture->depth) {
        error = "cannot evict an atlas layer that is not part of this catalog";
        return false;
    }
    if (state.resident_pages.find(key) == state.resident_pages.end()) return true;

    const PageLayout &layout = layout_it->second;
    const std::size_t channels =
        layout.pixel_format == DAK_RENDER_PIXEL_INDEX8 ? 1U : 4U;
    const GLenum external_format = layout.pixel_format == DAK_RENDER_PIXEL_INDEX8
        ? GL_RED_INTEGER : GL_RGBA;

    try {
        glBindTexture(GL_TEXTURE_2D_ARRAY, texture->texture);
        for (std::uint16_t level = 0U; level < layout.mip_levels; ++level) {
            const std::uint32_t mip_width = std::max(1U, layout.width >> level);
            const std::uint32_t mip_height = std::max(1U, layout.height >> level);
            std::size_t byte_count = 0U;
            if (!multiplyFits(mip_width, mip_height, byte_count) ||
                !multiplyFits(byte_count, channels, byte_count)) {
                glBindTexture(GL_TEXTURE_2D_ARRAY, 0U);
                error = "atlas mip byte count overflows during eviction";
                return false;
            }
            const std::vector<std::uint8_t> zero_layer(byte_count, 0U);
            glTexSubImage3D(
                GL_TEXTURE_2D_ARRAY, static_cast<GLint>(level),
                0, 0, static_cast<GLint>(texture_layer),
                static_cast<GLsizei>(mip_width), static_cast<GLsizei>(mip_height), 1,
                external_format, GL_UNSIGNED_BYTE, zero_layer.data()
            );
        }
    } catch (const std::bad_alloc &) {
        glBindTexture(GL_TEXTURE_2D_ARRAY, 0U);
        error = "not enough host memory to scrub the evicted atlas layer";
        return false;
    }
    glBindTexture(GL_TEXTURE_2D_ARRAY, 0U);

    const GLenum result = glGetError();
    if (result != GL_NO_ERROR) {
        /* Some mip levels may already be cleared; fail closed as nonresident. */
        state.resident_pages.erase(key);
        std::ostringstream message;
        message << "atlas layer eviction failed with OpenGL error 0x"
                << std::hex << result;
        error = message.str();
        return false;
    }

    state.resident_pages.erase(key);
    return true;
}

bool PotrebyX11Renderer::pollEvents() {
    if (!impl_ || !impl_->open) return false;
    Impl &state = *impl_;
    XEvent event{};
    while (XPending(state.display) != 0) {
        XNextEvent(state.display, &event);
        if (event.type == ClientMessage &&
            static_cast<Atom>(event.xclient.data.l[0]) == state.wm_delete) {
            state.open = false;
            return false;
        }
        if (event.type == KeyPress && XLookupKeysym(&event.xkey, 0) == XK_Escape) {
            state.open = false;
            return false;
        }
        if (event.type == ConfigureNotify &&
            event.xconfigure.window == state.window) {
            state.width = event.xconfigure.width > 0
                ? static_cast<std::uint32_t>(event.xconfigure.width) : 1U;
            state.height = event.xconfigure.height > 0
                ? static_cast<std::uint32_t>(event.xconfigure.height) : 1U;
            if (state.context != nullptr && glXMakeCurrent(
                    state.display, state.window, state.context) != False) {
                glViewport(0, 0, static_cast<GLsizei>(state.width),
                           static_cast<GLsizei>(state.height));
            }
        }
    }
    return state.open;
}

bool PotrebyX11Renderer::drawFrame(
    std::span<const DakGameSpriteInstance> instances,
    std::span<const DakGameRenderBatch> batches,
    const X11Camera &camera,
    std::string &error) {
    if (!impl_ || !impl_->open) {
        error = "X11 renderer is not open";
        return false;
    }
    Impl &state = *impl_;
    if (!state.makeCurrent(error)) return false;
    if (instances.size() > state.max_sprites) {
        error = "sprite packet exceeds the fixed X11 renderer capacity";
        return false;
    }
    if (!std::isfinite(camera.left) || !std::isfinite(camera.top) ||
        !std::isfinite(camera.width) || !std::isfinite(camera.height) ||
        camera.width <= 0.0F || camera.height <= 0.0F) {
        error = "camera bounds must be finite with positive width and height";
        return false;
    }

    const auto started = std::chrono::steady_clock::now();
    state.vertices.clear();
    if (instances.empty()) {
        glViewport(0, 0, static_cast<GLsizei>(state.width), static_cast<GLsizei>(state.height));
        glClearColor(camera.clear_rgba[0], camera.clear_rgba[1],
                     camera.clear_rgba[2], camera.clear_rgba[3]);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glFinish();
        glXSwapBuffers(state.display, state.window);
        const auto finished = std::chrono::steady_clock::now();
        state.recordFrame(std::chrono::duration<double, std::milli>(finished - started).count());
        return true;
    }

    std::int32_t min_layer = instances.front().layer;
    std::int32_t max_layer = instances.front().layer;
    std::int32_t min_depth = instances.front().depth_q16;
    std::int32_t max_depth = instances.front().depth_q16;
    for (const DakGameSpriteInstance &instance : instances) {
        min_layer = std::min(min_layer, instance.layer);
        max_layer = std::max(max_layer, instance.layer);
        min_depth = std::min(min_depth, instance.depth_q16);
        max_depth = std::max(max_depth, instance.depth_q16);
    }

    const double layer_count =
        static_cast<double>(static_cast<std::int64_t>(max_layer) -
                            static_cast<std::int64_t>(min_layer) + 1);
    const double layer_step = 0.88 / layer_count;
    const double depth_span = layer_step * 0.85;
    const double depth_range = static_cast<double>(
        static_cast<std::int64_t>(max_depth) - static_cast<std::int64_t>(min_depth)
    );

    static constexpr std::array<Vec2, 6> corners{{
        {0.0F, 0.0F}, {1.0F, 0.0F}, {1.0F, 1.0F},
        {0.0F, 0.0F}, {1.0F, 1.0F}, {0.0F, 1.0F}
    }};

    for (const DakGameSpriteInstance &instance : instances) {
        const float width = q16(instance.width_q16);
        const float height = q16(instance.height_q16);
        const float scale_x = q16(instance.scale_x_q16);
        const float scale_y = q16(instance.scale_y_q16);
        const float local_scale_x = q16(instance.local_scale_x_q16);
        const float local_scale_y = q16(instance.local_scale_y_q16);
        const float offset_x = q16(instance.offset_x_q16) + q16(instance.draw_offset_x_q16);
        const float offset_y = q16(instance.offset_y_q16) + q16(instance.draw_offset_y_q16);
        const float world_x = q16(instance.world_x_q16);
        const float world_y = q16(instance.world_y_q16);
        const float pivot_x = q16(instance.pivot_x_q16);
        const float pivot_y = q16(instance.pivot_y_q16);
        const float support_x = q16(instance.support_x_q16);
        const float support_y = q16(instance.support_y_q16);
        const float local_rotation = static_cast<float>(
            static_cast<double>(instance.local_rotation_turns_q16) / kQ16One * kTau
        );
        const float rotation = static_cast<float>(
            static_cast<double>(instance.rotation_turns_q16) / kQ16One * kTau
        );
        const float local_cos = std::cos(local_rotation);
        const float local_sin = std::sin(local_rotation);
        const float world_cos = std::cos(rotation);
        const float world_sin = std::sin(rotation);

        const double layer_offset =
            static_cast<double>(static_cast<std::int64_t>(max_layer) - instance.layer) * layer_step;
        const double depth_normalized = depth_range > 0.0
            ? static_cast<double>(static_cast<std::int64_t>(instance.depth_q16) - min_depth) /
                depth_range
            : 0.5;
        const float depth = static_cast<float>(
            0.02 + layer_offset + depth_normalized * depth_span
        );

        const float tint_alpha = static_cast<float>((instance.tint_argb >> 24U) & 0xffU) / 255.0F;
        const float tint_red = static_cast<float>((instance.tint_argb >> 16U) & 0xffU) / 255.0F;
        const float tint_green = static_cast<float>((instance.tint_argb >> 8U) & 0xffU) / 255.0F;
        const float tint_blue = static_cast<float>(instance.tint_argb & 0xffU) / 255.0F;
        const TextureArray *texture = state.findTextureArray(instance.texture_set_id);
        if (texture == nullptr || instance.texture_layer >= texture->depth) {
            error = "render packet references an unknown texture array or invalid layer";
            return false;
        }
        if (!state.isResident(instance.texture_set_id, instance.texture_layer)) {
            error = "render packet references an atlas page that is not resident; the CPU builder must select its fallback";
            return false;
        }
        if (instance.sampler > DAK_RENDER_LINEAR_MIPMAP) {
            error = "render packet contains an unsupported sampler value";
            return false;
        }
        const GLint palette_layer = texture->pixel_format == DAK_RENDER_PIXEL_INDEX8
            ? state.findPaletteLayer(instance.palette_id) : 0;
        if (texture->pixel_format == DAK_RENDER_PIXEL_INDEX8 && palette_layer < 0) {
            error = "indexed sprite references a palette that has not been uploaded";
            return false;
        }

        for (const Vec2 corner : corners) {
            Vec2 local{
                corner.x * width - pivot_x,
                corner.y * height - pivot_y
            };
            local.x *= local_scale_x;
            local.y *= local_scale_y;
            const Vec2 local_rotated{
                local.x * local_cos - local.y * local_sin,
                local.x * local_sin + local.y * local_cos
            };
            local.x = local_rotated.x + pivot_x - support_x;
            local.y = local_rotated.y + pivot_y - support_y;
            local.x *= scale_x;
            local.y *= scale_y;
            const Vec2 world_rotated{
                local.x * world_cos - local.y * world_sin,
                local.x * world_sin + local.y * world_cos
            };
            const float world_pixel_x = world_x + offset_x + world_rotated.x;
            const float world_pixel_y = world_y + offset_y + world_rotated.y;
            const float ndc_x = ((world_pixel_x - camera.left) / camera.width) * 2.0F - 1.0F;
            const float ndc_y = 1.0F - ((world_pixel_y - camera.top) / camera.height) * 2.0F;

            const float u = q16(instance.u0_q16) +
                corner.x * (q16(instance.u1_q16) - q16(instance.u0_q16));
            /* DAK atlas coordinates use a top-left origin; GL uploads use bottom-left. */
            const float v = 1.0F - (
                q16(instance.v0_q16) +
                corner.y * (q16(instance.v1_q16) - q16(instance.v0_q16))
            );

            state.vertices.push_back({
                ndc_x, ndc_y, u, v,
                tint_red, tint_green, tint_blue, tint_alpha,
                depth,
                static_cast<GLint>(instance.texture_layer),
                palette_layer
            });
        }
    }

    glViewport(0, 0, static_cast<GLsizei>(state.width), static_cast<GLsizei>(state.height));
    glClearColor(camera.clear_rgba[0], camera.clear_rgba[1],
                 camera.clear_rgba[2], camera.clear_rgba[3]);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glUseProgram(state.program);
    glBindVertexArray(state.vao);
    glBindBuffer(GL_ARRAY_BUFFER, state.vertex_buffer);
    glBufferData(
        GL_ARRAY_BUFFER,
        static_cast<GLsizeiptr>(state.vertices.size() * sizeof(Vertex)),
        state.vertices.data(),
        GL_STREAM_DRAW
    );

    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D_ARRAY, state.palette_texture);
    glBindSampler(1U, state.samplers[0]);

    std::size_t expected_first_instance = 0U;
    for (const DakGameRenderBatch &batch : batches) {
        if (batch.instance_count == 0U ||
            batch.first_instance != expected_first_instance ||
            batch.first_instance > instances.size() ||
            batch.instance_count > instances.size() - batch.first_instance) {
            error = "render batches must form contiguous, non-empty ranges over the instance packet";
            return false;
        }
        if (batch.first_instance > static_cast<std::size_t>(std::numeric_limits<GLint>::max() / 6) ||
            batch.instance_count > static_cast<std::size_t>(std::numeric_limits<GLsizei>::max() / 6)) {
            error = "render batch exceeds the OpenGL draw range";
            return false;
        }
        if (batch.sampler > DAK_RENDER_LINEAR_MIPMAP) {
            error = "render batch contains an unsupported sampler value";
            return false;
        }

        for (std::size_t index = batch.first_instance;
             index < batch.first_instance + batch.instance_count; ++index) {
            const DakGameSpriteInstance &instance = instances[index];
            if (instance.texture_set_id != batch.texture_set_id ||
                instance.blend_mode != batch.blend_mode ||
                instance.sampler != batch.sampler) {
                error = "render batch key does not match its contained sprite instances";
                return false;
            }
        }

        const TextureArray *texture = state.findTextureArray(batch.texture_set_id);
        if (texture == nullptr) {
            error = "render batch references an unknown texture-array set";
            return false;
        }
        if (!setBlendState(batch.blend_mode, error)) return false;
        glBlendEquation(GL_FUNC_ADD);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D_ARRAY, texture->texture);
        const std::size_t sampler_index =
            texture->pixel_format == DAK_RENDER_PIXEL_INDEX8
                ? 0U : static_cast<std::size_t>(batch.sampler);
        glBindSampler(0U, state.samplers[sampler_index]);
        glUniform1i(state.indexed_uniform,
                    texture->pixel_format == DAK_RENDER_PIXEL_INDEX8 ? 1 : 0);

        const GLint first_vertex = static_cast<GLint>(batch.first_instance * 6U);
        const GLsizei vertex_count = static_cast<GLsizei>(batch.instance_count * 6U);
        glDrawArrays(GL_TRIANGLES, first_vertex, vertex_count);
        expected_first_instance += batch.instance_count;
    }
    if (expected_first_instance != instances.size()) {
        error = "render batches do not cover the full sprite instance packet";
        return false;
    }

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glBindSampler(0U, 0U);
    glBindSampler(1U, 0U);
    glFinish();
    glXSwapBuffers(state.display, state.window);
    const GLenum draw_error = glGetError();
    if (draw_error != GL_NO_ERROR) {
        std::ostringstream message;
        message << "OpenGL frame submission failed with error 0x" << std::hex << draw_error;
        error = message.str();
        return false;
    }

    const auto finished = std::chrono::steady_clock::now();
    state.recordFrame(std::chrono::duration<double, std::milli>(finished - started).count());
    return true;
}

bool PotrebyX11Renderer::buildAndDrawFrame(
    const DakGameRenderCatalog &catalog,
    const DakGameRenderConfig &config,
    const DakGameRenderSprite *sprites,
    std::size_t sprite_count,
    DakGameRenderSortKey *sort_keys,
    std::size_t sort_capacity,
    DakGameRenderSortKey *sort_scratch,
    std::size_t scratch_capacity,
    DakGameSpriteInstance *instances,
    std::size_t instance_capacity,
    DakGameRenderBatch *batches,
    std::size_t batch_capacity,
    DakGameRenderReport &report_out,
    const X11Camera &camera,
    DakGameStatus &game_status_out,
    std::string &error) {
    game_status_out = dak_game_render_build_frame(
        &catalog, &config, sprites, sprite_count,
        sort_keys, sort_capacity,
        sort_scratch, scratch_capacity,
        instances, instance_capacity,
        batches, batch_capacity,
        &report_out
    );
    if (game_status_out != DAK_GAME_OK) return false;

    return drawFrame(
        std::span<const DakGameSpriteInstance>(instances, report_out.instance_count),
        std::span<const DakGameRenderBatch>(batches, report_out.batch_count),
        camera,
        error
    );
}

bool PotrebyX11Renderer::captureRgba(std::span<std::uint8_t> output, std::string &error) const {
    if (!impl_ || !impl_->open) {
        error = "X11 renderer is not open";
        return false;
    }
    Impl &state = *impl_;
    if (!state.makeCurrent(error)) return false;

    std::size_t pixel_count = 0U;
    std::size_t expected_bytes = 0U;
    if (!multiplyFits(state.width, state.height, pixel_count) ||
        !multiplyFits(pixel_count, 4U, expected_bytes) ||
        output.size() != expected_bytes) {
        error = "capture buffer must contain exactly width * height * 4 RGBA bytes";
        return false;
    }

    glFinish();
    glReadBuffer(GL_FRONT);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, static_cast<GLsizei>(state.width),
                 static_cast<GLsizei>(state.height), GL_RGBA, GL_UNSIGNED_BYTE, output.data());
    const GLenum result = glGetError();
    if (result != GL_NO_ERROR) {
        std::ostringstream message;
        message << "front-buffer capture failed with error 0x" << std::hex << result;
        error = message.str();
        return false;
    }
    return true;
}

bool PotrebyX11Renderer::writePpm(const std::string &path, std::string &error) const {
    if (!impl_ || !impl_->open) {
        error = "X11 renderer is not open";
        return false;
    }
    std::size_t pixel_count = 0U;
    std::size_t byte_count = 0U;
    if (!multiplyFits(impl_->width, impl_->height, pixel_count) ||
        !multiplyFits(pixel_count, 4U, byte_count)) {
        error = "screenshot dimensions overflow the host size type";
        return false;
    }

    std::vector<std::uint8_t> pixels(byte_count);
    if (!captureRgba(pixels, error)) return false;

    std::ofstream output(path, std::ios::binary);
    if (!output) {
        error = "cannot open screenshot output path";
        return false;
    }
    output << "P6\n" << impl_->width << " " << impl_->height << "\n255\n";
    for (std::uint32_t y = impl_->height; y-- > 0U;) {
        for (std::uint32_t x = 0U; x < impl_->width; ++x) {
            const std::size_t offset =
                (static_cast<std::size_t>(y) * impl_->width + x) * 4U;
            output.put(static_cast<char>(pixels[offset]));
            output.put(static_cast<char>(pixels[offset + 1U]));
            output.put(static_cast<char>(pixels[offset + 2U]));
        }
    }
    if (!output.good()) {
        error = "screenshot write failed";
        return false;
    }
    return true;
}

FramePacingStats PotrebyX11Renderer::framePacing() const {
    FramePacingStats stats{};
    if (!impl_) return stats;
    const Impl &state = *impl_;
    stats.frames_rendered = state.frames_rendered;
    stats.last_frame_ms = state.last_frame_ms;
    if (state.timing_count == 0U) return stats;

    std::vector<double> sorted;
    sorted.reserve(state.timing_count);
    for (std::size_t index = 0U; index < state.timing_count; ++index) {
        sorted.push_back(state.frame_times[index]);
    }
    std::sort(sorted.begin(), sorted.end());
    const auto percentile = [&sorted](double fraction) {
        const std::size_t index = static_cast<std::size_t>(
            std::ceil(fraction * static_cast<double>(sorted.size())) - 1.0
        );
        return sorted[std::min(index, sorted.size() - 1U)];
    };
    stats.p50_frame_ms = percentile(0.50);
    stats.p95_frame_ms = percentile(0.95);
    stats.p99_frame_ms = percentile(0.99);
    return stats;
}

std::string PotrebyX11Renderer::rendererName() const {
    return impl_ ? impl_->renderer_name : std::string{};
}

std::uint32_t PotrebyX11Renderer::width() const noexcept {
    return impl_ ? impl_->width : 0U;
}

std::uint32_t PotrebyX11Renderer::height() const noexcept {
    return impl_ ? impl_->height : 0U;
}

bool PotrebyX11Renderer::isOpen() const noexcept {
    return impl_ && impl_->open;
}

void PotrebyX11Renderer::close() noexcept {
    if (impl_) {
        impl_->destroy();
        impl_.reset();
    }
}

} // namespace potreby
