#include "maishuji/pvr.hpp"

#include <kos.h>
#include <kos/version.h>
#include <sh4zam/shz_matrix.h>
#include <sh4zam/shz_version.h>
#include <sh4zam/shz_xmtrx.h>

#include <bit>
#include <cstddef>
#include <cstdint>

namespace {

constexpr std::size_t max_batch_size = 256;
constexpr std::size_t transforms_per_sample = 65'536;
constexpr std::size_t warmup_iterations = 4;
constexpr std::size_t measured_rounds = 3;
constexpr std::size_t batch_sizes[] = {16, 64, 256};

alignas(32) shz_vec4_t inputs[max_batch_size];
alignas(32) shz_vec4_t outputs[max_batch_size];
alignas(8) shz_mat4x4_t transform_matrix;
volatile std::uint32_t checksum_sink;

struct Measurement {
    std::uint64_t elapsed_us;
    std::uint32_t checksum;
};

constexpr const char *build_mode() noexcept {
#ifdef NDEBUG
    return "Release";
#else
    return "Debug";
#endif
}

void initialize_fixture() noexcept {
    transform_matrix = {{
        1.125f, 0.125f, -0.250f, 0.0f,
        -0.375f, 0.875f, 0.125f, 0.0f,
        0.250f, -0.125f, 1.250f, 0.0f,
        2.000f, -1.500f, 4.000f, 1.0f,
    }};

    for(std::size_t index = 0; index < max_batch_size; ++index) {
        const float centered = static_cast<float>(static_cast<int>(index) - 128);
        inputs[index] = shz_vec4_t{{
            centered * 0.03125f,
            static_cast<float>((index * 17U) % 97U) * 0.0625f - 3.0f,
            static_cast<float>((index * 29U) % 89U) * 0.046875f - 2.0f,
            1.0f,
        }};
    }
}

inline void retain_output_stores() noexcept {
    asm volatile("" : : "r"(outputs) : "memory");
}

void transform_baseline(std::size_t batch_size) noexcept {
    const float *matrix = transform_matrix.elem;
    for(std::size_t index = 0; index < batch_size; ++index) {
        const shz_vec4_t input = inputs[index];
        outputs[index] = shz_vec4_t{{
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
    retain_output_stores();
}

void transform_sh4zam(std::size_t batch_size) noexcept {
    shz_xmtrx_load_4x4(&transform_matrix);
    for(std::size_t index = 0; index < batch_size; ++index)
        outputs[index] = shz_xmtrx_transform_vec4(inputs[index]);
    retain_output_stores();
}

std::uint32_t output_checksum(std::size_t batch_size) noexcept {
    std::uint32_t hash = 2'166'136'261U;
    for(std::size_t index = 0; index < batch_size; ++index) {
        for(float component : outputs[index].e) {
            hash ^= std::bit_cast<std::uint32_t>(component);
            hash *= 16'777'619U;
        }
    }
    return hash;
}

template<typename Transform>
Measurement measure(Transform transform, std::size_t batch_size,
                    std::size_t iterations) noexcept {
    const std::uint64_t start_us = timer_us_gettime64();
    for(std::size_t iteration = 0; iteration < iterations; ++iteration)
        transform(batch_size);
    const std::uint64_t elapsed_us = timer_us_gettime64() - start_us;

    const std::uint32_t checksum = output_checksum(batch_size);
    checksum_sink ^= checksum;
    return {elapsed_us, checksum};
}

bool sh4zam_versions_match() noexcept {
    return shz_version_linked() == SHZ_VERSION;
}

void report_environment() noexcept {
    std::uint8_t linked_major{};
    std::uint16_t linked_minor{};
    std::uint8_t linked_patch{};
    shz_version_fields(shz_version_linked(), &linked_major, &linked_minor,
                       &linked_patch);

    dbglog(DBG_NOTICE,
           "maishuji: SH4ZAM benchmark environment "
           "(build=%s; compiler=%s; KOS=%s; headers=%u.%u.%u; linked=%u.%u.%u)\n",
           build_mode(), __VERSION__, KOS_VERSION_STRING,
           SHZ_VERSION_MAJOR, SHZ_VERSION_MINOR, SHZ_VERSION_PATCH,
           linked_major, linked_minor, linked_patch);
    dbglog(DBG_NOTICE,
           "maishuji: timing classification must be supplied externally; "
           "Flycast timings are diagnostic only\n");
}

bool run_benchmark() noexcept {
    if(!sh4zam_versions_match()) {
        dbglog(DBG_ERROR,
               "maishuji: SH4ZAM benchmark rejected a header/library mismatch\n");
        return false;
    }

    initialize_fixture();
    report_environment();

    for(const std::size_t batch_size : batch_sizes) {
        const std::size_t iterations = transforms_per_sample / batch_size;
        for(std::size_t warmup = 0; warmup < warmup_iterations; ++warmup) {
            transform_baseline(batch_size);
            transform_sh4zam(batch_size);
        }

        for(std::size_t round = 0; round < measured_rounds; ++round) {
            Measurement baseline{};
            Measurement sh4zam{};
            if((round & 1U) == 0U) {
                baseline = measure(transform_baseline, batch_size, iterations);
                sh4zam = measure(transform_sh4zam, batch_size, iterations);
            } else {
                sh4zam = measure(transform_sh4zam, batch_size, iterations);
                baseline = measure(transform_baseline, batch_size, iterations);
            }

            dbglog(DBG_NOTICE,
                   "maishuji: SH4ZAM benchmark raw "
                   "(batch=%u; transforms=%u; round=%u; "
                   "baseline_us=%llu; baseline_checksum=%08lx; "
                   "sh4zam_us=%llu; sh4zam_checksum=%08lx)\n",
                   static_cast<unsigned>(batch_size),
                   static_cast<unsigned>(batch_size * iterations),
                   static_cast<unsigned>(round + 1), baseline.elapsed_us,
                   static_cast<unsigned long>(baseline.checksum),
                   sh4zam.elapsed_us,
                   static_cast<unsigned long>(sh4zam.checksum));
        }
    }

    dbglog(DBG_NOTICE,
           "maishuji: SH4ZAM transform benchmark passed "
           "(3 batch sizes; 3 raw rounds; no speedup claim)\n");
    return true;
}

maishuji::Status draw_empty_frame(maishuji::Pvr &pvr) noexcept {
    maishuji::Frame frame;
    maishuji::Status status = pvr.begin_frame(frame);
    if(maishuji::failed(status))
        return status;

    maishuji::RenderList opaque;
    status = frame.begin_list(opaque, maishuji::List::Opaque);
    if(maishuji::failed(status))
        return status;

    status = opaque.finish();
    if(maishuji::failed(status))
        return status;
    return frame.finish();
}

} // namespace

int main() {
    if(!run_benchmark())
        return 1;

    maishuji::Pvr pvr;
    maishuji::Status status = pvr.initialize();
    if(maishuji::failed(status)) {
        dbglog(DBG_ERROR, "maishuji: PVR initialization failed: %s\n",
               maishuji::status_name(status));
        return 1;
    }

    constexpr int validation_frames = 600;
    for(int frame = 0; frame < validation_frames; ++frame) {
        status = draw_empty_frame(pvr);
        if(maishuji::failed(status)) {
            dbglog(DBG_ERROR, "maishuji: frame %d failed: %s\n", frame,
                   maishuji::status_name(status));
            (void)pvr.shutdown();
            return 1;
        }
    }

    status = pvr.shutdown();
    if(maishuji::failed(status)) {
        dbglog(DBG_ERROR, "maishuji: PVR shutdown failed: %s\n",
               maishuji::status_name(status));
        return 1;
    }
    return 0;
}
