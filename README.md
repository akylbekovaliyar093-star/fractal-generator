# Fractal Generator+

Native Windows desktop fractal explorer and 3D fractal mesh generator.

## Release 0.2.5
- Native Win32 application for Windows 8, 10 and 11.
- Catalogue of 101 fractal presets with Russian and English names and search.
- Camera-based 2D zoom and panning; Sierpinski triangle and carpet now use view coordinates.
- Dedicated volumetric renderer for the 3D Mandelbulb, Mandelbox, Menger sponge, Sierpinski, Apollonian and quaternion-Julia family.
- Rotate 3D previews by dragging and zoom with the mouse wheel.
- Export generated 3D surfaces as Wavefront OBJ meshes.
- Separate iterative formulas for multiple complex-plane fractal families and custom renderers for geometric/IFS presets.
- Adjustable iteration count and language selector.

## Build
Open with Visual Studio 2022 or run:
```powershell
cmake -S . -B build
cmake --build build --config Release
```

## Notes
The 101 catalogue entries are presets, not 101 wholly unrelated mathematical discoveries; some are parameter or power variants. Extreme deep zoom still uses double precision and is limited by floating-point accuracy. OBJ export uses a voxel surface approximation, so the exported mesh resolution is finite and can be increased in a later release.

The Windows executable is currently unsigned. Adding author metadata does not remove Microsoft SmartScreen warnings; a trusted code-signing certificate and signed releases are required for publisher verification.
