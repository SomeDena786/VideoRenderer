# BT.2020 fullscreen InfoFrame — fork notes

This fork of [MPC Video Renderer](https://github.com/Aleksoid1978/VideoRenderer)
adds an opt-in feature: while a **BT.2020** source is played **fullscreen**, the
renderer overrides the HDMI **AVI InfoFrame colorimetry** to BT.2020 (via NVIDIA
NVAPI) so a TV whose colour space is set to **Auto** switches to its BT.2020
picture mode — **without HDR**. It is restored to sRGB when leaving fullscreen,
stopping, or closing.

Only signalling/metadata is changed (no pixel conversion). NVIDIA + HDMI only.

## What changed

| File | Change |
|------|--------|
| `Source/NvInfoFrame.{h,cpp}` | **New.** NVAPI AVI-InfoFrame BT.2020/sRGB override by GDI device name. |
| `Source/DX11VideoProcessor.{h,cpp}` | `HandleBT2020Toggle()` called at end of `InitSwapChain()`; restore in dtor + on setting change. |
| `Source/IVideoRenderer.h`, `VideoProcessor.h` | New setting `iBT2020Fullscreen`. |
| `Source/VideoRenderer.cpp` | Registry load/save of `BT2020Fullscreen`. |
| `Source/PropPage.cpp`, `resource.h`, `MpcVideoRenderer.rc` | New checkbox **"BT.2020 colorimetry in fullscreen"** (IDC_CHECK20). |
| `Source/MpcVideoRenderer.vcxproj` | Compiles `NvInfoFrame.cpp`; adds NVAPI include/lib dirs. |

## Prerequisites to build

1. **Visual Studio 2022** (same toolset as upstream) and the upstream build deps.
2. **Submodules** (BaseClasses, minhook):
   ```
   git submodule update --init --recursive
   ```
   or run `update_submodules.cmd`.
3. **NVIDIA NVAPI SDK** — clone NVIDIA's official open-source SDK straight into
   `external/nvapi/` (no developer login / EULA needed):
   ```
   git clone --depth 1 https://github.com/NVIDIA/nvapi external/nvapi
   ```
   It provides `external/nvapi/nvapi.h` and `external/nvapi/amd64/nvapi64.lib`,
   exactly what the project expects (`NvApiDir = external/nvapi/`). Override with
   the `NvApiDir` MSBuild property/env var to use an SDK elsewhere.

Then build `MpcVideoRenderer.sln` (x64) or run `build_mpcvr.cmd`.

### Build-compatibility fixes already in this fork

Verified to build clean on VS 18 (toolset v180) → `_bin/Filter_x64/MpcVideoRenderer64.ax`.

- **`Shaders/Shaders.vcxproj`** — shader `PostBuildEvent` now calls
  `"$(ProjectDir)compile_shaders.cmd"` (full path); newer VS runs the post-build
  step from a different working directory, so the bare name failed with `9009`.
- **`Source/MpcVideoRenderer.vcxproj`** — `UseOfMfc` `Static` → `false`. The code
  uses no MFC (only ATL + Win32 + the DirectShow base classes), so this removes the
  need for the VS "C++ MFC" component. Revert to `Static` for upstream parity if you
  have MFC installed.

> The default upstream build is x64. `NvInfoFrame.cpp` links `nvapi64.lib`; for a
> Win32 build, link `nvapi.lib` from the SDK's `x86/` folder instead.

## Enabling the feature

- In the renderer's **Properties** page, tick **"BT.2020 colorimetry in
  fullscreen"** (HDR group / fullscreen area), **or**
- set the registry DWORD
  `HKCU\Software\MPC-BE Filters\MPC Video Renderer\BT2020Fullscreen = 1`.

Set your **TV's colour-space mode to Auto** so it follows the InfoFrame.

## Caveats / notes

- **NVIDIA + HDMI only.** On other GPUs/outputs the calls fail silently and the
  feature is a no-op.
- **Exclusive fullscreen ordering.** The override is applied at the end of
  `InitSwapChain()` (after the fullscreen swap-chain exists). If a particular
  driver/mode-set clobbers it, the override may need to be re-applied after the
  DXGI mode-set settles — test on your setup.
- The HDR passthrough path already drives BT.2020 to the display, so this feature
  intentionally **skips** when HDR passthrough is active for an HDR source.
- The new checkbox position in the resource may want nudging in the VS resource
  editor; the control and its wiring are functional regardless.

## Implementation pointers (for review)

- Source BT.2020 detection: `m_srcExFmt.VideoPrimaries == MFVideoPrimaries_BT2020`.
- Target display: `MONITORINFOEXW::szDevice` → `NvAPI_DISP_GetDisplayIdByDisplayName`.
- InfoFrame write: `NvAPI_Disp_InfoFrameControl` SetOverride; BT.2020 = `colorimetry`
  Extended(3) + `extendedColorimetry` BT.2020 RGB/YCbCr(6), all other fields auto;
  sRGB = all fields auto (driver default / No-Data).
