#include "maishuji/pvr.hpp"

#include "sh4zam_transform_fixture.hpp"

#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <span>

#include <dc/biosfont.h>
#include <kos.h>
#include <sh4zam/shz_matrix.h>
#include <sh4zam/shz_version.h>
#include <sh4zam/shz_xmtrx.h>

namespace {

constexpr int warmup_frames = 120;
constexpr int capture_hold_frames = 900;
constexpr float screen_width = 640.0f;
constexpr float screen_height = 480.0f;
constexpr std::size_t cube_vertex_count = 8;
constexpr std::size_t cube_triangle_count = 12;
constexpr std::uint16_t text_width = 512;
constexpr std::uint16_t text_height = 128;

using FixtureVec4 = maishuji::sh4zam_fixture::Vec4;
using FixtureMat4 = maishuji::sh4zam_fixture::Mat4;

constexpr std::array<FixtureVec4, cube_vertex_count> cube_vertices{{
    {-1.0f, -1.0f, -1.0f, 1.0f},
    {-1.0f, 1.0f, -1.0f, 1.0f},
    {1.0f, 1.0f, -1.0f, 1.0f},
    {1.0f, -1.0f, -1.0f, 1.0f},
    {-1.0f, -1.0f, 1.0f, 1.0f},
    {-1.0f, 1.0f, 1.0f, 1.0f},
    {1.0f, 1.0f, 1.0f, 1.0f},
    {1.0f, -1.0f, 1.0f, 1.0f},
}};

constexpr std::array<std::uint8_t, cube_triangle_count * 3> cube_indices{{
    0, 1, 2, 0, 2, 3, // back
    4, 6, 5, 4, 7, 6, // front
    0, 4, 5, 0, 5, 1, // left
    3, 2, 6, 3, 6, 7, // right
    1, 5, 6, 1, 6, 2, // top
    0, 3, 7, 0, 7, 4, // bottom
}};

constexpr std::array<maishuji::Color, 6> baseline_colors{{
    {205, 120, 55, 255}, {255, 190, 75, 255}, {180, 90, 50, 255},
    {245, 155, 55, 255}, {255, 220, 120, 255}, {150, 70, 45, 255},
}};

constexpr std::array<maishuji::Color, 6> sh4zam_colors{{
    {55, 120, 220, 255}, {80, 205, 245, 255}, {45, 90, 185, 255},
    {60, 165, 230, 255}, {140, 230, 255, 255}, {35, 70, 150, 255},
}};

struct ProjectedVertex {
    float x;
    float y;
    float z;
};

struct PvrImage {
    std::array<ProjectedVertex, cube_vertex_count> vertices{};
    std::array<maishuji::Triangle, cube_triangle_count> triangles{};
};

constexpr maishuji::Quad panel(float left, float top, float right, float bottom,
                               float depth, maishuji::Color color) noexcept {
    return {{left, top, depth, color}, {left, bottom, depth, color},
            {right, top, depth, color}, {right, bottom, depth, color}};
}

FixtureMat4 scene_matrix(float center_x, float angle) noexcept {
    const auto move = maishuji::sh4zam_fixture::translation(center_x, 270.0f, 0.45f);
    const auto rotate = maishuji::sh4zam_fixture::rotation_z(angle);
    const auto size = maishuji::sh4zam_fixture::scale(74.0f, 74.0f, 0.08f);
    return maishuji::sh4zam_fixture::multiply(
        move, maishuji::sh4zam_fixture::multiply(rotate, size));
}

ProjectedVertex to_screen(FixtureVec4 vertex) noexcept {
    return {vertex.x, vertex.y, vertex.z};
}

PvrImage make_baseline_image(const FixtureMat4 &matrix,
                             const std::array<maishuji::Color, 6> &colors) noexcept {
    PvrImage image{};
    for(std::size_t index = 0; index < cube_vertex_count; ++index)
        image.vertices[index] = to_screen(
            maishuji::sh4zam_fixture::transform(matrix, cube_vertices[index]));

    for(std::size_t triangle = 0; triangle < cube_triangle_count; ++triangle) {
        const auto make_vertex = [&](std::size_t corner) {
            const auto &point = image.vertices[cube_indices[triangle * 3 + corner]];
            return maishuji::Vertex{point.x, point.y, point.z,
                                    colors[triangle / 2]};
        };
        image.triangles[triangle] = {
            make_vertex(0), make_vertex(1), make_vertex(2)};
    }
    return image;
}

PvrImage make_sh4zam_image(const FixtureMat4 &matrix,
                           const std::array<maishuji::Color, 6> &colors) noexcept {
    shz_mat4x4_t sh4zam_matrix{};
    for(std::size_t index = 0; index < 16; ++index)
        sh4zam_matrix.elem[index] = matrix.element[index];
    shz_xmtrx_load_4x4(&sh4zam_matrix);

    PvrImage image{};
    for(std::size_t index = 0; index < cube_vertex_count; ++index) {
        const shz_vec4_t transformed = shz_xmtrx_transform_vec4({{
            cube_vertices[index].x, cube_vertices[index].y,
            cube_vertices[index].z, cube_vertices[index].w,
        }});
        image.vertices[index] = to_screen(
            {transformed.x, transformed.y, transformed.z, transformed.w});
    }

    for(std::size_t triangle = 0; triangle < cube_triangle_count; ++triangle) {
        const auto make_vertex = [&](std::size_t corner) {
            const auto &point = image.vertices[cube_indices[triangle * 3 + corner]];
            return maishuji::Vertex{point.x, point.y, point.z,
                                    colors[triangle / 2]};
        };
        image.triangles[triangle] = {
            make_vertex(0), make_vertex(1), make_vertex(2)};
    }
    return image;
}

std::uint32_t image_checksum(const PvrImage &image,
                             float center_x) noexcept {
    std::uint32_t hash = 2'166'136'261U;
    for(const auto &vertex : image.vertices) {
        for(const float component : {vertex.x - center_x,
                                     vertex.y - 270.0f, vertex.z}) {
            const auto quantized = static_cast<std::int32_t>(component * 1000.0f);
            hash ^= static_cast<std::uint32_t>(quantized);
            hash *= 16'777'619U;
        }
    }
    return hash;
}

maishuji::Status submit_image(maishuji::RenderList &list,
                              const PvrImage &image) noexcept {
    const maishuji::PrimitiveConfiguration configuration{
        maishuji::Culling::None, maishuji::DepthCompare::Greater, true, false};
    for(const auto &triangle : image.triangles) {
        const auto status = list.submit(triangle, configuration);
        if(maishuji::failed(status))
            return status;
    }
    return maishuji::Status::Success;
}

maishuji::TexturedQuad label_quad() noexcept {
    return {{32, 12, 0.9f, 0, 0}, {32, 138, 0.9f, 0, 1},
            {608, 12, 0.9f, 1, 0}, {608, 138, 0.9f, 1, 1}};
}

maishuji::Status upload_label(maishuji::Pvr &pvr, maishuji::Texture &texture) noexcept {
    alignas(32) static std::array<std::uint16_t, text_width * text_height> pixels{};
    pixels.fill(0);
    bfont_set_encoding(BFONT_CODE_ISO8859_1);
    bfont_draw_str_ex(
        pixels.data(), text_width, 0xffff, 0x0000, 16, false,
        "SH4ZAM TRANSFORM LESSON\n"
        "LEFT: SCALAR BASELINE       RIGHT: XMTRX / FTRV\n"
        "SAME VERTICES / SAME MATRIX / SAME PVR SUBMISSION\n"
        "M3 ORACLE CONVENTIONS APPLIED TO BOTH PATHS");

    maishuji::Status status = texture.allocate(pvr, text_width, text_height);
    if(maishuji::failed(status))
        return status;
    return texture.upload(std::span<const std::uint16_t>{pixels});
}

maishuji::Status draw_frame(maishuji::Pvr &pvr, const maishuji::Texture &label,
                            int frame, std::uint32_t &baseline_checksum,
                            std::uint32_t &sh4zam_checksum) noexcept {
    const float angle = frame < warmup_frames ? static_cast<float>(frame) * 0.02f : 0.28f;
    const auto baseline = make_baseline_image(scene_matrix(190.0f, angle),
                                              baseline_colors);
    const auto sh4zam = make_sh4zam_image(scene_matrix(450.0f, angle),
                                           sh4zam_colors);
    baseline_checksum = image_checksum(baseline, 190.0f);
    sh4zam_checksum = image_checksum(sh4zam, 450.0f);

    maishuji::Frame frame_guard;
    maishuji::Status status = pvr.begin_frame(frame_guard);
    if(maishuji::failed(status))
        return status;

    maishuji::RenderList opaque;
    status = frame_guard.begin_list(opaque, maishuji::List::Opaque);
    if(maishuji::failed(status))
        return status;
    status = opaque.submit(panel(0, 0, screen_width, screen_height, 0.02f,
                                 {7, 12, 28, 255}));
    if(maishuji::failed(status))
        return status;
    status = opaque.submit(panel(24, 154, 316, 446, 0.03f,
                                 {34, 25, 26, 255}));
    if(maishuji::failed(status))
        return status;
    status = opaque.submit(panel(324, 154, 616, 446, 0.03f,
                                 {18, 29, 42, 255}));
    if(maishuji::failed(status))
        return status;
    status = submit_image(opaque, baseline);
    if(maishuji::failed(status))
        return status;
    status = submit_image(opaque, sh4zam);
    if(maishuji::failed(status))
        return status;
    status = opaque.finish();
    if(maishuji::failed(status))
        return status;

    maishuji::RenderList text;
    status = frame_guard.begin_list(text, maishuji::List::PunchThrough);
    if(maishuji::failed(status))
        return status;
    status = text.submit(label, label_quad());
    if(maishuji::failed(status))
        return status;
    status = text.finish();
    if(maishuji::failed(status))
        return status;
    return frame_guard.finish();
}

int fail(maishuji::Pvr &pvr, maishuji::Texture &label,
         maishuji::Status status) noexcept {
    dbglog(DBG_ERROR, "maishuji: SH4ZAM PVR lesson failed: %s\n",
           maishuji::status_name(status));
    (void)label.release();
    (void)pvr.shutdown();
    return 1;
}

} // namespace

