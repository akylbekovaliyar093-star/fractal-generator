# Fractal Generator+

A native Windows desktop application for exploring a catalogue of 101 fractal presets.

## First prototype (0.1.0)
- Native Win32 interface; no runtime installation required.
- 101 selectable presets.
- Adjustable iteration count before generation.
- Mouse-wheel zoom and reset.
- Russian and English language selector.
- Windows 8 target baseline (Windows 10/11 supported).

## Build
Open with Visual Studio 2022 or run:
```powershell
cmake -S . -B build
cmake --build build --config Release
```

## Roadmap
- Arbitrary-precision deep zoom.
- Full parameter editor and generation conditions.
- Dedicated 3D ray-marched fractal renderer and OBJ export.
- Distinct mathematical algorithms for the complete catalogue.

A fractal dimension above 2.50 does not by itself define a unique 3D object. The 3D renderer will use a suitable volumetric representation for presets that support it.