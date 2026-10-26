# SH4ZAM transform and PVR benchmark lessons

This guide documents advanced examples 14 and 15. They study how the SH4ZAM
kos-port can accelerate SH-4-side transform work before vertices reach the
Dreamcast PowerVR (PVR) pipeline.

The lessons are reference material, not a game engine and not a claim that
SH4ZAM is universally faster. All measurements in this document were collected
in Flycast. They are emulator diagnostics until the same protocol has been run
on a physical Dreamcast.

## What SH4ZAM is

SH4ZAM is an SH-4 mathematics and linear-algebra library. The pinned project
image provides SH4ZAM 0.8.0 through the `sh4zam` kos-port, including vector,
matrix, quaternion, trigonometric, memory, and XMTRX/FTRV-related APIs.

It can replace neither KOS nor the PVR, and it is not an AICA audio library. In
these lessons it replaces only a CPU-side transform path. The PVR still receives
ordinary polygon headers and vertex packets after the CPU transform has run.

The project links the installed port; it does not copy SH4ZAM implementation
code. The upstream project is MIT-licensed. See the upstream [SH4ZAM
repository](https://github.com/gyrovorbis/sh4zam) and the pinned [kos-ports
revision](https://github.com/KallistiOS/kos-ports/tree/3f5aa6587e79f2e6263da4581651d5ec6ea75a69/sh4zam).

## Pinned environment

The evidence in this guide uses:

- KOS commit `63702a858c17c915b564b378407b1576c78668ec`;
- KOS 2.3.0 snapshot;
- kos-ports commit `3f5aa6587e79f2e6263da4581651d5ec6ea75a69`;
- SH4ZAM headers and library version 0.8.0;
- compiler GCC 16.2.0;
- ABI `-m4-single`;
- image digest `maishuji/dc-kos-image@sha256:f89d754629d003f842f8e3a37e5082669542ef965123380a5541157138064f3c`.

Check the image before interpreting a result:

```sh
make check-toolchain
```

A different KOS, kos-ports, compiler, SH4ZAM version, build mode, emulator
configuration, or clock source produces a different experiment.

## Advanced example 14: equivalent PVR paths

Source: [`advanced_examples/14-sh4zam-transforms.cpp`](../advanced_examples/14-sh4zam-transforms.cpp).

The scene shows two low-poly groups:

- the left group uses a readable scalar baseline transform;
- the right group uses SH4ZAM `XMTRX`/`FTRV` operations;
- both paths use the same source geometry, matrix convention, output format,
  PVR list, and submission functions;
- a quantized geometry checksum must match before the guest emits its success
  marker;
- the BIOS font label identifies the two paths on the rendered frame.

Build and validate it with the pinned container and Flycast:

```sh
make in-container TARGET=dreamcast-sh4zam-transforms-cdi \
  DC_BUILD_DIR=build-dreamcast-sh4zam-release DC_BUILD_TYPE=Release
make flycast-sh4zam-transforms DC_BUILD_DIR=build-dreamcast-sh4zam-release
```

The frame checker proves that both colored groups and the explanatory label are
visible. It does not prove SH-4 cycle counts or real-console performance.

## Advanced example 15: separated PVR benchmark

Source: [`advanced_examples/15-sh4zam-pvr-benchmark.cpp`](../advanced_examples/15-sh4zam-pvr-benchmark.cpp).

This example reuses the M2 transform workload and adds direct PVR phase
boundaries. Each raw line reports:

| Field | Meaning |
| --- | --- |
| `transform_us` | CPU transformation of 256 vertices |
| `ready_us` | Time spent in `pvr_wait_ready()` before a scene |
| `submit_us` | Polygon header/vertex submission through `pvr_scene_finish()` |
| `render_wait_us` | Time spent in `pvr_wait_render_done()` |
| `checksum` | Consumed output checksum used to reject divergent paths |

The benchmark alternates baseline and SH4ZAM order across three rounds. It uses
256 vertices and emits a dark PVR workload so the generic lifecycle checker can
validate a stable frame without turning the benchmark into a visual lesson.

Build and run it in Flycast:

```sh
make in-container TARGET=dreamcast-sh4zam-pvr-benchmark-cdi \
  DC_BUILD_DIR=build-dreamcast-sh4zam-release DC_BUILD_TYPE=Release
make flycast-sh4zam-pvr-benchmark DC_BUILD_DIR=build-dreamcast-sh4zam-release
```

The runtime marker is:

```text
maishuji: SH4ZAM PVR benchmark passed (transform/ready/submit/render-wait separated; 3 rounds; Flycast diagnostic only; no hardware claim)
```

The Flycast harness prints the selected raw runtime lines before removing its
temporary log. Keep those lines with any experiment report.

## Observed Flycast evidence

The validated Release run produced the same checksum, `d2cbc365`, for every
baseline and SH4ZAM round. The transform samples were:

| Path | Raw range for `transform_us` |
| --- | ---: |
| Baseline | 63–64 µs |
| SH4ZAM | 19–20 µs |

Submission samples were approximately 151–157 µs for both paths. The
`ready_us` and `render_wait_us` values varied substantially between rounds,
which is expected diagnostic behavior for an emulator and its host scheduling.
Those values must not be used as Dreamcast hardware timings.

This evidence establishes that the workload is reproducible in the pinned
Flycast setup and that the transform outputs agree. It does **not** establish a
universal speedup. A performance statement must include the exact workload,
versions, compiler flags, build mode, clock source, platform, and raw samples.

## Reading the SH-4 boundary

`XMTRX` is the SH-4's active matrix state used by `FTRV` vector transforms. It is
processor state, not an ordinary C++ matrix object. A transform lesson must make
ownership and clobbering visible: load the matrix deliberately, transform the
intended batch, and avoid assuming that unrelated math calls preserve the active
matrix.

The first lessons intentionally keep several concerns out of the comparison:

- no DMA or direct-rendering optimization;
- no cache-layout experiment;
- no clipping change;
- no reciprocal or projection shortcut;
- no PVR submission change between baseline and SH4ZAM paths.

Keeping those costs separate makes the result easier to explain and prevents an
uncontrolled optimization bundle from being presented as a SH4ZAM result.

## Evidence levels and remaining work

| Evidence | Current status |
| --- | --- |
| Portable matrix conventions and deterministic fixtures | M3 complete; host tests pass |
| SH4ZAM compile/link/version agreement | M1 complete; Debug/Release and Flycast pass |
| CPU transform comparison | M2 complete; Flycast diagnostic rounds pass |
| Equivalent PVR scene | M4 complete; Flycast frame checker passes |
| Separated transform/PVR phase benchmark | M5 complete; Flycast diagnostic rounds pass |
| User-facing guide and navigation | M6 in progress |
| Physical Dreamcast timing and serial evidence | M7 not started |

M6 still needs the final release/documentation review. M7 requires a real
Dreamcast, a known loader/debug path, and a separate record of the console setup.
Neither milestone may be inferred from Flycast.
