# Dreamcast glossary

IgnoreTexA(pvr):
	Means "Ignore Texture Alpha" and forces sampled texture alpha to opaque when set; KOS exposes this inverted flag as txr.alpha.

PT_ALPHA_REF(pvr):
	Means "Punch-Through Alpha Reference" and defines the global alpha threshold below which punch-through texels are discarded.

DMA(pvr):
	Means "Direct Memory Access" and moves data without a CPU copy for every word.

PVR(rendering):
	Means "PowerVR" and represents the Dreamcast's PowerVR2 hardware and its tile-based polygon pipeline.

Tile-coverage(pvr):
	Counts the screen tiles touched by a submitted polygon's conservative bounds.

Overdraw(pvr):
	Represents repeated fragment work caused by multiple visible polygons covering the same pixels.

KOS(platform):
	Means "KallistiOS" and provides the public operating-system APIs, startup code, and device drivers used by the project.

TA(pvr):
	Means "Tile Accelerator" and receives submitted polygon data and builds the tile lists consumed by the PVR renderer.

VRAM(pvr):
	Means "Video RAM" and stores texture data and PVR-managed rendering buffers in the Dreamcast's video memory.

OPB(pvr):
	Means "Object Pointer Buffer" and stores per-tile references to opaque, punch-through, and translucent polygon data.

G2(bus):
	Connects the SH-4 system bus to Dreamcast peripherals such as the PVR and AICA.

AICA(audio):
	Executes the Dreamcast sound program and plays samples from its dedicated sound memory.

Fixed-step(timing):
	Advances simulation in constant-duration updates independently of variable rendering intervals.

Catch-up(timing):
	Runs bounded fixed updates after elapsed time accumulates, discarding and counting excess whole steps.

PCM(audio):
	Stores sampled audio values that an AICA sound effect can play after loading.

Vorbis(audio):
	Compresses audio inside an Ogg container for SH-4 decoding before PCM playback.

Audio-streaming(audio):
	Feeds decoded PCM blocks over time instead of loading the complete waveform as one sound effect.

Underrun(audio):
	Occurs when decoded PCM does not reach the playback buffer before the AICA needs it.

VMU(maple):
	Attaches a memory card, monochrome LCD and other features to a Dreamcast controller subslot.

SH-4(cpu):
	Means "SuperH-4" and executes the game and rendering code on the Dreamcast's 32-bit RISC processor.

RenderList(api):
	Represents one active PVR polygon list within a frame and its submission lifetime.

Frame(api):
	Owns one scene submission interval and coordinates its render-list lifetimes.

ROMDISK(asset):
	Means "ROM disk" and embeds application data into the executable image for predictable Dreamcast access.

Maple(input):
	Connects Dreamcast controller ports and other peripherals to the console through the Maple bus.

Cooked-controller-state(input):
	Represents KOS-decoded, pressed-high buttons and signed stick values copied from cached Maple status.

Button-edge(input):
	Marks a pressed or released transition between consecutive valid controller samples without implying a new Maple packet.

Radial-dead-zone(input):
	Suppresses stick movement near center and rescales the remaining vector radius without changing its direction.

Flycast(emulator):
	Emulates Dreamcast hardware for development checks when a physical console is unavailable.

CDI(disc-image):
	Means "DiscJuggler CD image" and packages a bootable Dreamcast program and its assets into an image accepted by emulators or optical-disc tools.

Gouraud(pvr):
	Interpolates vertex colors across a polygon so the PVR shades each pixel from the submitted vertices.

Culling(pvr):
	Rejects polygons based on their winding before the PVR rasterizes them.

View-frustum-culling(cpu):
	Rejects an object's submission when its conservative bound lies fully outside the camera's visible volume.

Bounding-sphere(cpu):
	Encloses an object's geometry with a center and radius for a conservative visibility test.

Depth-compare(pvr):
	Selects the depth comparison that decides whether a polygon passes.

Depth-write(pvr):
	Controls whether a passing polygon updates the PVR depth buffer.

Fog(api):
	Blends mesh vertex colors toward a configured color by camera-space depth.

Camera-space-depth(math):
	Measures positive distance along the camera view direction after the view transform.

Triangle-strip(pvr):
	Reuses each pair of recent vertices so a sequence of vertices describes connected triangles.

Polygon-header(pvr):
	Describes the PVR list and rendering state that precede a primitive's vertex packets.

SH4ZAM(math):
	Provides SH-4-optimized scalar, vector, matrix, and XMTRX/FTRV operations through the pinned kos-port.

XMTRX(sh4):
	Holds the SH-4 active 4x4 matrix state used by FTRV vector transformations.

FTRV(sh4):
	Transforms a vector by the matrix currently loaded in the SH-4 XMTRX state.

pvr_wait_ready(pvr):
	Waits until the PVR can accept the next scene before submission begins.

pvr_wait_render_done(pvr):
	Waits until the PVR has completed rendering the submitted scene.


ARGB4444(texture):
	Means four-bit "Alpha, Red, Green, Blue" channels and stores them in one 16-bit PVR texel.

