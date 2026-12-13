# Fixed Function rendering in Godot 4.x

Fixed Function is a renderer for a subset of Godot's 2D and 3D features, with four driver backends.

| Feature             | Forward+ | Mobile | Compat. | D3D9 | GL1 | D3D7 | D3D3 |
| ------------------- | -------- | ------ | ------- | ---- | --- | ---- | ---- |
| GUI and sprites     | ✅       | ✅     | ✅      | ✅   | ✅  | ✅   | ✅   |
| Textured 3D         | ✅       | ✅     | ✅      | ✅   | ✅  | ✅   | ✅   |
| Skin and morph      | ✅       | ✅     | ✅      | ✅   | ✅  | ✅   | ✅   |
| CPU particles       | ✅       | ✅     | ✅      | ✅   | ✅  | ✅   | ✅   |
| GPU particles       | ✅       | ✅     | 🟡      | ❌   | ❌  | ❌   | ❌   |
| Font outlines       | ✅       | ✅     | ✅      | ✅   | ✅  | ✅   | ⚠️   |
| Subviewports        | ✅       | ✅     | ✅      | ✅   | 🧩  | ⚠️🧩 | ⚠️🧩 |
| Transparent targets | ✅       | ✅     | ✅      | 🧩   | 🧩  | ❌   | ❌   |
| Canvas shaders      | ✅       | ✅     | ✅      | 🟡   | 🟡  | 🟡   | 🟡   |
| Spatial shaders     | ✅       | ✅     | ✅      | 🟡   | 🟡  | 🟡   | 🟡   |
| Sky                 | ✅       | ✅     | ✅      | 🟡   | 🟡  | 🟡   | ⚠️   |
| Emission and AO     | ✅       | ✅     | ✅      | 🟡   | ⚠️  | ⚠️   | ⚠️   |
| 3D lights           | ✅       | ✅     | ✅      | ⚠️   | ⚠️  | ⚠️   | ⚠️   |
| Distance fog        | ✅       | ✅     | ✅      | ⚠️🧩 | ⚠️  | ⚠️🧩 | ❌   |
| Mipmaps             | ✅       | ✅     | ✅      | 🧩   | ✅  | 🧩   | ❌   |
| 3D shadows          | ✅       | ✅     | ✅      | 🟡🧩 | ❌  | ❌   | ❌   |
| Normal maps         | ✅       | ✅     | ✅      | 🧩   | ❌  | ❌   | ❌   |
| 2D lights           | ✅       | ✅     | ✅      | ❌   | ❌  | ❌   | ❌   |
| Triplanar maps      | ✅       | ✅     | ✅      | ❌   | ❌  | ❌   | ❌   |
| Baked lightmaps     | ✅       | ✅     | 🟡      | ❌   | ❌  | ❌   | ❌   |
| 3D MSAA             | ✅       | ✅     | 🟡      | ❌   | ❌  | ❌   | ❌   |
| Screen effects      | ✅       | 🟡     | 🟡      | ❌   | ❌  | ❌   | ❌   |
| HDR 2D              | ✅       | ✅     | ❌      | ❌   | ❌  | ❌   | ❌   |
| VoxelGI and SDFGI   | ✅       | ❌     | ❌      | ❌   | ❌  | ❌   | ❌   |

Legend:

- ✅ Supported
- 🟡 Subset
- ⚠️ Approximation
- 🧩 Extra capability required (such as an OpenGL extension)
- ❌ Unavailable

