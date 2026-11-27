// theme.h - light / dark palettes (Windows 11 "Fluent" values) and the
// glue that makes the native bits (title bar, menus, scrollbars) follow.
#ifndef PMXCONV_THEME_H
#define PMXCONV_THEME_H

#include "gfx.h"

namespace theme {

struct Palette {
	bool dark;
	gfx::Color bg, card, cardBorder, cardHover, cardPress;
	gfx::Color text, text2, text3, disabled;
	gfx::Color field, fieldBorder, fieldFocus;
	gfx::Color accent, accentHover, accentPress, accentText;
	gfx::Color ok, err, warn;
	gfx::Color selFill, divider, scroll, focusRing;
	gfx::Color ctrlFill, ctrlHover, ctrlPress, ctrlBorder;
};

const Palette& light();
const Palette& dark();

bool system_prefers_dark();               // HKCU AppsUseLightTheme
void apply_window(HWND hwnd, const Palette& p);   // DWM title bar / caption colour
void apply_control(HWND ctl, const Palette& p);   // scrollbars of EDITs etc.
void apply_menus(bool dark);              // popup menus (Win10 1903+ only)

} // namespace theme

#endif