Twiddling(pvr):
	Reorders texture addresses for PVR locality; the supported texture path uses non-twiddled row-major data.

PVRT(pvr):
	Means "PowerVR Texture" and stores a PowerVR texture container header and its encoded texel payload.

Morton-order(pvr):
	Maps two-dimensional texture coordinates into the interleaved address order used by a twiddled texture.

Pixel-snapping(api):
	Rounds a coordinate to the nearest logical pixel before pixel-art scaling or submission.

Logical-grid(api):
	Maps a smaller design resolution to a fixed output resolution while preserving integer pixel blocks.

UV-coordinate(texture):
	Uses the U and V texture-coordinate axes to select a normalized position inside a texture for a submitted vertex.

Sprite-region(api):
	Defines the texture-space rectangle used to derive normalized UVs for a textured quad.

Texture-atlas(texture):
	Packs multiple sprite images into one texture allocation for shared sampling state.

Subpixel-motion(api):
	Preserves fractional output coordinates instead of snapping to the logical pixel grid.

NDC(math):
	Means "Normalized Device Coordinates" and represents coordinates after perspective division and before viewport mapping.

View-matrix(math):
	Converts world-space positions into coordinates relative to a camera.

Projection-matrix(math):
	Maps camera-space positions into clip space for perspective projection.

Clip-space(math):
	Represents homogeneous coordinates before perspective division and viewport mapping.

Viewport(api):
	Defines the output rectangle used to map normalized device coordinates to screen positions.

Mesh(api):
	Describes span-backed indexed vertices that become submitted PVR triangles.

Textured-mesh(api):
	Represents an indexed mesh whose vertices carry UV coordinates for textured PVR triangles.

Heightmap(api):
	Stores scalar elevation samples that become terrain vertex heights.

Height-sampling(api):
	Interpolates terrain elevation at a world-space position.

Maple-controller(kos):
	Supplies Dreamcast controller buttons and joystick state through the Maple bus.

Mipmap(texture):
	Stores reduced-resolution texture levels selected for distant sampling.

Texture-filter(pvr):
	Selects nearest or bilinear sampling for a submitted textured polygon.

UV-tiling(texture):
	Repeats normalized U and V texture coordinates across a mesh surface.

OARGB(pvr):
	Means "Offset Alpha, Red, Green, Blue" and stores the packed per-vertex offset color used by the PVR polygon packet.

Offset-color(pvr):
	Represents an additive per-vertex color used by PVR polygon shading.

Specular-lighting(pvr):
	Enables PVR offset-color processing without defining a general light model.

BFont(kos):
	Means "BIOS font" and provides the Dreamcast BIOS bitmap-font rasterization functions used to build text pixels.

Text-texture(pvr):
	Stores rasterized glyph pixels in PVR texture memory so text can be submitted as a textured quad.

Particle-batch(api):
	Groups CPU-defined particle quads into one render-list submission interval while keeping each PVR primitive explicit.

Packet-budget(pvr):
	Counts polygon headers, vertex packets, and primitive calls in a source-derived submission workload.

Vertex-buffer(pvr):
	Stores submitted PVR headers and vertices before the renderer consumes them; its high-water use is not inferred from packet counts alone.

Glyph-atlas(texture):
	Packs pre-rasterized character images into one texture so text can reuse one PVR allocation.

UTF-8(api):
	Means "Unicode Transformation Format—8-bit" and encodes Unicode code points as variable-length bytes that a text path must decode before glyph lookup.

OBJ(asset):
	Means "Object" in the Wavefront OBJ format and stores human-readable vertex, UV, and face records used as authoring input for the offline model converter.

DCM1(asset):
	Means "Dreamcast Compact Mesh version 1" and stores the versioned compact vertex-and-index blob decoded by the model-loader lesson.

Q8.8(asset):
	Represents a signed fixed-point model coordinate with eight integer and eight fractional bits.

Q0.16(asset):
	Represents a normalized unsigned fixed-point UV coordinate with sixteen fractional bits.

Model-loader(api):
	Loads a validated compact mesh asset into fixed arrays before submitting it through PVR.

UV-seam(mesh):
	Duplicates a position when adjacent faces need different texture coordinates.

glTF(asset):
	Means "GL Transmission Format" and describes scenes, buffers, materials, and resources in a richer interchange format that this lesson converts offline.

Flat-shading(mesh):
	Assigns one lighting intensity to every corner of a triangle so its facet remains visibly distinct.

Lambert-lighting(cpu):
	Scales diffuse surface color by the nonnegative dot product of the surface normal and direction toward a light before PVR submission.

Point-light(cpu):
	Defines a finite light position used by the SH-4 to compute surface illumination and shadow rays.

Planar-shadow(cpu):
	Projects caster geometry along light rays onto a flat receiver before submitting the resulting PVR triangles.

Shadow-bias(rendering):
	Separates projected shadow geometry slightly from its receiver to reduce coplanar depth conflicts.
