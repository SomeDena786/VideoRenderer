#include "stdafx.h"
#include "NvInfoFrame.h"
#include <cstdint>
#include <mutex>
#include <nvapi.h>

#pragma comment(lib, "nvapi64.lib")

namespace {
	std::once_flag g_initFlag;
	bool g_nvOk = false;

	void EnsureInit()
	{
		std::call_once(g_initFlag, [] { g_nvOk = (NvAPI_Initialize() == NVAPI_OK); });
	}

	bool ResolveDisplayId(const wchar_t* szDevice, NvU32& displayId)
	{
		if (!szDevice || !szDevice[0]) {
			return false;
		}
		// NvAPI_DISP_GetDisplayIdByDisplayName takes an ANSI GDI name (\\.\DISPLAYx).
		char name[64] = {};
		if (WideCharToMultiByte(CP_ACP, 0, szDevice, -1, name, sizeof(name), nullptr, nullptr) == 0) {
			return false;
		}
		return NvAPI_DISP_GetDisplayIdByDisplayName(name, &displayId) == NVAPI_OK;
	}

	// Write an AVI InfoFrame SetOverride whose 'video' dword0 carries the wanted
	// colorimetry while every other field is left at its "auto" sentinel.
	//
	// dw0 layout (matches the HDMI AVI InfoFrame field packing used by NVAPI):
	//   [7:0] vic  [12:8] pixelRepeat  [15:13] colorSpace
	//   [18:16] colorimetry  [22:19] extendedColorimetry
	//   [25:23] rgbQuant  [28:26] yccQuant  [30:29] itContent
	//
	// The two dw0 constants below are taken from a verified working capture:
	//   BT.2020 (0x7FB3FFFF): colorimetry=Extended(3), extColorimetry=BT.2020 RGB/YCbCr(6),
	//                         everything else = auto.
	//   sRGB    (0x7FFFFFFF): every field = auto  =>  driver default (No Data => sRGB).
	bool ApplyDw0(const wchar_t* szDevice, uint32_t dw0)
	{
		EnsureInit();
		if (!g_nvOk) {
			return false;
		}
		NvU32 displayId = 0;
		if (!ResolveDisplayId(szDevice, displayId)) {
			return false;
		}

		NV_INFOFRAME_DATA data = {};
		data.version = NV_INFOFRAME_DATA_VER;

		// NV_INFOFRAME_DATA byte layout (verified against nvapi.h):
		//   [0..3] version  [4..5] size  [6] cmd  [7] type  [8..] infoframe.video
		// We poke cmd/type/video as raw bytes so this code is independent of the
		// exact NV_INFOFRAME_* enum names across NVAPI SDK revisions.
		BYTE* p = reinterpret_cast<BYTE*>(&data);
		*reinterpret_cast<uint16_t*>(p + 4) = static_cast<uint16_t>(sizeof(NV_INFOFRAME_DATA));
		p[6] = 5; // NV_INFOFRAME_CMD_SET_OVERRIDE
		p[7] = 2; // NV_INFOFRAME_TYPE_AVI
		*reinterpret_cast<uint32_t*>(p + 8) = dw0;
		for (size_t i = 12; i < sizeof(NV_INFOFRAME_DATA); ++i) {
			p[i] = 0xFF; // remaining 'video' words -> auto
		}

		return NvAPI_Disp_InfoFrameControl(displayId, &data) == NVAPI_OK;
	}
}

bool NvInfoFrame_SetBT2020(const wchar_t* szDevice)
{
	return ApplyDw0(szDevice, 0x7FB3FFFFu);
}

bool NvInfoFrame_SetSRGB(const wchar_t* szDevice)
{
	return ApplyDw0(szDevice, 0x7FFFFFFFu);
}
