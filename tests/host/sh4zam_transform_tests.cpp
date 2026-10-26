#include "sh4zam_transform_fixture.hpp"

#include <cmath>
#include <cstdlib>
#include <iostream>

namespace fixture = maishuji::sh4zam_fixture;

namespace {

int failures = 0;

void expect(bool condition, const char *message) {
    if(!condition) {
        std::cerr << "FAIL: " << message << '\n';
        ++failures;
    }
}

bool near(float actual, float expected, float tolerance = 0.0001f) {
    return std::fabs(actual - expected) <= tolerance;
}

void expect_vec(fixture::Vec4 actual, fixture::Vec4 expected,
                const char *message) {
    expect(near(actual.x, expected.x) && near(actual.y, expected.y) &&
               near(actual.z, expected.z) && near(actual.w, expected.w),
           message);
}

void test_identity_translation_and_scale() {
    const auto point = fixture::make_point(1.0f, -2.0f, 0.5f);
    expect_vec(fixture::transform(fixture::identity(), point), point,
               "identity preserves a point");
    expect_vec(fixture::transform(fixture::translation(2.0f, 3.0f, 4.0f), point),
               fixture::make_point(3.0f, 1.0f, 4.5f),
               "translation uses the final column");
    expect_vec(fixture::transform(fixture::scale(2.0f, 3.0f, 4.0f), point),
               fixture::make_point(2.0f, -6.0f, 2.0f),
               "scale uses the diagonal");
}

void test_rotation_and_composition() {
    const float half_pi = 1.57079632679f;
    const auto rotated = fixture::transform(
        fixture::rotation_z(half_pi), fixture::make_point(1.0f, 0.0f, 2.0f));
    expect_vec(rotated, fixture::make_point(0.0f, 1.0f, 2.0f),
               "positive Z rotation is right-handed");

    const auto composed = fixture::multiply(
        fixture::translation(2.0f, 3.0f, 4.0f),
        fixture::scale(2.0f, 3.0f, 4.0f));
    expect_vec(fixture::transform(composed, fixture::make_point(1.0f, -1.0f, 0.5f)),
               fixture::make_point(4.0f, 0.0f, 6.0f),
               "composition applies scale before translation");
}

void test_depth_classes_and_finite_outputs() {
    const auto vectors = fixture::fixture_vectors();
    expect(fixture::classify_depth(vectors[0]) == fixture::DepthClass::Visible,
           "positive depth is visible");
    expect(fixture::classify_depth(vectors[3]) == fixture::DepthClass::NearPlane,
           "small positive depth is near-plane");
    expect(fixture::classify_depth(vectors[5]) == fixture::DepthClass::BehindCamera,
           "negative depth is behind-camera");

    const auto matrix = fixture::multiply(
        fixture::translation(1.0f, -2.0f, 3.0f),
        fixture::rotation_z(0.375f));
    for(const auto vector : vectors)
        expect(fixture::finite(fixture::transform(matrix, vector)),
               "fixture transform remains finite");
}

void test_deterministic_fixture_checksum() {
    const auto vectors = fixture::fixture_vectors();
    const auto matrix = fixture::multiply(
        fixture::translation(1.0f, -2.0f, 3.0f),
        fixture::rotation_z(0.375f));
    const auto first = fixture::checksum(vectors, matrix);
    const auto second = fixture::checksum(vectors, matrix);
    expect(first == second && first != 0, "fixture checksum is deterministic");
}

} // namespace

int main() {
    test_identity_translation_and_scale();
    test_rotation_and_composition();
    test_depth_classes_and_finite_outputs();
    test_deterministic_fixture_checksum();

    if(failures != 0)
        return EXIT_FAILURE;
    std::cout << "SH4ZAM transform fixture tests passed\n";
    return EXIT_SUCCESS;
}
