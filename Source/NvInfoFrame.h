#pragma once

// HDMI AVI InfoFrame colorimetry override via NVIDIA NVAPI.
//
// Forces (or clears) the BT.2020 colorimetry signalled in the HDMI AVI
// InfoFrame for the display identified by a GDI device name such as
// L"\\\\.\\DISPLAY2" (as returned in MONITORINFOEXW::szDevice).
//
// This makes a TV whose colour space is set to "Auto" switch to its BT.2020
// picture mode so that BT.2020 SDR video is rendered with the correct gamut,
// without enabling HDR. It only changes signalling/metadata, not pixels.
//
// All functions are NVIDIA + HDMI only; they return false on any other GPU,
// non-HDMI output, or NVAPI failure. Safe to call repeatedly and from the
// renderer thread.

// Set colorimetry = Extended / extendedColorimetry = BT.2020 (RGB/YCbCr).
bool NvInfoFrame_SetBT2020(const wchar_t* szDevice);

// Restore the default (all InfoFrame fields back to "auto" => sRGB/No-Data).
bool NvInfoFrame_SetSRGB(const wchar_t* szDevice);
