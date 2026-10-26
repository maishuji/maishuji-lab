#include <dc/pvr.h>
#include <kos.h>
#include <kos/version.h>
#include <sh4zam/shz_matrix.h>
#include <sh4zam/shz_version.h>
#include <sh4zam/shz_xmtrx.h>

#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>

KOS_INIT_FLAGS(INIT_DEFAULT);

namespace {

constexpr std::size_t vertex_count = 256;
constexpr std::size_t triangle_count = vertex_count / 3;
constexpr std::size_t measured_rounds = 3;
constexpr std::size_t warmup_rounds = 2;
constexpr int capture_hold_frames = 600;

alignas(32) std::array<shz_vec4_t, vertex_count> inputs{};
alignas(32) std::array<shz_vec4_t, vertex_count> baseline_outputs{};
alignas(32) std::array<shz_vec4_t, vertex_count> sh4zam_outputs{};
alignas(8) shz_mat4x4_t transform_matrix{};
alignas(32) pvr_poly_hdr_t polygon_header{};

struct Timing {
    std::uint64_t transform_us = 0;
    std::uint64_t ready_us = 0;
    std::uint64_t submit_us = 0;
    std::uint64_t render_wait_us = 0;
    std::uint32_t checksum = 0;
};

void initialize_fixture() noexcept {
    // Keep the M5 CPU workload identical to M2; only the PVR phases are new.
    transform_matrix = {{
        1.125f, 0.125f, -0.250f, 0.0f,
        -0.375f, 0.875f, 0.125f, 0.0f,
        0.250f, -0.125f, 1.250f, 0.0f,
        2.000f, -1.500f, 4.000f, 1.0f,
    }};

    for(std::size_t index = 0; index < vertex_count; ++index) {
        const float centered = static_cast<float>(static_cast<int>(index) - 128);
        inputs[index] = {{
            centered * 0.03125f,
            static_cast<float>((index * 17U) % 97U) * 0.0625f - 3.0f,
            static_cast<float>((index * 29U) % 89U) * 0.046875f - 2.0f,
            1.0f,
        }};
    }
}

void transform_baseline() noexcept {
    const float *matrix = transform_matrix.elem;
    for(std::size_t index = 0; index < vertex_count; ++index) {
        const shz_vec4_t input = inputs[index];
        baseline_outputs[index] = {{
            matrix[0] * input.x + matrix[4] * input.y +
                matrix[8] * input.z + matrix[12] * input.w,
            matrix[1] * input.x + matrix[5] * input.y +
                matrix[9] * input.z + matrix[13] * input.w,
            matrix[2] * input.x + matrix[6] * input.y +
                matrix[10] * input.z + matrix[14] * input.w,
            matrix[3] * input.x + matrix[7] * input.y +
                matrix[11] * input.z + matrix[15] * input.w,
        }};
    }
}

void transform_sh4zam() noexcept {
    shz_xmtrx_load_4x4(&transform_matrix);
    for(std::size_t index = 0; index < vertex_count; ++index)
        sh4zam_outputs[index] = shz_xmtrx_transform_vec4(inputs[index]);
}

template<typename Output>
std::uint32_t checksum(const Output &outputs) noexcept {
    std::uint32_t hash = 2'166'136'261U;
    for(const auto &output : outputs) {
        for(const float component : output.e) {
            const auto quantized = static_cast<std::int32_t>(component * 1000.0f);
            hash ^= static_cast<std::uint32_t>(quantized);
            hash *= 16'777'619U;
        }
    }
    return hash;
}

void prepare_pvr() noexcept {
    pvr_poly_cxt_t context;
    pvr_poly_cxt_col(&context, PVR_LIST_OP_POLY);
    context.gen.culling = PVR_CULLING_NONE;
    context.gen.shading = PVR_SHADE_FLAT;
    pvr_poly_compile(&polygon_header, &context);
}

template<typename Output>
int submit_geometry(const Output &outputs) noexcept {
    pvr_scene_begin();
    if(pvr_list_begin(PVR_LIST_OP_POLY) < 0)
        return -1;
    if(pvr_prim(&polygon_header, sizeof(polygon_header)) < 0)
        return -1;

    for(std::size_t index = 0; index < outputs.size(); ++index) {
        const auto &output = outputs[index];
        pvr_vertex_t vertex{};
        vertex.flags = (index + 1 == outputs.size()) ?
            PVR_CMD_VERTEX_EOL : PVR_CMD_VERTEX;
        vertex.x = output.x;
        vertex.y = output.y;
        vertex.z = output.z;
        vertex.argb = 0xff030509;
        vertex.oargb = 0;
        if(pvr_prim(&vertex, sizeof(vertex)) < 0)
            return -1;
    }
    return pvr_list_finish() < 0 || pvr_scene_finish() < 0 ? -1 : 0;
}

int wait_for_render() noexcept {
    return pvr_wait_render_done() < 0 ? -1 : 0;
}

template<typename Transform, typename Output>
Timing measure_path(Transform transform, const Output &outputs) noexcept {
    const std::uint64_t transform_start = timer_us_gettime64();
    transform();
    const std::uint64_t transform_us = timer_us_gettime64() - transform_start;

    const std::uint64_t ready_start = timer_us_gettime64();
    const int ready_status = pvr_wait_ready();
    const std::uint64_t ready_us = timer_us_gettime64() - ready_start;
    if(ready_status < 0)
        return {transform_us, ready_us, 0, 0, 0};

    const std::uint64_t submit_start = timer_us_gettime64();
    const int submit_status = submit_geometry(outputs);
    const std::uint64_t submit_us = timer_us_gettime64() - submit_start;
    if(submit_status < 0)
        return {transform_us, ready_us, submit_us, 0, 0};

    const std::uint64_t render_start = timer_us_gettime64();
    const int render_status = wait_for_render();
    const std::uint64_t render_wait_us = timer_us_gettime64() - render_start;
    if(render_status < 0)
        return {transform_us, ready_us, submit_us, render_wait_us, 0};

    return {transform_us, ready_us, submit_us, render_wait_us,
            checksum(outputs)};
}

int draw_empty_frame() noexcept {
    if(pvr_wait_ready() < 0)
        return -1;
    pvr_scene_begin();
    if(pvr_list_begin(PVR_LIST_OP_POLY) < 0)
        return -1;
    if(pvr_list_finish() < 0 || pvr_scene_finish() < 0)
        return -1;
    return pvr_wait_render_done();
}

void report_environment() noexcept {
    std::uint8_t linked_major{};
    std::uint16_t linked_minor{};
    std::uint8_t linked_patch{};
    shz_version_fields(shz_version_linked(), &linked_major, &linked_minor,
                       &linked_patch);
    dbglog(DBG_NOTICE,
           "maishuji: SH4ZAM PVR benchmark environment "
           "(build=%s; compiler=%s; KOS=%s; headers=%u.%u.%u; linked=%u.%u.%u; "
           "classification=Flycast diagnostic only)\n",
#ifdef NDEBUG
           "Release",
#else
           "Debug",
#endif
           __VERSION__, KOS_VERSION_STRING, SHZ_VERSION_MAJOR, SHZ_VERSION_MINOR,
           SHZ_VERSION_PATCH, linked_major, linked_minor, linked_patch);
}

void report_timing(const char *path, std::size_t round,
                   const Timing &timing) noexcept {
    dbglog(DBG_NOTICE,
           "maishuji: SH4ZAM PVR benchmark raw "
           "(path=%s; round=%u; vertices=%u; transform_us=%llu; "
           "ready_us=%llu; submit_us=%llu; render_wait_us=%llu; checksum=%08lx)\n",
           path, static_cast<unsigned>(round), static_cast<unsigned>(vertex_count),
           timing.transform_us, timing.ready_us, timing.submit_us,
           timing.render_wait_us, static_cast<unsigned long>(timing.checksum));
}

} // namespace

