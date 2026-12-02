cmake_minimum_required(VERSION 3.13)

project(maishuji-lab LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Python is a host-side asset tool, including during cross-compilation.
find_package(Python3 3.10 REQUIRED COMPONENTS Interpreter)
set(car_asset_dir "${CMAKE_CURRENT_BINARY_DIR}/generated")
set(car_asset_outputs
    "${car_asset_dir}/car_2cv_mesh.hpp"
    "${car_asset_dir}/car_2cv_model_asset.hpp"
    "${car_asset_dir}/car_2cv_texture.hpp"
    "${car_asset_dir}/car_2cv_texture.ppm"
    "${car_asset_dir}/car_2cv_preview.svg"
)
add_custom_command(
    OUTPUT ${car_asset_outputs}
    COMMAND "${Python3_EXECUTABLE}" -B
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/generate-2cv-model.py"
        --output-dir "${car_asset_dir}"
    DEPENDS
        tools/generate-2cv-model.py tools/obj-to-dcmodel.py
        advanced_examples/assets/car_2cv.obj advanced_examples/assets/car_2cv.mtl
    COMMENT "Deriving the 2CV mesh and opaque color atlas"
    VERBATIM
)
add_custom_target(maishuji-car-assets DEPENDS ${car_asset_outputs})

function(maishuji_use_car_assets target)
    add_dependencies(${target} maishuji-car-assets)
    target_include_directories(${target} PRIVATE "${car_asset_dir}")
endfunction()

if(CMAKE_SYSTEM_NAME STREQUAL "dreamcast")
    include("${KOS_BASE}/utils/cmake/kallistios.cmake")

    add_library(maishuji STATIC
        src/pvr.cpp
        src/input.cpp
        src/kos/input_backend.cpp
        src/kos/pvr_backend.cpp
    )
    target_include_directories(maishuji
        PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include"
        PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src"
    )
    target_compile_options(maishuji PRIVATE -fno-exceptions -fno-rtti)

    add_executable(maishuji-pvr-smoke examples/pvr_smoke.cpp)
    target_compile_options(maishuji-pvr-smoke PRIVATE -fno-exceptions -fno-rtti)

    add_executable(maishuji-hello-pvr examples/01-hello-pvr.cpp)
    target_link_libraries(maishuji-hello-pvr PRIVATE maishuji)
    target_compile_options(maishuji-hello-pvr PRIVATE -fno-exceptions -fno-rtti)

    add_executable(maishuji-colored-primitives examples/02-colored-primitives.cpp)
    target_link_libraries(maishuji-colored-primitives PRIVATE maishuji)
    target_compile_options(maishuji-colored-primitives PRIVATE -fno-exceptions -fno-rtti)

    add_executable(maishuji-textured-quad examples/03-textured-quad.cpp)
    target_link_libraries(maishuji-textured-quad PRIVATE maishuji)
    target_compile_options(maishuji-textured-quad PRIVATE -fno-exceptions -fno-rtti)

    add_executable(maishuji-pixel-sprites examples/04-pixel-sprites.cpp)
    target_link_libraries(maishuji-pixel-sprites PRIVATE maishuji)
    target_compile_options(maishuji-pixel-sprites PRIVATE -fno-exceptions -fno-rtti)

    add_executable(maishuji-basic-3d examples/05-basic-3d.cpp)
    target_link_libraries(maishuji-basic-3d PRIVATE maishuji)
    target_compile_options(maishuji-basic-3d PRIVATE -fno-exceptions -fno-rtti)

    add_executable(maishuji-fogged-3d examples/06-fogged-3d.cpp)
    target_link_libraries(maishuji-fogged-3d PRIVATE maishuji)
    target_compile_options(maishuji-fogged-3d PRIVATE -fno-exceptions -fno-rtti)

    add_executable(maishuji-pvr-lighting examples/07-pvr-lighting.cpp)
    target_link_libraries(maishuji-pvr-lighting PRIVATE maishuji)
    target_compile_options(maishuji-pvr-lighting PRIVATE -fno-exceptions -fno-rtti)

    add_executable(maishuji-pvr-text examples/08-pvr-text.cpp)
    target_link_libraries(maishuji-pvr-text PRIVATE maishuji)
    target_compile_options(maishuji-pvr-text PRIVATE -fno-exceptions -fno-rtti)

    add_executable(maishuji-particle-batch examples/09-particle-batch.cpp)
    target_link_libraries(maishuji-particle-batch PRIVATE maishuji)
    target_compile_options(maishuji-particle-batch PRIVATE -fno-exceptions -fno-rtti)

    add_executable(maishuji-pvr-budget examples/10-pvr-budget.cpp)
    target_link_libraries(maishuji-pvr-budget PRIVATE maishuji)
    target_compile_options(maishuji-pvr-budget PRIVATE -fno-exceptions -fno-rtti)

    add_executable(maishuji-advanced-multilingual-text
        advanced_examples/01-multilingual-text.cpp)
    target_link_libraries(maishuji-advanced-multilingual-text PRIVATE maishuji)
    target_compile_options(maishuji-advanced-multilingual-text PRIVATE
        -fno-exceptions -fno-rtti)

    add_executable(maishuji-pvr-asset
        advanced_examples/02-pvr-asset.cpp)
    target_link_libraries(maishuji-pvr-asset PRIVATE maishuji)
    target_compile_options(maishuji-pvr-asset PRIVATE
        -fno-exceptions -fno-rtti)

    add_executable(maishuji-textured-3d
        advanced_examples/03-textured-3d.cpp)
    target_link_libraries(maishuji-textured-3d PRIVATE maishuji)
    target_compile_options(maishuji-textured-3d PRIVATE
        -fno-exceptions -fno-rtti)

    add_executable(maishuji-heightmapped-terrain
        advanced_examples/04-heightmapped-terrain.cpp)
    target_link_libraries(maishuji-heightmapped-terrain PRIVATE maishuji)
    target_compile_options(maishuji-heightmapped-terrain PRIVATE
        -fno-exceptions -fno-rtti)

    add_executable(maishuji-terrain-walk
        advanced_examples/05-terrain-walk.cpp)
    target_link_libraries(maishuji-terrain-walk PRIVATE maishuji)
    target_compile_options(maishuji-terrain-walk PRIVATE
        -fno-exceptions -fno-rtti)

    add_executable(maishuji-mipmap-texture
        advanced_examples/06-mipmap-texture.cpp)
    target_link_libraries(maishuji-mipmap-texture PRIVATE maishuji)
    target_compile_options(maishuji-mipmap-texture PRIVATE
        -fno-exceptions -fno-rtti)

    add_executable(maishuji-model-loader
        advanced_examples/07-model-loader.cpp)
    target_link_libraries(maishuji-model-loader PRIVATE maishuji)
    target_compile_options(maishuji-model-loader PRIVATE
        -fno-exceptions -fno-rtti)

    add_executable(maishuji-human-model-loader
        advanced_examples/07-model-loader.cpp)
    target_compile_definitions(maishuji-human-model-loader PRIVATE
        MAISHUJI_HUMAN_MODEL=1)
    target_link_libraries(maishuji-human-model-loader PRIVATE maishuji)
    target_compile_options(maishuji-human-model-loader PRIVATE
        -fno-exceptions -fno-rtti)

    add_executable(maishuji-multi-texture
        advanced_examples/08-multi-texture.cpp)
    target_link_libraries(maishuji-multi-texture PRIVATE maishuji)
    target_compile_options(maishuji-multi-texture PRIVATE
        -fno-exceptions -fno-rtti)

    add_executable(maishuji-pvr-tile-workload
        advanced_examples/09-pvr-tile-workload.cpp)
    target_link_libraries(maishuji-pvr-tile-workload PRIVATE maishuji)
    target_compile_options(maishuji-pvr-tile-workload PRIVATE
        -fno-exceptions -fno-rtti)

    add_executable(maishuji-frustum-culling
        advanced_examples/10-frustum-culling.cpp)
    target_link_libraries(maishuji-frustum-culling PRIVATE maishuji)
    target_compile_options(maishuji-frustum-culling PRIVATE
        -fno-exceptions -fno-rtti)

    add_executable(maishuji-controller-state examples/11-controller-state.cpp)
    add_executable(maishuji-controller-state-scripted examples/11-controller-state.cpp)
    target_compile_definitions(maishuji-controller-state-scripted PRIVATE
        MAISHUJI_INPUT_SCRIPTED=1)
    foreach(target maishuji-controller-state maishuji-controller-state-scripted)
        target_link_libraries(${target} PRIVATE maishuji)
        target_compile_options(${target} PRIVATE -fno-exceptions -fno-rtti)
    endforeach()

    add_executable(maishuji-controller-transitions examples/12-controller-transitions.cpp)
    add_executable(maishuji-controller-transitions-scripted examples/12-controller-transitions.cpp)
    target_compile_definitions(maishuji-controller-transitions-scripted PRIVATE
        MAISHUJI_INPUT_SCRIPTED=1)
    foreach(target maishuji-controller-transitions maishuji-controller-transitions-scripted)
        target_link_libraries(${target} PRIVATE maishuji)
        target_compile_options(${target} PRIVATE -fno-exceptions -fno-rtti)
    endforeach()

    add_executable(maishuji-analog-input examples/13-analog-input.cpp)
    add_executable(maishuji-analog-input-scripted examples/13-analog-input.cpp)
    target_compile_definitions(maishuji-analog-input-scripted PRIVATE MAISHUJI_INPUT_SCRIPTED=1)
    foreach(target maishuji-analog-input maishuji-analog-input-scripted)
        target_link_libraries(${target} PRIVATE maishuji)
        target_compile_options(${target} PRIVATE -fno-exceptions -fno-rtti)
    endforeach()

    add_executable(maishuji-controller-ports examples/14-controller-ports.cpp)
    add_executable(maishuji-controller-ports-scripted examples/14-controller-ports.cpp)
    target_compile_definitions(maishuji-controller-ports-scripted PRIVATE MAISHUJI_INPUT_SCRIPTED=1)
    foreach(target maishuji-controller-ports maishuji-controller-ports-scripted)
        target_link_libraries(${target} PRIVATE maishuji)
        target_compile_options(${target} PRIVATE -fno-exceptions -fno-rtti)
    endforeach()

    add_executable(maishuji-input-camera advanced_examples/12-input-driven-camera.cpp)
    add_executable(maishuji-input-camera-scripted advanced_examples/12-input-driven-camera.cpp)
    target_compile_definitions(maishuji-input-camera-scripted PRIVATE MAISHUJI_INPUT_SCRIPTED=1)
    foreach(target maishuji-input-camera maishuji-input-camera-scripted)
        target_link_libraries(${target} PRIVATE maishuji)
        target_compile_options(${target} PRIVATE -fno-exceptions -fno-rtti)
    endforeach()

    add_executable(maishuji-fixed-step examples/15-fixed-step.cpp)
    add_executable(maishuji-fixed-step-scripted examples/15-fixed-step.cpp)
    target_compile_definitions(maishuji-fixed-step-scripted PRIVATE MAISHUJI_TIME_SCRIPTED=1)
    foreach(target maishuji-fixed-step maishuji-fixed-step-scripted)
        target_link_libraries(${target} PRIVATE maishuji)
        target_compile_options(${target} PRIVATE -fno-exceptions -fno-rtti)
    endforeach()

    add_executable(maishuji-aica-sound examples/16-aica-sound.cpp)
    target_compile_options(maishuji-aica-sound PRIVATE -fno-exceptions -fno-rtti)

    add_executable(maishuji-streaming-audio
        advanced_examples/13-streaming-audio.cpp)
    add_executable(maishuji-streaming-audio-scripted
        advanced_examples/13-streaming-audio.cpp)
    target_compile_definitions(maishuji-streaming-audio-scripted PRIVATE
        MAISHUJI_AUDIO_SCRIPTED=1)
    foreach(target maishuji-streaming-audio maishuji-streaming-audio-scripted)
        target_link_libraries(${target} PRIVATE maishuji
            oggvorbisplay vorbis ogg)
        target_compile_options(${target} PRIVATE -fno-exceptions -fno-rtti)
    endforeach()
    kos_add_romdisk(maishuji-streaming-audio
        "${CMAKE_CURRENT_SOURCE_DIR}/advanced_examples/assets/audio"
        streaming_audio_live_romdisk)
    kos_add_romdisk(maishuji-streaming-audio-scripted
        "${CMAKE_CURRENT_SOURCE_DIR}/advanced_examples/assets/audio"
        streaming_audio_scripted_romdisk)

    add_executable(maishuji-sh4zam-compatibility
        advanced_examples/sh4zam-compatibility.cpp)
    add_executable(maishuji-sh4zam-transform-benchmark
        advanced_examples/sh4zam-transform-benchmark.cpp)
    add_executable(maishuji-sh4zam-transforms
        advanced_examples/14-sh4zam-transforms.cpp)
    add_executable(maishuji-sh4zam-pvr-benchmark
        advanced_examples/15-sh4zam-pvr-benchmark.cpp)
    foreach(target maishuji-sh4zam-compatibility maishuji-sh4zam-transform-benchmark
            maishuji-sh4zam-transforms maishuji-sh4zam-pvr-benchmark)
        target_link_libraries(${target} PRIVATE maishuji sh4zam)
        target_compile_options(${target} PRIVATE -fno-exceptions -fno-rtti)
    endforeach()

    add_executable(maishuji-dynamic-lighting
        advanced_examples/11-dynamic-lighting.cpp)
    foreach(target maishuji-dynamic-lighting)
        target_link_libraries(${target} PRIVATE maishuji)
        target_compile_options(${target} PRIVATE -fno-exceptions -fno-rtti)
        maishuji_use_car_assets(${target})
    endforeach()

    function(maishuji_enable_link_map target)
        target_link_options(${target} PRIVATE
            "-Wl,-Map=${CMAKE_CURRENT_BINARY_DIR}/${target}.map")
    endfunction()

    maishuji_enable_link_map(maishuji-pvr-smoke)
    maishuji_enable_link_map(maishuji-hello-pvr)
    maishuji_enable_link_map(maishuji-colored-primitives)
    maishuji_enable_link_map(maishuji-textured-quad)
    maishuji_enable_link_map(maishuji-pixel-sprites)
    maishuji_enable_link_map(maishuji-basic-3d)
    maishuji_enable_link_map(maishuji-fogged-3d)
    maishuji_enable_link_map(maishuji-pvr-lighting)
    maishuji_enable_link_map(maishuji-pvr-text)
    maishuji_enable_link_map(maishuji-particle-batch)
    maishuji_enable_link_map(maishuji-pvr-budget)
    maishuji_enable_link_map(maishuji-advanced-multilingual-text)
    maishuji_enable_link_map(maishuji-pvr-asset)
    maishuji_enable_link_map(maishuji-textured-3d)
    maishuji_enable_link_map(maishuji-heightmapped-terrain)
    maishuji_enable_link_map(maishuji-terrain-walk)
    maishuji_enable_link_map(maishuji-mipmap-texture)
    maishuji_enable_link_map(maishuji-model-loader)
    maishuji_enable_link_map(maishuji-human-model-loader)
    maishuji_enable_link_map(maishuji-multi-texture)
    maishuji_enable_link_map(maishuji-pvr-tile-workload)
    maishuji_enable_link_map(maishuji-frustum-culling)
    maishuji_enable_link_map(maishuji-sh4zam-compatibility)
    maishuji_enable_link_map(maishuji-sh4zam-transform-benchmark)
    maishuji_enable_link_map(maishuji-sh4zam-transforms)
    maishuji_enable_link_map(maishuji-sh4zam-pvr-benchmark)
    maishuji_enable_link_map(maishuji-dynamic-lighting)
    maishuji_enable_link_map(maishuji-controller-state)
    maishuji_enable_link_map(maishuji-controller-state-scripted)
    maishuji_enable_link_map(maishuji-controller-transitions)
    maishuji_enable_link_map(maishuji-controller-transitions-scripted)
    maishuji_enable_link_map(maishuji-analog-input)
    maishuji_enable_link_map(maishuji-analog-input-scripted)
    maishuji_enable_link_map(maishuji-controller-ports)
    maishuji_enable_link_map(maishuji-controller-ports-scripted)
    maishuji_enable_link_map(maishuji-input-camera)
    maishuji_enable_link_map(maishuji-input-camera-scripted)
    maishuji_enable_link_map(maishuji-fixed-step)
    maishuji_enable_link_map(maishuji-fixed-step-scripted)
    maishuji_enable_link_map(maishuji-aica-sound)
    maishuji_enable_link_map(maishuji-streaming-audio)
    maishuji_enable_link_map(maishuji-streaming-audio-scripted)
else()
    add_library(maishuji STATIC
        src/pvr.cpp
        src/input.cpp
        src/host/input_backend.cpp
        src/host/recording_backend.cpp
    )
    target_include_directories(maishuji
        PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include"
        PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src"
    )

    add_executable(maishuji-host-smoke examples/host_smoke.cpp)

    add_executable(maishuji-host-tests tests/host/lifecycle_tests.cpp)
    target_include_directories(maishuji-host-tests
        PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src/host"
    )
    target_link_libraries(maishuji-host-tests PRIVATE maishuji)

    add_executable(maishuji-input-tests tests/host/input_tests.cpp)
    target_include_directories(maishuji-input-tests PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/host")
    target_link_libraries(maishuji-input-tests PRIVATE maishuji)

    add_executable(maishuji-fixed-step-tests tests/host/fixed_step_tests.cpp)
    target_include_directories(maishuji-fixed-step-tests PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/examples")

    add_executable(maishuji-aica-tone-tests tests/host/aica_tone_tests.cpp)
    target_include_directories(maishuji-aica-tone-tests PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/examples")

    add_executable(maishuji-streaming-audio-state-tests
        tests/host/streaming_audio_state_tests.cpp)
    target_include_directories(maishuji-streaming-audio-state-tests PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/advanced_examples")

    add_executable(maishuji-dynamic-lighting-tests
        tests/host/dynamic_lighting_tests.cpp)
    target_link_libraries(maishuji-dynamic-lighting-tests PRIVATE maishuji)
    maishuji_use_car_assets(maishuji-dynamic-lighting-tests)

    add_executable(maishuji-sh4zam-transform-tests
        tests/host/sh4zam_transform_tests.cpp)
    target_include_directories(maishuji-sh4zam-transform-tests PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/advanced_examples")

    enable_testing()
    add_test(NAME lifecycle COMMAND maishuji-host-tests)
    add_test(NAME input COMMAND maishuji-input-tests)
    add_test(NAME fixed-step COMMAND maishuji-fixed-step-tests)
    add_test(NAME aica-tone COMMAND maishuji-aica-tone-tests)
    add_test(NAME streaming-audio-state COMMAND maishuji-streaming-audio-state-tests)
    add_test(NAME dynamic-lighting COMMAND maishuji-dynamic-lighting-tests)
    add_test(NAME sh4zam-transform COMMAND maishuji-sh4zam-transform-tests)
    add_test(NAME car-assets COMMAND "${Python3_EXECUTABLE}" -B -m unittest
        discover -s tests -p test_2cv_assets.py -v)
    add_test(NAME dynamic-lighting-frame-checker COMMAND "${Python3_EXECUTABLE}" -B
        -m unittest discover -s tests -p test_dynamic_lighting_frame.py -v)
    add_test(NAME controller-frame-checker COMMAND "${Python3_EXECUTABLE}" -B
        -m unittest discover -s tests -p test_controller_state_frame.py -v)
    add_test(NAME streaming-audio-asset COMMAND "${Python3_EXECUTABLE}" -B
        -m unittest discover -s tests -p test_streaming_audio_asset.py -v)
    set_tests_properties(car-assets dynamic-lighting-frame-checker
        controller-frame-checker streaming-audio-asset PROPERTIES
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
endif()