Compat. means Godot's Compatibility renderer. GL1 means desktop OpenGL 1.1. D3D3 means DirectX 3-era Direct3D in software. The table describes the Windows engine profile. Device limits and optional capabilities can vary. For more detail on the built-in rendering methods, see [Godot's renderer comparison](https://docs.godotengine.org/en/latest/tutorials/rendering/renderers.html).

## Choosing a driver

Select **Fixed Function** in the editor's rendering-method menu. Its driver setting, `rendering/fixed_function/driver`, defaults to `auto` (**Automatic**). Windows chooses and retries compiled APIs according to the [running OS](windows/README.md). From the command line, use `--rendering-method fixed_function --rendering-driver auto`, or explicitly select `d3d9`, `d3d7`, `opengl1`, or `d3d3_software`. D3D7 and D3D3 Software are x86_32 only. Fixed Function uses opaque native windows and main-thread rendering.

If the saved Fixed Function driver is unavailable, Godot uses an available Fixed Function driver for that run and preserves the project setting. For example, an x86_64 Windows build with D3D9 uses it for a project saved with D3D7. On Windows, a supported explicit choice that fails initialization falls back through the same automatic chain.

When sharing scripts across branches, use lowercase driver identifiers on Godot 4.x, such as `d3d9` and `opengl1`. Godot 3.x uses the case-sensitive video-driver names `D3D9` and `OpenGL1` with `--video-driver`.

Generally, prefer rendering drivers in this order, assuming your operating system and hardware supports them:

1. [D3D9](../d3d9/) offers optional Shader Model 3 per-pixel Lambert lighting, up to eight selected lights per draw, normal maps, texture AO and one hard directional shadow map. Other lighting draws use per-vertex Lambert.
2. [OpenGL1](../opengl1/) requires framebuffer objects for engine viewports. Native non-power-of-two textures are optional. Transparent viewports also need separate-alpha blending.
3. [D3D7](../d3d7/) uses per-vertex lighting. Its default window limit is 2048 client pixels per axis. The oversize setting controls scaling or a guarded runtime override.
4. [D3D3 Software](../d3d3_software/) is the software fallback. It uses one-bit glyph coverage, simplified sky fills and base-level textures. Texture uploads and viewport backing fit the device's limits.

D3D9 is the most capable. OpenGL1 is roughly equal to D3D7 in terms of its features and capabilities. D3D7 would be preferred if your system does not support OpenGL extensions such as framebuffer objects, and D3D7 would be preferred if your Godot project uses many sub-Viewports, but generally prefer OpenGL1 when D3D9 is not available.

## What the partial features mean

- **Canvas.** The canvas draws rectangles, nine-patches, clipped and weighted polygons, polylines, meshes, MultiMeshes and nested viewport textures. Parallax requests above 4,096 copies per item draw the original once. Unsupported blend modes fall back to ordinary alpha blending where available. Unsupported custom effects and GPU particle draws are skipped. Use `CPUParticles2D` or `CPUParticles3D` for CPU particles. `Polygon2D` keeps its fill with aliased edges when antialiasing is requested.
- **Text.** MSDF fills and outlines use cached coverage atlases. LCD glyphs and missing atlas pages are skipped individually.
- **Materials.** Fixed Function recognizes selected material and shader inputs such as albedo, UV transforms, opacity, emission and texture AO. Unsupported spatial shaders use recognizable albedo or a magenta diagnostic. Per-instance opacity uses alpha blending where available. Visibility ranges use hard transitions. Lighting uses Lambert diffuse. On D3D9, `rendering/quality/fixed_function/per_pixel_lighting`, `normal_mapping` and `directional_shadows` control the optional shader paths.
- **Native lighting.** Eligible per-vertex draws use approximate omni and spot falloff by default. Set `rendering/quality/fixed_function/native_lighting` to `1` for CPU local-light falloff with native directional and ambient lighting. D3D9 still prefers per-pixel lighting where supported.
- **Environment.** D3D9, D3D7 and OpenGL1 draw panoramas and approximate procedural skies. Sky ambient is a uniform color. Distance fog uses a linear camera-depth fade, including as an approximation for exponential fog. D3D fixed-function fog requires table fog. Fixed Function ignores debanding and 3D antialiasing requests.
- **Textures and viewports.** Upload copies adapt to size, power-of-two and square-only limits while preserving Godot's source images. Texture arrays, cubemaps and 3D textures are unavailable. D3D7, D3D9, and OpenGL1 can upload BC1–BC3 natively when the device supports it, with CPU decoding as fallback. Drawable textures display their static base color. Fixed Function renders 3D at the viewport's native size and skips compositor effects. Transparent viewport textures use premultiplied alpha. Frozen viewports redraw after device loss.
- **Geometry.** Eligible static meshes reuse native indexed buffers. CPU-lit triangle batches reuse transformed, shaded vertices within a draw. CPU skinning, morphs, repeated instances and software drawing can cost more than on the built-in renderers.
- **Editor.** The grid, axes and selection outlines use clipped line geometry with optional antialiasing. Shader-based grid fading is unavailable. Viewport GPU times and FPS are estimated from elapsed render-thread work.

## Operating System Compatibility

This table describes which rendering APIs are available with the given target platform, CPU architecture, and operating system.

| Platform   | Arch   | Operating System      | Forward+ | Mobile | Compat. | D3D9 | GL1 | D3D7 | D3D3 |
| ---------- | ------ | --------------------- | -------- | ------ | ------- | ---- | --- | ---- | ---- |
| `win_9x`   | x86_32 | Windows 95/98/ME+     | ❌       | ❌     | ❌      | ⚠️   | ✅  | ✅   | ✅   |
| `win_nt4`  | x86_32 | Windows NT 4+         | ❌       | ❌     | ❌      | ❌   | ✅  | ❌   | ✅   |
| `win_nt4`  | ppc32  | Windows NT 4 only     | ❌       | ❌     | ❌      | ❌   | ✅  | ❌   | ✅   |
| `win_nt4`  | mips   | Windows NT 4 only     | ❌       | ❌     | ❌      | ❌   | ✅  | ❌   | ✅   |
| `win_nt4`  | alpha  | Windows NT 4 only     | ❌       | ❌     | ❌      | ❌   | ✅  | ❌   | ✅   |
| `win_nt5`  | x86_32 | Windows 2000/XP+      | ❌       | ❌     | ✅      | ✅   | ✅  | ✅   | ✅   |
| `win_nt5`  | x86_64 | Windows XP x64+       | ❌       | ❌     | ✅      | ✅   | ✅  | ❌   | ❌   |
| `win_nt5`  | ia64   | Windows XP/Server     | ❌       | ❌     | ✅      | ✅   | ✅  | ❌   | ❌   |
| `win_nt6`  | x86_32 | Windows 7/8/8.1+      | ❌       | ❌     | ✅      | ✅   | ✅  | ✅   | ✅   |
| `win_nt6`  | x86_64 | Windows 7/8/8.1+      | ❌       | ❌     | ✅      | ✅   | ✅  | ❌   | ❌   |
| `win_nt6`  | arm32  | Windows RT 8/8.1/10   | ❌       | ❌     | ❌      | ✅   | ❌  | ❌   | ❌   |
| `win_nt6`  | arm64  | Windows 10/11+        | ✅       | ✅     | ✅      | ✅   | ✅  | ❌   | ❌   |
| `windows`  | arm64  | Windows 10/11+        | ✅       | ✅     | ✅      | ✅   | ✅  | ❌   | ❌   |
| `windows`  | x86_32 | Windows 10/11+        | ✅       | ✅     | ✅      | ✅   | ✅  | ✅   | ✅   |
| `windows`  | x86_64 | Windows 10/11+        | ✅       | ✅     | ✅      | ✅   | ✅  | ❌   | ❌   |
| `macos`    | Any    | Modern macOS          | ✅       | ✅     | ✅      | ❌   | ✅  | ❌   | ❌   |
| `linuxbsd` | Any    | Modern Linux/BSD      | ✅       | ✅     | ✅      | ❌   | ✅  | ❌   | ❌   |
| `android`  | Any    | Modern Android        | ✅       | ✅     | ✅      | ❌   | ❌  | ❌   | ❌   |
| `ios`      | Any    | Modern iOS            | ✅       | ✅     | ✅      | ❌   | ❌  | ❌   | ❌   |
| `web`      | Any    | Modern Web            | ❌       | ❌     | ✅      | ❌   | ❌  | ❌   | ❌   |

Legend:

- ✅ Supported
- ⚠️ Partial
- ❌ Unavailable

General notes:

- The plus sign means "and later versions".
- The OS needs to have appropriate drivers.
- The Godot build needs the APIs are compiled in, for example with `d3d9=yes`.
- D3D7 and D3D3 Software are only available in x86_32 applications, but can still run on modern Windows.
- Windows 95 does not support D3D9. Windows 98/ME require installation, and even then, do not support the latest D3D9 patch release.

## License

The entire contents of this `fixed_function` folder is released into the public domain, licensed under The Unlicense.

Usage of this `fixed_function` code also requires agreeing to Godot's MIT License and Godot's other third-party licenses.