int main() {
    if(shz_version_linked() != SHZ_VERSION) {
        dbglog(DBG_ERROR, "maishuji: SH4ZAM PVR lesson version mismatch\n");
        return 1;
    }

    maishuji::Pvr pvr;
    maishuji::Status status = pvr.initialize();
    if(maishuji::failed(status))
        return 1;
    maishuji::Texture label;
    status = upload_label(pvr, label);
    if(maishuji::failed(status))
        return fail(pvr, label, status);

    std::uint32_t baseline_checksum = 0;
    std::uint32_t sh4zam_checksum = 0;
    for(int frame = 0; frame < warmup_frames + capture_hold_frames; ++frame) {
        status = draw_frame(pvr, label, frame, baseline_checksum, sh4zam_checksum);
        if(maishuji::failed(status))
            return fail(pvr, label, status);

        if(frame == warmup_frames - 1) {
            if(baseline_checksum != sh4zam_checksum) {
                dbglog(DBG_ERROR,
                       "maishuji: SH4ZAM PVR lesson output mismatch "
                       "(baseline=%08lx; sh4zam=%08lx)\n",
                       static_cast<unsigned long>(baseline_checksum),
                       static_cast<unsigned long>(sh4zam_checksum));
                return fail(pvr, label, maishuji::Status::MeshProjectionFailed);
            }
            dbglog(DBG_NOTICE,
                   "maishuji: SH4ZAM PVR lesson passed "
                   "(baseline=12 triangles; sh4zam=12 triangles; "
                   "matched checksum; no hardware claim)\n");
        }
    }

    status = label.release();
    if(maishuji::failed(status))
        return fail(pvr, label, status);
    status = pvr.shutdown();
    if(maishuji::failed(status))
        return 1;
    return 0;
}
