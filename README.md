# Electric Guitar Simulator

An interactive electric guitar simulator inspired by the Les Paul, written in C++ and OpenGL. You can play chords and solo lines, strum the strings with the mouse, turn the volume and tone knobs, flip the pickup selector and shape the sound through a simulated amplifier. All of the sound is synthesized in real time.

> 🎥 **Demo:** *(add a GIF or video here)*

<!--
Example, once you have recordings:
| 2D procedural | 2D textured |
|---|---|
| ![procedural](docs/procedural.gif) | ![textured](docs/textured.gif) |
-->

## Features

### Real-time audio
- **Polyphonic synthesis:** 6 string voices at 44.1 kHz, rendered on a dedicated audio thread and streamed through buffered WinMM output.
- **Pickup modeling:** the neck and bridge pickups each have their own harmonic character, with a low-pass *tone* filter and a *volume* control per pickup, plus a 3-position pickup selector.
- **Amplifier stage:** gain, tanh-based overdrive/distortion, a 3-band EQ (bass / mid / treble) and master volume.

### Rendering
- **OpenGL 3.3 core** with custom GLSL shaders.
- **True-scale layout:** frets, strings and controls are positioned in real inches, so everything you click lines up with the instrument.
- **Animated strings:** each string vibrates with a damped oscillation after it's plucked. String thickness adapts to the zoom level, and the wound strings show their windings.
- **View controls:** zoom, pan, tilt, mirror (left-handed view) and a wireframe mode.

### Playing
- Major and minor chords for A–G, a solo mode, strumming by dragging the mouse across the strings, and knob and switch controls driven by mouse drags.

## Two renderers

This repository has two versions of the same instrument:

| Folder | Approach |
|---|---|
| [`2d-procedural/`](2d-procedural) | The whole guitar is built from **geometry (triangles)**. Its materials (wood grain, carved-top bevel, lighting and reflections) are computed **procedurally in the fragment shader** using value noise / fBm, procedural normals and environment shading. No artwork is used. |
| [`2d-textured/`](2d-textured) | The body is drawn as **one textured quad**. The moving parts (strings, knob pointers, pickup switch, fret markers) are still drawn as geometry, so they line up exactly with the texture. |

Both versions share the same audio engine, amplifier panel and controls.

**Coming next:** a 3D version.

## Controls

| Input | Action |
|---|---|
| `TAB` | Switch between chord and solo mode |
| Hold `A` `B`/`H` `C` `D` `E` `F` `G` | Major chord |
| `Shift` + letter | Minor chord |
| Left click / drag across strings | Strum |
| `SPACE` | Strum all strings |
| Circular drag on a knob | Volume / Tone |
| Drag the switch | Pickup selector (neck / both / bridge) |
| Mouse wheel | Zoom |
| Right-drag | Pan |
| `Q` / `T` | Tilt |
| `M` | Mirror view |
| `W` | Wireframe (show triangles) |
| `R` | Reset view |
| `ESC` | Quit |

## Building and running

Requirements: **Windows**, **Visual Studio 2022** with the *Desktop development with C++* workload.

1. Open `ElectricGuitar2D.sln` in either `2d-procedural/` or `2d-textured/`.
2. Right-click the project and choose **Restore NuGet Packages**. This pulls in GLFW 3.4.0 and GLEW 2.2.0.
3. Select **Debug | x64** and press **F5**.

The working directory has to be the project folder (it is by default), because shaders and textures are loaded with relative paths.

## Project structure

```
2d-*/ElectricGuitar2D/
├── Main.cpp          # window, input handling, main loop
├── Audio/            # real-time synthesis, pickups, amp DSP (WinMM)
├── Amplifier/        # amplifier panel UI
├── Guitar/           # guitar parts, layout in inches, controls
├── Strings/          # string geometry and vibration
├── Rendering/        # renderer, draw list, view transform
├── Shaders/          # GLSL vertex and fragment shaders
├── Utils/            # geometry helpers, shader loading
└── Textures/         # textures (textured version)
```

## Tech stack

C++17 · OpenGL 3.3 · GLSL · GLFW · GLEW · stb_image · WinMM

## Author

**Luka Prlinčević** · [GitHub](https://github.com/Prle04)
