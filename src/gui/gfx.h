// gfx.h - tiny software renderer for the GUI: a 32-bit DIB with
// anti-aliased shapes (signed-distance coverage) and procedural icons.
// GDI is only used for text. No GDI+, no Direct2D, no third-party code.
#ifndef PMXCONV_GFX_H
#define PMXCONV_GFX_H

#include <windows.h>
#include <cstdint>

namespace gfx {

typedef uint32_t Color;   // 0xAARRGGBB

inline Color rgb(uint32_t v) { return 0xFF000000u | (v & 0xFFFFFFu); }
inline Color argb(uint8_t a, uint32_t v) { return ((uint32_t)a << 24) | (v & 0xFFFFFFu); }
Color mix(Color a, Color b, float t);         // a -> b
inline COLORREF cref(Color c) { return RGB((c >> 16) & 0xFF, (c >> 8) & 0xFF, c & 0xFF); }

struct RectF { float x, y, w, h; };
inline RectF rf(const RECT& r) { return { (float)r.left, (float)r.top, (float)(r.right - r.left), (float)(r.bottom - r.top) }; }

enum Icon {
	IC_NONE, IC_FILE, IC_FOLDER, IC_PLUS, IC_MINUS, IC_TRASH, IC_CHECK, IC_CHECK_CIRCLE,
	IC_ERROR_CIRCLE, IC_PENDING, IC_SPINNER, IC_SUN, IC_MOON, IC_MONITOR, IC_HELP,
	IC_PLAY, IC_STOP, IC_FOLDER_OPEN, IC_EXTERNAL, IC_CHEVRON_DOWN, IC_CHEVRON_UP,
	IC_CUBE, IC_BONE, IC_IMAGE, IC_SAVE, IC_WARNING, IC_DROP
};

class Canvas {
public:
	Canvas() {}
	~Canvas();
	bool resize(HDC ref, int w, int h);
	HDC  dc() const { return mem; }
	int  width() const { return w; }
	int  height() const { return h; }
	uint32_t* pixels() { return px; }

	void clip(const RECT* r);                    // nullptr = full
	void clear(Color c);
	void fill(const RectF& r, Color c);          // axis aligned, AA edges
	void round_rect(const RectF& r, float rad, Color fillc);
	void round_rect_stroke(const RectF& r, float rad, float width, Color c);
	void circle(float cx, float cy, float rad, Color c);
	void ring(float cx, float cy, float rad, float width, Color c);
	void line(float x0, float y0, float x1, float y1, float width, Color c);
	void arc(float cx, float cy, float rad, float width, float a0, float a1, Color c);
	void icon(Icon ic, float cx, float cy, float size, Color c, float phase = 0.0f);
	void dashed_round_rect(const RectF& r, float rad, float width, float dash, Color c);

	// GDI text. flags: DT_* ; returns drawn height
	int  text(const wchar_t* s, const RECT& r, HFONT f, Color c, UINT flags);
	SIZE measure(const wchar_t* s, HFONT f);

	void blit(HDC dst, int x, int y, int cw, int ch);

private:
	template <class F> void shade(float x0, float y0, float x1, float y1, Color c, F cov);
	inline void blend(int x, int y, Color c, float cov);
	HDC mem = nullptr;
	HBITMAP bmp = nullptr, old = nullptr;
	uint32_t* px = nullptr;
	int w = 0, h = 0;
	RECT cl = {0, 0, 0, 0};
};

} // namespace gfx

#endif
