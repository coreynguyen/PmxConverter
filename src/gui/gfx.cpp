#include "gfx.h"

#include <algorithm>
#include <cmath>

namespace gfx {

static const float PI = 3.14159265358979f;

Color mix(Color a, Color b, float t) {
	t = t < 0 ? 0 : t > 1 ? 1 : t;
	auto ch = [&](int s) { return (uint32_t)((float)((a >> s) & 0xFF) * (1 - t) + (float)((b >> s) & 0xFF) * t + 0.5f) << s; };
	return ch(24) | ch(16) | ch(8) | ch(0);
}

Canvas::~Canvas() {
	if (mem) { SelectObject(mem, old); DeleteObject(bmp); DeleteDC(mem); }
}

bool Canvas::resize(HDC ref, int nw, int nh) {
	nw = std::max(nw, 1); nh = std::max(nh, 1);
	if (mem && nw == w && nh == h) return true;
	if (mem) { SelectObject(mem, old); DeleteObject(bmp); DeleteDC(mem); mem = nullptr; }
	BITMAPINFO bi = {};
	bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
	bi.bmiHeader.biWidth = nw;
	bi.bmiHeader.biHeight = -nh;          // top-down
	bi.bmiHeader.biPlanes = 1;
	bi.bmiHeader.biBitCount = 32;
	bi.bmiHeader.biCompression = BI_RGB;
	void* bits = nullptr;
	mem = CreateCompatibleDC(ref);
	bmp = CreateDIBSection(ref, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
	if (!mem || !bmp) return false;
	old = (HBITMAP)SelectObject(mem, bmp);
	px = (uint32_t*)bits; w = nw; h = nh;
	SetBkMode(mem, TRANSPARENT);
	clip(nullptr);
	return true;
}

void Canvas::clip(const RECT* r) {
	if (!r) { cl = {0, 0, w, h}; SelectClipRgn(mem, nullptr); return; }
	cl.left = std::max<LONG>(0, r->left); cl.top = std::max<LONG>(0, r->top);
	cl.right = std::min<LONG>(w, r->right); cl.bottom = std::min<LONG>(h, r->bottom);
	HRGN rg = CreateRectRgnIndirect(&cl);
	SelectClipRgn(mem, rg);
	DeleteObject(rg);
}

void Canvas::clear(Color c) {
	for (int y = cl.top; y < cl.bottom; y++) {
		uint32_t* row = px + (size_t)y * w;
		std::fill(row + cl.left, row + cl.right, c);
	}
}

inline void Canvas::blend(int x, int y, Color c, float cov) {
	const float a = cov * (float)(c >> 24) / 255.0f;
	if (a <= 0.0f) return;
	uint32_t& d = px[(size_t)y * w + x];
	if (a >= 0.999f) { d = c | 0xFF000000u; return; }
	const uint32_t ia = (uint32_t)(a * 256.0f);
	const uint32_t na = 256 - ia;
	const uint32_t rb = ((((c & 0xFF00FFu) * ia) + ((d & 0xFF00FFu) * na)) >> 8) & 0xFF00FFu;
	const uint32_t g  = ((((c & 0x00FF00u) * ia) + ((d & 0x00FF00u) * na)) >> 8) & 0x00FF00u;
	d = 0xFF000000u | rb | g;
}

template <class F>
void Canvas::shade(float x0, float y0, float x1, float y1, Color c, F cov) {
	int ix0 = std::max<int>(cl.left, (int)std::floor(x0) - 1), iy0 = std::max<int>(cl.top, (int)std::floor(y0) - 1);
	int ix1 = std::min<int>(cl.right, (int)std::ceil(x1) + 1), iy1 = std::min<int>(cl.bottom, (int)std::ceil(y1) + 1);
	for (int y = iy0; y < iy1; y++)
		for (int x = ix0; x < ix1; x++) {
			const float v = cov((float)x + 0.5f, (float)y + 0.5f);
			if (v > 0.0f) blend(x, y, c, v > 1.0f ? 1.0f : v);
		}
}

static inline float sat(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }

// signed distance to a rounded box (negative inside)
static inline float sd_round(float px_, float py, const RectF& r, float rad) {
	const float hx = r.w * 0.5f, hy = r.h * 0.5f;
	rad = std::min(rad, std::min(hx, hy));
	const float qx = std::fabs(px_ - (r.x + hx)) - (hx - rad);
	const float qy = std::fabs(py - (r.y + hy)) - (hy - rad);
	const float ox = std::max(qx, 0.0f), oy = std::max(qy, 0.0f);
	return std::sqrt(ox * ox + oy * oy) + std::min(std::max(qx, qy), 0.0f) - rad;
}

void Canvas::fill(const RectF& r, Color c) { round_rect(r, 0.0f, c); }

void Canvas::round_rect(const RectF& r, float rad, Color c) {
	if (r.w <= 0 || r.h <= 0) return;
	// fast interior: rows/cols fully inside skip the sqrt
	const float inL = r.x + rad + 1, inR = r.x + r.w - rad - 1, inT = r.y + rad + 1, inB = r.y + r.h - rad - 1;
	shade(r.x, r.y, r.x + r.w, r.y + r.h, c, [&](float x, float y) {
		if ((x > r.x + 1 && x < r.x + r.w - 1 && y > inT && y < inB) || (y > r.y + 1 && y < r.y + r.h - 1 && x > inL && x < inR)) return 1.0f;
		return sat(0.5f - sd_round(x, y, r, rad));
	});
}

void Canvas::round_rect_stroke(const RectF& r, float rad, float wd, Color c) {
	if (r.w <= 0 || r.h <= 0) return;
	const float inL = r.x + rad + wd + 1, inR = r.x + r.w - rad - wd - 1, inT = r.y + rad + wd + 1, inB = r.y + r.h - rad - wd - 1;
	shade(r.x, r.y, r.x + r.w, r.y + r.h, c, [&](float x, float y) {
		if (x > inL && x < inR && y > inT && y < inB) return 0.0f;
		const float d = sd_round(x, y, r, rad);
		return sat(0.5f - d) - sat(0.5f - (d + wd));
	});
}

void Canvas::dashed_round_rect(const RectF& r, float rad, float wd, float dash, Color c) {
	const float per = r.w * 2 + r.h * 2;
	shade(r.x, r.y, r.x + r.w, r.y + r.h, c, [&](float x, float y) {
		const float d = sd_round(x, y, r, rad);
		float cov = sat(0.5f - d) - sat(0.5f - (d + wd));
		if (cov <= 0) return 0.0f;
		// position along the perimeter (approximate, good enough for dashes)
		float t;
		const float cx = x - r.x, cy = y - r.y;
		const float dl = cx, dr = r.w - cx, dt = cy, db = r.h - cy;
		const float m = std::min(std::min(dl, dr), std::min(dt, db));
		if (m == dt) t = cx; else if (m == dr) t = r.w + cy; else if (m == db) t = r.w + r.h + (r.w - cx); else t = 2 * r.w + r.h + (r.h - cy);
		(void)per;
		return std::fmod(t, dash * 2) < dash ? cov : 0.0f;
	});
}

void Canvas::circle(float cx, float cy, float rad, Color c) {
	shade(cx - rad, cy - rad, cx + rad, cy + rad, c, [&](float x, float y) {
		return sat(0.5f - (std::hypot(x - cx, y - cy) - rad));
	});
}

void Canvas::ring(float cx, float cy, float rad, float wd, Color c) {
	shade(cx - rad - wd, cy - rad - wd, cx + rad + wd, cy + rad + wd, c, [&](float x, float y) {
		return sat(0.5f - (std::fabs(std::hypot(x - cx, y - cy) - rad) - wd * 0.5f));
	});
}

static inline float sd_seg(float px_, float py, float ax, float ay, float bx, float by) {
	const float pax = px_ - ax, pay = py - ay, bax = bx - ax, bay = by - ay;
	const float l = bax * bax + bay * bay;
	const float hh = l > 0 ? sat((pax * bax + pay * bay) / l) : 0.0f;
	return std::hypot(pax - bax * hh, pay - bay * hh);
}

void Canvas::line(float x0, float y0, float x1, float y1, float wd, Color c) {
	const float r = wd * 0.5f;
	shade(std::min(x0, x1) - r, std::min(y0, y1) - r, std::max(x0, x1) + r, std::max(y0, y1) + r, c,
		[&](float x, float y) { return sat(0.5f - (sd_seg(x, y, x0, y0, x1, y1) - r)); });
}

void Canvas::arc(float cx, float cy, float rad, float wd, float a0, float a1, Color c) {
	// angles in radians, clockwise from +x (screen coords)
	const float r = wd * 0.5f;
	shade(cx - rad - wd, cy - rad - wd, cx + rad + wd, cy + rad + wd, c, [&](float x, float y) {
		float a = std::atan2(y - cy, x - cx);
		float t = a - a0;
		while (t < 0) t += 2 * PI;
		while (t >= 2 * PI) t -= 2 * PI;
		const float span = a1 - a0;
		float d;
		if (t <= span) d = std::fabs(std::hypot(x - cx, y - cy) - rad);
		else {
			const float ex0 = cx + rad * std::cos(a0), ey0 = cy + rad * std::sin(a0);
			const float ex1 = cx + rad * std::cos(a1), ey1 = cy + rad * std::sin(a1);
			d = std::min(std::hypot(x - ex0, y - ey0), std::hypot(x - ex1, y - ey1));
		}
		return sat(0.5f - (d - r));
	});
}

void Canvas::icon(Icon ic, float cx, float cy, float s, Color c, float phase) {
	// s = nominal icon size in px (16, 20, 24...). Drawn on a 16-unit grid.
	const float u = s / 16.0f;
	const float lw = std::max(1.25f, 1.35f * u);
	auto X = [&](float v) { return cx + (v - 8.0f) * u; };
	auto Y = [&](float v) { return cy + (v - 8.0f) * u; };
	auto L = [&](float a, float b, float c2, float d) { line(X(a), Y(b), X(c2), Y(d), lw, c); };
	switch (ic) {
	case IC_NONE: break;
	case IC_FILE:
		L(4, 2, 9.5f, 2); L(9.5f, 2, 12.5f, 5); L(12.5f, 5, 12.5f, 14); L(12.5f, 14, 4, 14); L(4, 14, 4, 2);
		L(9.5f, 2, 9.5f, 5); L(9.5f, 5, 12.5f, 5);
		break;
	case IC_FOLDER:
	case IC_FOLDER_OPEN:
		L(2, 4, 6, 4); L(6, 4, 7.5f, 5.5f); L(7.5f, 5.5f, 14, 5.5f); L(14, 5.5f, 14, 13); L(14, 13, 2, 13); L(2, 13, 2, 4);
		if (ic == IC_FOLDER_OPEN) { L(2, 13, 4.5f, 8); L(4.5f, 8, 15, 8); L(15, 8, 14, 13); }
		else L(2, 7.5f, 14, 7.5f);
		break;
	case IC_PLUS: L(8, 3, 8, 13); L(3, 8, 13, 8); break;
	case IC_MINUS: L(3, 8, 13, 8); break;
	case IC_TRASH:
		L(3, 4, 13, 4); L(6.5f, 4, 6.5f, 2.5f); L(6.5f, 2.5f, 9.5f, 2.5f); L(9.5f, 2.5f, 9.5f, 4);
		L(4.5f, 4, 5.2f, 14); L(5.2f, 14, 10.8f, 14); L(10.8f, 14, 11.5f, 4);
		L(7, 6.5f, 7, 11.5f); L(9, 6.5f, 9, 11.5f);
		break;
	case IC_CHECK: L(3, 8.5f, 6.5f, 12); L(6.5f, 12, 13, 4.5f); break;
	case IC_CHECK_CIRCLE:
		circle(cx, cy, 7.2f * u, c);
		line(X(5), Y(8.3f), X(7.2f), Y(10.5f), lw, 0xFFFFFFFFu);
		line(X(7.2f), Y(10.5f), X(11), Y(6), lw, 0xFFFFFFFFu);
		break;
	case IC_ERROR_CIRCLE:
		circle(cx, cy, 7.2f * u, c);
		line(X(8), Y(4.5f), X(8), Y(9), lw, 0xFFFFFFFFu);
		circle(X(8), Y(11.3f), 1.0f * u, 0xFFFFFFFFu);
		break;
	case IC_WARNING:
		L(8, 2.5f, 14.5f, 13.5f); L(14.5f, 13.5f, 1.5f, 13.5f); L(1.5f, 13.5f, 8, 2.5f);
		L(8, 6.5f, 8, 9.5f); circle(X(8), Y(11.5f), 0.9f * u, c);
		break;
	case IC_PENDING: ring(cx, cy, 6.2f * u, lw, c); circle(cx, cy, 1.6f * u, c); break;
	case IC_SPINNER: {
		const float a0 = phase * 2 * PI;
		arc(cx, cy, 6.0f * u, lw * 1.2f, a0, a0 + PI * 1.3f, c);
		break; }
	case IC_SUN:
		ring(cx, cy, 3.2f * u, lw, c);
		for (int i = 0; i < 8; i++) {
			const float a = (float)i * PI / 4.0f;
			line(cx + std::cos(a) * 5.6f * u, cy + std::sin(a) * 5.6f * u, cx + std::cos(a) * 7.2f * u, cy + std::sin(a) * 7.2f * u, lw, c);
		}
		break;
	case IC_MOON: {
		const float R = 6.2f * u, ox = cx + 3.4f * u, oy = cy - 2.6f * u, R2 = 5.0f * u;
		shade(cx - R - 1, cy - R - 1, cx + R + 1, cy + R + 1, c, [&](float x, float y) {
			const float a = sat(0.5f - (std::hypot(x - cx, y - cy) - R));
			const float b = sat(0.5f - (std::hypot(x - ox, y - oy) - R2));
			return a * (1.0f - b);
		});
		break; }
	case IC_MONITOR:
		L(2, 3, 14, 3); L(14, 3, 14, 11); L(14, 11, 2, 11); L(2, 11, 2, 3); L(8, 11, 8, 13.5f); L(5, 13.5f, 11, 13.5f);
		break;
	case IC_HELP:
		ring(cx, cy, 6.8f * u, lw, c);
		arc(X(8), Y(6.3f), 2.1f * u, lw, PI * 1.05f, PI * 2.35f, c);
		L(8, 8.9f, 8, 9.8f);
		circle(X(8), Y(11.8f), 0.95f * u, c);
		break;
	case IC_PLAY:
		shade(X(4), Y(2.5f), X(13.5f), Y(13.5f), c, [&](float x, float y) {
			// triangle (4.5,3) (13,8) (4.5,13) via 3 half-planes
			const float lx = (x - cx) / u + 8, ly = (y - cy) / u + 8;
			const float d1 = 4.5f - lx;
			const float d2 = ((ly - 3) * 8.5f - (lx - 4.5f) * 5) / std::hypot(8.5f, 5.0f);
			const float d3 = (-(ly - 13) * 8.5f - (lx - 4.5f) * 5) / std::hypot(8.5f, 5.0f);
			return sat(0.5f - std::max(d1, std::max(-d2, -d3)) * u);
		});
		break;
	case IC_STOP: round_rect({X(4), Y(4), 8 * u, 8 * u}, 1.5f * u, c); break;
	case IC_EXTERNAL:
		L(9, 2.5f, 13.5f, 2.5f); L(13.5f, 2.5f, 13.5f, 7); L(13.5f, 2.5f, 7.5f, 8.5f);
		L(11.5f, 9.5f, 11.5f, 13.5f); L(11.5f, 13.5f, 2.5f, 13.5f); L(2.5f, 13.5f, 2.5f, 4.5f); L(2.5f, 4.5f, 6.5f, 4.5f);
		break;
	case IC_CHEVRON_DOWN: L(4, 6, 8, 10); L(8, 10, 12, 6); break;
	case IC_CHEVRON_UP: L(4, 10, 8, 6); L(8, 6, 12, 10); break;
	case IC_CUBE:
		L(8, 1.8f, 14, 5); L(14, 5, 14, 11); L(14, 11, 8, 14.2f); L(8, 14.2f, 2, 11); L(2, 11, 2, 5); L(2, 5, 8, 1.8f);
		L(2, 5, 8, 8.2f); L(8, 8.2f, 14, 5); L(8, 8.2f, 8, 14.2f);
		break;
	case IC_BONE:
		L(5, 11, 11, 5);
		ring(X(4.2f), Y(10.4f), 1.6f * u, lw, c); ring(X(5.6f), Y(11.8f), 1.6f * u, lw, c);
		ring(X(10.4f), Y(4.2f), 1.6f * u, lw, c); ring(X(11.8f), Y(5.6f), 1.6f * u, lw, c);
		break;
	case IC_IMAGE:
		L(2, 3, 14, 3); L(14, 3, 14, 13); L(14, 13, 2, 13); L(2, 13, 2, 3);
		L(2.5f, 11.5f, 6, 8); L(6, 8, 8.5f, 10.5f); L(8.5f, 10.5f, 10.5f, 8.5f); L(10.5f, 8.5f, 13.5f, 11.5f);
		circle(X(10.5f), Y(5.8f), 1.2f * u, c);
		break;
	case IC_SAVE:
		L(2.5f, 2.5f, 11.5f, 2.5f); L(11.5f, 2.5f, 13.5f, 4.5f); L(13.5f, 4.5f, 13.5f, 13.5f); L(13.5f, 13.5f, 2.5f, 13.5f); L(2.5f, 13.5f, 2.5f, 2.5f);
		L(5, 2.5f, 5, 6); L(5, 6, 10.5f, 6); L(10.5f, 6, 10.5f, 2.5f); L(5, 13.5f, 5, 9.5f); L(5, 9.5f, 11, 9.5f); L(11, 9.5f, 11, 13.5f);
		break;
	case IC_DROP:
		L(8, 2, 8, 10.5f); L(4.5f, 7, 8, 10.5f); L(8, 10.5f, 11.5f, 7); L(2.5f, 12, 2.5f, 14); L(2.5f, 14, 13.5f, 14); L(13.5f, 14, 13.5f, 12);
		break;
	}
}

int Canvas::text(const wchar_t* s, const RECT& r, HFONT f, Color c, UINT flags) {
	HGDIOBJ of = SelectObject(mem, f);
	SetTextColor(mem, cref(c));
	RECT rr = r;
	int hgt = DrawTextW(mem, s, -1, &rr, flags | DT_NOPREFIX);
	SelectObject(mem, of);
	return hgt;
}

SIZE Canvas::measure(const wchar_t* s, HFONT f) {
	HGDIOBJ of = SelectObject(mem, f);
	RECT r = {0, 0, 10000, 1000};
	DrawTextW(mem, s, -1, &r, DT_CALCRECT | DT_SINGLELINE | DT_NOPREFIX);
	SelectObject(mem, of);
	SIZE z = { r.right - r.left, r.bottom - r.top };
	return z;
}

void Canvas::blit(HDC dst, int x, int y, int cw, int ch) {
	BitBlt(dst, x, y, cw, ch, mem, x, y, SRCCOPY);
}

} // namespace gfx
