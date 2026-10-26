#pragma once

#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace maishuji::sh4zam_fixture {

struct Vec4 {
    float x;
    float y;
    float z;
    float w;
};

struct Mat4 {
    // Column-major storage: element[column * 4 + row].
    std::array<float, 16> element{};
};

enum class DepthClass {
    Visible,
    NearPlane,
    BehindCamera,
};

constexpr Vec4 identity_point() noexcept {
    return {1.25f, -2.5f, 3.75f, 1.0f};
}

constexpr Vec4 make_point(float x, float y, float z) noexcept {
    return {x, y, z, 1.0f};
}

constexpr Mat4 identity() noexcept {
    return {{{
        1.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 1.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 1.0f, 0.0f,
        0.0f, 0.0f, 0.0f, 1.0f,
    }}};
}

constexpr Mat4 translation(float x, float y, float z) noexcept {
    Mat4 result = identity();
    result.element[12] = x;
    result.element[13] = y;
    result.element[14] = z;
    return result;
}

constexpr Mat4 scale(float x, float y, float z) noexcept {
    Mat4 result{};
    result.element[0] = x;
    result.element[5] = y;
    result.element[10] = z;
    result.element[15] = 1.0f;
    return result;
}

inline Mat4 rotation_z(float radians) noexcept {
    const float cosine = std::cos(radians);
    const float sine = std::sin(radians);
    return {{{
        cosine, sine, 0.0f, 0.0f,
        -sine, cosine, 0.0f, 0.0f,
        0.0f, 0.0f, 1.0f, 0.0f,
        0.0f, 0.0f, 0.0f, 1.0f,
    }}};
}

constexpr Vec4 transform(const Mat4 &matrix, const Vec4 &vector) noexcept {
    return {
        matrix.element[0] * vector.x + matrix.element[4] * vector.y +
            matrix.element[8] * vector.z + matrix.element[12] * vector.w,
        matrix.element[1] * vector.x + matrix.element[5] * vector.y +
            matrix.element[9] * vector.z + matrix.element[13] * vector.w,
        matrix.element[2] * vector.x + matrix.element[6] * vector.y +
            matrix.element[10] * vector.z + matrix.element[14] * vector.w,
        matrix.element[3] * vector.x + matrix.element[7] * vector.y +
            matrix.element[11] * vector.z + matrix.element[15] * vector.w,
    };
}

constexpr Mat4 multiply(const Mat4 &left, const Mat4 &right) noexcept {
    Mat4 result{};
    for(std::size_t column = 0; column < 4; ++column) {
        for(std::size_t row = 0; row < 4; ++row) {
            float value = 0.0f;
            for(std::size_t inner = 0; inner < 4; ++inner)
                value += left.element[inner * 4 + row] *
                    right.element[column * 4 + inner];
            result.element[column * 4 + row] = value;
        }
    }
    return result;
}

constexpr DepthClass classify_depth(const Vec4 &point) noexcept {
    if(point.z < 0.0f)
        return DepthClass::BehindCamera;
    if(point.z < 0.1f)
        return DepthClass::NearPlane;
    return DepthClass::Visible;
}

inline bool finite(const Vec4 &vector) noexcept {
    return std::isfinite(vector.x) && std::isfinite(vector.y) &&
           std::isfinite(vector.z) && std::isfinite(vector.w);
}

inline std::uint32_t checksum(const std::array<Vec4, 8> &vectors,
                              const Mat4 &matrix) noexcept {
    std::uint32_t hash = 2'166'136'261U;
    for(const Vec4 &vector : vectors) {
        const Vec4 transformed = transform(matrix, vector);
        for(const float component : {transformed.x, transformed.y,
                                     transformed.z, transformed.w}) {
            hash ^= std::bit_cast<std::uint32_t>(component);
            hash *= 16'777'619U;
        }
    }
    return hash;
}

constexpr std::array<Vec4, 8> fixture_vectors() noexcept {
    return {{
        make_point(-1.0f, -0.5f, 2.0f),
        make_point(0.0f, 0.5f, 4.0f),
        make_point(1.0f, -0.25f, 8.0f),
        make_point(-0.75f, 0.75f, 0.05f),
        make_point(0.25f, -0.75f, 0.09f),
        make_point(0.5f, 0.25f, -0.01f),
        make_point(-0.25f, 0.25f, -1.0f),
        identity_point(),
    }};
}

} // namespace maishuji::sh4zam_fixture
