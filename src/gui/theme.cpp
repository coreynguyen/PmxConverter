#include "theme.h"

#include <dwmapi.h>
#include <uxtheme.h>

namespace theme {

using gfx::rgb;

const Palette& light() {
	static const Palette p = {
		false,
		rgb(0xF3F3F3), rgb(0xFFFFFF), rgb(0xE5E5E5), rgb(0xF9F9F9), rgb(0xF0F0F0),
		rgb(0x1A1A1A), rgb(0x5C5C5C), rgb(0x8A8A8A), rgb(0xA0A0A0),
		rgb(0xFFFFFF), rgb(0xD0D0D0), rgb(0x005FB8),
		rgb(0x005FB8), rgb(0x196EBF), rgb(0x3183CA), rgb(0xFFFFFF),
		rgb(0x0F7B0F), rgb(0xC42B1C), rgb(0x9D5D00),
		gfx::argb(0x1F, 0x005FB8), rgb(0xEAEAEA), rgb(0xC2C2C2), rgb(0x1A1A1A),
		rgb(0xFBFBFB), rgb(0xF3F3F3), rgb(0xEBEBEB), rgb(0xD6D6D6),
	};
	return p;
}

const Palette& dark() {
	static const Palette p = {
		true,
		rgb(0x202020), rgb(0x2B2B2B), rgb(0x1D1D1D), rgb(0x323232), rgb(0x272727),
		rgb(0xFFFFFF), rgb(0xC8C8C8), rgb(0x9A9A9A), rgb(0x6E6E6E),
		rgb(0x1F1F1F), rgb(0x3C3C3C), rgb(0x60CDFF),
		rgb(0x60CDFF), rgb(0x5AB8E6), rgb(0x52A6CF), rgb(0x000000),
		rgb(0x6CCB5F), rgb(0xFF99A4), rgb(0xFCE100),
		gfx::argb(0x2A, 0x60CDFF), rgb(0x3A3A3A), rgb(0x5C5C5C), rgb(0xFFFFFF),
		rgb(0x373737), rgb(0x3D3D3D), rgb(0x303030), rgb(0x454545),
	};
	return p;
}

bool system_prefers_dark() {
	DWORD v = 1, sz = sizeof(v);
	if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
	                 L"AppsUseLightTheme", RRF_RT_REG_DWORD, nullptr, &v, &sz) == ERROR_SUCCESS)
		return v == 0;
	return false;
}

static DWORD os_build() {
	typedef LONG (WINAPI *RtlGetVersion_t)(OSVERSIONINFOW*);
	static DWORD build = [] {
		OSVERSIONINFOW vi = {}; vi.dwOSVersionInfoSize = sizeof(vi);
		HMODULE nt = GetModuleHandleW(L"ntdll.dll");
		auto f = nt ? (RtlGetVersion_t)(void*)GetProcAddress(nt, "RtlGetVersion") : nullptr;
		if (f && f(&vi) == 0) return (DWORD)(vi.dwMajorVersion >= 10 ? vi.dwBuildNumber : 0);
		return (DWORD)0;
	}();
	return build;
}

void apply_window(HWND hwnd, const Palette& p) {
	BOOL d = p.dark ? TRUE : FALSE;
	// 20 = DWMWA_USE_IMMERSIVE_DARK_MODE (19 on 1809..1909)
	if (FAILED(DwmSetWindowAttribute(hwnd, 20, &d, sizeof(d))))
		DwmSetWindowAttribute(hwnd, 19, &d, sizeof(d));
	if (os_build() >= 22000) {
		COLORREF cap = gfx::cref(p.bg), txt = gfx::cref(p.text);
		DwmSetWindowAttribute(hwnd, 35 /*DWMWA_CAPTION_COLOR*/, &cap, sizeof(cap));
		DwmSetWindowAttribute(hwnd, 36 /*DWMWA_TEXT_COLOR*/, &txt, sizeof(txt));
	}
}

void apply_control(HWND ctl, const Palette& p) {
	SetWindowTheme(ctl, p.dark ? L"DarkMode_Explorer" : L"Explorer", nullptr);
}

void apply_menus(bool dark) {
	// uxtheme ordinals 135 (SetPreferredAppMode) / 136 (FlushMenuThemes) are
	// only meaningful (and only safe) on Windows 10 1903+.
	if (os_build() < 18362) return;
	HMODULE ux = GetModuleHandleW(L"uxtheme.dll");
	if (!ux) ux = LoadLibraryW(L"uxtheme.dll");
	if (!ux) return;
	typedef int (WINAPI *SetPreferredAppMode_t)(int);
	typedef void (WINAPI *Flush_t)();
	auto set = (SetPreferredAppMode_t)(void*)GetProcAddress(ux, MAKEINTRESOURCEA(135));
	auto flush = (Flush_t)(void*)GetProcAddress(ux, MAKEINTRESOURCEA(136));
	if (set) set(dark ? 2 /*ForceDark*/ : 3 /*ForceLight*/);
	if (flush) flush();
}

} // namespace theme