int main() {
    if(shz_version_linked() != SHZ_VERSION)
        return 1;

    pvr_init_params_t params = {
        {PVR_BINSIZE_16, PVR_BINSIZE_0, PVR_BINSIZE_16,
         PVR_BINSIZE_0, PVR_BINSIZE_16},
        512 * 1024, 0, 0, 0, 3, 0};
    if(pvr_init(&params) < 0)
        return 1;

    initialize_fixture();
    prepare_pvr();
    report_environment();

    for(std::size_t warmup = 0; warmup < warmup_rounds; ++warmup) {
        if(measure_path(transform_baseline, baseline_outputs).checksum == 0 ||
           measure_path(transform_sh4zam, sh4zam_outputs).checksum == 0) {
            pvr_shutdown();
            return 1;
        }
    }

    for(std::size_t round = 1; round <= measured_rounds; ++round) {
        Timing baseline{};
        Timing sh4zam{};
        if((round & 1U) != 0U) {
            baseline = measure_path(transform_baseline, baseline_outputs);
            sh4zam = measure_path(transform_sh4zam, sh4zam_outputs);
        } else {
            sh4zam = measure_path(transform_sh4zam, sh4zam_outputs);
            baseline = measure_path(transform_baseline, baseline_outputs);
        }
        if(baseline.checksum == 0 || baseline.checksum != sh4zam.checksum ||
           sh4zam.checksum == 0) {
            dbglog(DBG_ERROR,
                   "maishuji: SH4ZAM PVR benchmark checksum mismatch "
                   "(baseline=%08lx; sh4zam=%08lx)\n",
                   static_cast<unsigned long>(baseline.checksum),
                   static_cast<unsigned long>(sh4zam.checksum));
            pvr_shutdown();
            return 1;
        }
        report_timing("baseline", round, baseline);
        report_timing("sh4zam", round, sh4zam);
    }

    for(int frame = 0; frame < capture_hold_frames; ++frame) {
        if(draw_empty_frame() < 0) {
            pvr_shutdown();
            return 1;
        }
    }

    dbglog(DBG_NOTICE,
           "maishuji: SH4ZAM PVR benchmark passed "
           "(transform/ready/submit/render-wait separated; 3 rounds; "
           "Flycast diagnostic only; no hardware claim)\n");
    return pvr_shutdown() < 0 ? 1 : 0;
}
