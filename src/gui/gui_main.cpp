// gui_main.cpp - pmxconv 2.0 desktop front end (Win32, no frameworks).
//
// The whole client area is painted by gfx::Canvas (anti-aliased software
// renderer); the only native child controls are EDITs for text entry and the
// log. Light / dark / follow-system themes, per-monitor DPI, drag & drop of
// files and folders, conversion on a worker thread with live log/progress.
// No sounds.
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <shobjidl.h>
#include <commdlg.h>

#include <algorithm>
#include <cstring>
#include <atomic>
#include <cmath>
#include <filesystem>
#include <string>
#include <thread>
#include <vector>

#include "gfx.h"
#include "theme.h"
#include "../app/convert.h"
#include "../core/pmx_mesh.h"
#include "../core/platform.h"
#include "../../res/resource.h"

using gfx::Color;
using gfx::RectF;

static const wchar_t* kAppName = L"PMX Converter";
static const wchar_t* kVersion = L"2.0.0";
static const wchar_t* kGuideUrl = L"https://youtu.be/ISYab0a95iE";

enum : UINT { WM_APP_LOG = WM_APP + 1, WM_APP_PROGRESS, WM_APP_DONE };

// --------------------------------------------------------------- helpers ---
static std::wstring W(const std::string& s) { return plat::widen(s); }
static std::string U8(const std::wstring& s) { return plat::narrow(s); }

static std::wstring get_text(HWND h) {
	int n = GetWindowTextLengthW(h);
	std::wstring s(n + 1, L'\0');
	GetWindowTextW(h, &s[0], n + 1);
	s.resize(n);
	return s;
}

static std::wstring fmt_num(unsigned long v) {
	std::wstring s = std::to_wstring(v), o;
	int c = 0;
	for (auto it = s.rbegin(); it != s.rend(); ++it) { if (c && c % 3 == 0) o.insert(o.begin(), L','); o.insert(o.begin(), *it); c++; }
	return o;
}

// ------------------------------------------------------------------ model ---
enum FileState { FS_PENDING, FS_RUNNING, FS_OK, FS_FAIL };
struct Entry {
	std::string path;
	FileState st = FS_PENDING;
	std::wstring info;
	std::string output;
	bool sel = false;
};

enum Tab { TAB_MESH, TAB_BONES, TAB_TEX, TAB_OUT, TAB_COUNT };

enum Id {
	ID_NONE, ID_ADD, ID_REMOVE, ID_CLEAR, ID_CONVERT, ID_OPENDIR, ID_HELP,
	ID_THEME0, ID_THEME1, ID_THEME2,
	ID_TAB0, ID_TAB1, ID_TAB2, ID_TAB3,
	ID_WELD, ID_REDUCE, ID_HIDE, ID_FLIPUV,
	ID_RENAME, ID_CULL, ID_EDIT_LANG,
	ID_FIXPATHS, ID_EDIT_PATHS, ID_COPYTEX, ID_BROWSE_TEX,
	ID_CUSTOMOUT, ID_BROWSE_OUT, ID_OVERWRITE, ID_MERGE, ID_RUNEDITOR, ID_BROWSE_EDITOR,
	ID_LOG_TOGGLE, ID_LOG_VERBOSE, ID_LOG_CLEAR,
	ID_LIST,
};

enum Kind { K_BUTTON, K_PRIMARY, K_ICON, K_SEG, K_TOGGLE, K_LINK, K_FIELD, K_SMALLTOGGLE };

struct Item {
	Id id;
	Kind kind;
	RECT rc;
	std::wstring text, sub;
	gfx::Icon icon = gfx::IC_NONE;
	bool* val = nullptr;
	bool on = false;        // segmented: selected
	bool enabled = true;
	bool warn = false;
	int  group = 0;         // segmented group id (0 = none)
};

// ------------------------------------------------------------------- app ---
struct App {
	HWND hwnd = nullptr;
	HINSTANCE inst = nullptr;
	UINT dpi = 96;
	gfx::Canvas cv;
	const theme::Palette* pal = &theme::light();
	HBRUSH brField = nullptr, brCard = nullptr;
	HFONT fTitle = nullptr, fBody = nullptr, fBold = nullptr, fSmall = nullptr, fMono = nullptr;
	std::wstring face = L"Segoe UI";
	HICON appIcon = nullptr;

	settings user;
	std::vector<Entry> files;
	std::vector<Item> items;
	Tab tab = TAB_MESH;
	bool logOpen = false;
	bool verbose = false;
	bool customOut = false;

	// edits
	HWND eScale = nullptr, eTex = nullptr, eOut = nullptr, eEditor = nullptr, eLog = nullptr;

	// interaction
	int hot = -1, pressed = -1, focus = -1;
	int hotRow = -1;
	bool tracking = false;
	RECT listRc = {}, dropRc = {};
	int listScroll = 0, rowH = 0;
	int lastClickRow = -1;

	// work
	std::thread worker;
	std::atomic<bool> cancel{false};
	bool busy = false;
	size_t progIndex = 0, progTotal = 0;
	std::wstring progStage, status;
	enum StatusKind { ST_NORMAL, ST_OK, ST_WARN, ST_ERR } statusKind = ST_NORMAL;
	float spin = 0.0f;
	DWORD runStart = 0;

	int S(int v) const { return MulDiv(v, (int)dpi, 96); }
	float Sf(float v) const { return v * (float)dpi / 96.0f; }

	// ---------------------------------------------------------- theme ----
	bool want_dark() const { return user.theme == 2 || (user.theme == 0 && theme::system_prefers_dark()); }

	void apply_theme() {
		pal = want_dark() ? &theme::dark() : &theme::light();
		if (brField) DeleteObject(brField);
		if (brCard) DeleteObject(brCard);
		brField = CreateSolidBrush(gfx::cref(pal->field));
		brCard = CreateSolidBrush(gfx::cref(pal->card));
		theme::apply_window(hwnd, *pal);
		theme::apply_menus(pal->dark);
		for (HWND e : {eScale, eTex, eOut, eEditor, eLog}) if (e) { theme::apply_control(e, *pal); InvalidateRect(e, nullptr, TRUE); }
		InvalidateRect(hwnd, nullptr, FALSE);
	}

	// ---------------------------------------------------------- fonts ----
	static int CALLBACK font_probe(const LOGFONTW*, const TEXTMETRICW*, DWORD, LPARAM lp) { *(bool*)lp = true; return 0; }
	bool has_font(const wchar_t* name) {
		LOGFONTW lf = {}; lf.lfCharSet = DEFAULT_CHARSET;
		lstrcpynW(lf.lfFaceName, name, LF_FACESIZE);
		bool found = false;
		HDC dc = GetDC(nullptr);
		EnumFontFamiliesExW(dc, &lf, (FONTENUMPROCW)font_probe, (LPARAM)&found, 0);
		ReleaseDC(nullptr, dc);
		return found;
	}
	HFONT mk_font(float pt, int weight, const wchar_t* fc) {
		return CreateFontW(-MulDiv((int)(pt * 10), (int)dpi, 720), 0, 0, 0, weight, 0, 0, 0, DEFAULT_CHARSET,
			OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, fc);
	}
	void make_fonts() {
		for (HFONT f : {fTitle, fBody, fBold, fSmall, fMono}) if (f) DeleteObject(f);
		const wchar_t* disp = has_font(L"Segoe UI Variable Display") ? L"Segoe UI Variable Display" : face.c_str();
		const wchar_t* txt = has_font(L"Segoe UI Variable Text") ? L"Segoe UI Variable Text" : face.c_str();
		fTitle = mk_font(15.0f, FW_SEMIBOLD, disp);
		fBody = mk_font(9.75f, FW_NORMAL, txt);
		fBold = mk_font(9.75f, FW_SEMIBOLD, txt);
		fSmall = mk_font(8.5f, FW_NORMAL, txt);
		fMono = mk_font(8.75f, FW_NORMAL, has_font(L"Cascadia Mono") ? L"Cascadia Mono" : L"Consolas");
		for (HWND e : {eScale, eTex, eOut, eEditor}) if (e) SendMessageW(e, WM_SETFONT, (WPARAM)fBody, TRUE);
		if (eLog) SendMessageW(eLog, WM_SETFONT, (WPARAM)fMono, TRUE);
	}

	// ---------------------------------------------------------- layout ---
	int footerH() const { return S(64); }
	int logH() const { return logOpen ? S(168) : S(36); }

	Item& add(Id id, Kind k, RECT rc, const std::wstring& t = L"", gfx::Icon ic = gfx::IC_NONE) {
		Item it; it.id = id; it.kind = k; it.rc = rc; it.text = t; it.icon = ic;
		items.push_back(it);
		return items.back();
	}

	int button_w(const std::wstring& t, bool icon) {
		SIZE z = cv.measure(t.c_str(), fBody);
		return z.cx + S(24) + (icon ? S(22) : 0);
	}

	void place(HWND e, const RECT& field, bool show) {
		if (!e) return;
		if (!show) { ShowWindow(e, SW_HIDE); return; }
		TEXTMETRICW tm; HDC dc = GetDC(e); HGDIOBJ o = SelectObject(dc, fBody); GetTextMetricsW(dc, &tm); SelectObject(dc, o); ReleaseDC(e, dc);
		const int eh = tm.tmHeight + S(2);
		const int y = field.top + (field.bottom - field.top - eh) / 2;
		SetWindowPos(e, nullptr, field.left + S(10), y, field.right - field.left - S(20), eh, SWP_NOZORDER | SWP_NOACTIVATE | SWP_SHOWWINDOW);
	}

	void layout() {
		RECT cr; GetClientRect(hwnd, &cr);
		const int W_ = cr.right, H_ = cr.bottom;
		if (W_ <= 0 || H_ <= 0) return;
		{ HDC d = GetDC(hwnd); cv.resize(d, W_, H_); ReleaseDC(hwnd, d); }
		items.clear();
		const int m = S(16);

		// header: theme switch + help
		{
			const int sh = S(32), segw = S(36);
			int x = W_ - m - S(32);
			add(ID_HELP, K_ICON, {x, m, x + S(32), m + sh}, L"Help", gfx::IC_HELP);
			x -= S(10) + segw * 3;
			const gfx::Icon ic[3] = {gfx::IC_MONITOR, gfx::IC_SUN, gfx::IC_MOON};
			const wchar_t* tip[3] = {L"Follow system theme", L"Light theme", L"Dark theme"};
			for (int i = 0; i < 3; i++) {
				Item& it = add((Id)(ID_THEME0 + i), K_SEG, {x + segw * i, m, x + segw * (i + 1), m + sh}, tip[i], ic[i]);
				it.on = user.theme == i; it.group = 1;
			}
		}

		const int top = m + S(48);
		const int bottom = H_ - footerH() - logH() - S(8);
		const int split = m + (W_ - 2 * m) * 52 / 100;

		// ---- files card ------------------------------------------------
		{
			RECT card = {m, top, split - S(6), bottom};
			const int hy = card.top + S(12), hh = S(32);
			int x = card.right - S(12);
			struct B { Id id; const wchar_t* t; gfx::Icon ic; } bs[] = {
				{ID_CLEAR, L"Clear", gfx::IC_TRASH}, {ID_REMOVE, L"Remove", gfx::IC_MINUS}, {ID_ADD, L"Add files", gfx::IC_PLUS}};
			for (auto& b : bs) {
				const int bw = button_w(b.t, true);
				Item& it = add(b.id, K_BUTTON, {x - bw, hy, x, hy + hh}, b.t, b.ic);
				it.enabled = !busy && (b.id == ID_ADD || !files.empty());
				if (b.id == ID_REMOVE) it.enabled = !busy && std::any_of(files.begin(), files.end(), [](const Entry& e) { return e.sel; });
				x -= bw + S(8);
			}
			listRc = {card.left + S(6), hy + hh + S(10), card.right - S(6), card.bottom - S(6)};
			dropRc = {card.left + S(12), listRc.top + S(4), card.right - S(12), card.bottom - S(12)};
			add(ID_LIST, K_FIELD, listRc);
		}

		// ---- options card ---------------------------------------------
		RECT oc = {split + S(6), top, W_ - m, bottom};
		{
			const int ty = oc.top + S(12), th = S(32);
			const wchar_t* tn[TAB_COUNT] = {L"Mesh", L"Bones", L"Textures", L"Output"};
			const gfx::Icon ti[TAB_COUNT] = {gfx::IC_CUBE, gfx::IC_BONE, gfx::IC_IMAGE, gfx::IC_SAVE};
			const int tw = (oc.right - oc.left - S(24)) / TAB_COUNT;
			for (int i = 0; i < TAB_COUNT; i++) {
				Item& it = add((Id)(ID_TAB0 + i), K_SEG, {oc.left + S(12) + tw * i, ty, oc.left + S(12) + tw * (i + 1), ty + th}, tn[i], ti[i]);
				it.on = tab == i; it.group = 2;
			}
		}
		int y = oc.top + S(56);
		const int rx0 = oc.left + S(12), rx1 = oc.right - S(12);
		const int rowh = S(62);
		auto row = [&](Id id, const wchar_t* t, const wchar_t* sub, bool* v, bool warn = false) -> Item& {
			Item& it = add(id, K_TOGGLE, {rx0, y, rx1, y + rowh}, t);
			it.sub = sub; it.val = v; it.warn = warn; it.enabled = !busy;
			y += rowh + S(4);
			return it;
		};
		auto fieldline = [&](HWND e, Id browse, const wchar_t* btn, bool enabled) {
			const int bw = button_w(btn, false);
			RECT f = {rx0 + S(14), y, rx1 - S(14) - bw - S(8), y + S(32)};
			add(ID_NONE, K_FIELD, f).enabled = enabled;
			place(e, f, true);
			EnableWindow(e, enabled && !busy);
			add(browse, K_BUTTON, {rx1 - S(14) - bw, y, rx1 - S(14), y + S(32)}, btn).enabled = enabled && !busy;
			y += S(32) + S(14);
		};
		bool shown[4] = {false, false, false, false};
		switch (tab) {
		case TAB_MESH: {
			// scale row: label + numeric field on the right
			Item& it = add(ID_NONE, K_TOGGLE, {rx0, y, rx1, y + rowh}, L"Scale");
			it.sub = L"Multiply positions. 1.0 matches XNALara units to MMD.";
			RECT f = {rx1 - S(14) - S(90), y + (rowh - S(32)) / 2, rx1 - S(14), y + (rowh + S(32)) / 2};
			add(ID_NONE, K_FIELD, f);
			place(eScale, f, true); shown[0] = true;
			EnableWindow(eScale, !busy);
			y += rowh + S(4);
			row(ID_WELD, L"Weld vertices", L"Merge duplicate vertices. Experimental: can break UV seams.", &user.weld_vertices, true);
			row(ID_REDUCE, L"Reduce vertex weights", L"Drop influences under 10% and renormalise the rest.", &user.reduce_vertex_weights);
			row(ID_HIDE, L"Skip hidden meshes", L"Hide XPS meshes that are flagged hidden in their render group.", &user.hide_hidden_meshes);
			row(ID_FLIPUV, L"Flip texture V", L"Mirror UVs vertically for models that come in upside down.", &user.flipUV);
			break; }
		case TAB_BONES: {
			Item& r = row(ID_RENAME, L"Rename bones to Japanese", L"Use the name table so MMD motions find the bones; adds leg IK.", &user.replace_bone_names);
			(void)r;
			add(ID_EDIT_LANG, K_LINK, {rx0 + S(14), y - S(4), rx0 + S(14) + button_w(L"Edit name table", true), y + S(24)}, L"Edit name table", gfx::IC_EXTERNAL);
			y += S(30);
			row(ID_CULL, L"Remove unused bones", L"Drop unskinned bones (root, IK and physics stay).", &user.remove_unused_bones, true);
			break; }
		case TAB_TEX:
			row(ID_FIXPATHS, L"Repair texture paths", L"Search the folders in paths.ini for textures that are missing.", &user.repair_filepaths);
			add(ID_EDIT_PATHS, K_LINK, {rx0 + S(14), y - S(4), rx0 + S(14) + button_w(L"Edit search folders", true), y + S(24)}, L"Edit search folders", gfx::IC_EXTERNAL);
			y += S(30);
			row(ID_COPYTEX, L"Copy textures only", L"Collect every texture the model uses into a folder. No PMX is written.", &user.copy_texs_to_path);
			fieldline(eTex, ID_BROWSE_TEX, L"Browse", user.copy_texs_to_path); shown[1] = true;
			break;
		case TAB_OUT:
			row(ID_CUSTOMOUT, L"Custom output folder", L"Write results here instead of next to each input file.", &customOut);
			fieldline(eOut, ID_BROWSE_OUT, L"Browse", customOut); shown[2] = true;
			row(ID_OVERWRITE, L"Overwrite existing files", L"When off, results are numbered: name_new (2).pmx", &user.overwrite_output);
			row(ID_MERGE, L"Merge inputs into one model", L"Combine every queued file into <first>_merged.pmx.", &user.merge_inputs);
			row(ID_RUNEDITOR, L"Open in PmxEditor when done", L"Launch PmxEditor with the converted model.", &user.launch_pmxeditor_after_conv);
			fieldline(eEditor, ID_BROWSE_EDITOR, L"Locate", user.launch_pmxeditor_after_conv); shown[3] = true;
			break;
		default: break;
		}
		if (!shown[0]) place(eScale, {}, false);
		if (!shown[1]) place(eTex, {}, false);
		if (!shown[2]) place(eOut, {}, false);
		if (!shown[3]) place(eEditor, {}, false);

		// ---- log ----------------------------------------------------------
		const int ly = H_ - footerH() - logH();
		{
			RECT bar = {m, ly, W_ - m, ly + S(32)};
			add(ID_LOG_TOGGLE, K_LINK, {bar.left, bar.top, bar.left + button_w(L"Log", true) + S(8), bar.bottom}, L"Log",
				logOpen ? gfx::IC_CHEVRON_DOWN : gfx::IC_CHEVRON_UP);
			if (logOpen) {
				const int cw = button_w(L"Clear", false);
				add(ID_LOG_CLEAR, K_LINK, {bar.right - cw, bar.top, bar.right, bar.bottom}, L"Clear");
				const int vw = S(44) + cv.measure(L"Verbose", fBody).cx + S(12);
				Item& v = add(ID_LOG_VERBOSE, K_SMALLTOGGLE, {bar.right - cw - S(12) - vw, bar.top, bar.right - cw - S(12), bar.bottom}, L"Verbose");
				v.val = &verbose;
				RECT lr = {m, ly + S(34), W_ - m, ly + logH() - S(4)};
				const bool wasHidden = !IsWindowVisible(eLog);
				SetWindowPos(eLog, nullptr, lr.left + S(10), lr.top + S(6), lr.right - lr.left - S(16), lr.bottom - lr.top - S(12), SWP_NOZORDER | SWP_NOACTIVATE | SWP_SHOWWINDOW);
				if (wasHidden) { const int n = GetWindowTextLengthW(eLog); SendMessageW(eLog, EM_SETSEL, n, n); SendMessageW(eLog, EM_SCROLLCARET, 0, 0); }
				add(ID_NONE, K_FIELD, lr);
			} else ShowWindow(eLog, SW_HIDE);
		}

		// ---- footer -------------------------------------------------------
		{
			const int fy = H_ - footerH() + S(14), fh = S(36);
			const std::wstring ct = busy ? L"Cancel" : user.copy_texs_to_path ? L"Copy textures" : (user.merge_inputs && files.size() > 1) ? L"Merge" : L"Convert";
			const int cw = button_w(ct, true) + S(16);
			Item& c = add(ID_CONVERT, busy ? K_BUTTON : K_PRIMARY, {W_ - m - cw, fy, W_ - m, fy + fh}, ct, busy ? gfx::IC_STOP : gfx::IC_PLAY);
			c.enabled = busy || !files.empty();
			const int ow = button_w(L"Open folder", true);
			Item& o = add(ID_OPENDIR, K_BUTTON, {W_ - m - cw - S(8) - ow, fy, W_ - m - cw - S(8), fy + fh}, L"Open folder", gfx::IC_FOLDER_OPEN);
			o.enabled = std::any_of(files.begin(), files.end(), [](const Entry& e) { return !e.output.empty(); }) || (customOut && !user.output_dir.empty());
		}
		rowH = S(50);
		clamp_scroll();
		if (focus >= (int)items.size()) focus = -1;
	}

	// ---------------------------------------------------------- paint ----
	void draw_button(const Item& it, int idx) {
		const theme::Palette& p = *pal;
		RectF r = gfx::rf(it.rc);
		const bool h = idx == hot && it.enabled, pr = idx == pressed && it.enabled;
		const float rad = Sf(5);
		Color fill, txt, bord;
		if (it.kind == K_PRIMARY) {
			fill = !it.enabled ? p.disabled : pr ? p.accentPress : h ? p.accentHover : p.accent;
			txt = !it.enabled ? p.card : p.accentText; bord = fill;
		} else {
			fill = pr ? p.ctrlPress : h ? p.ctrlHover : p.ctrlFill;
			txt = it.enabled ? p.text : p.disabled; bord = p.ctrlBorder;
		}
		cv.round_rect(r, rad, fill);
		if (it.kind != K_PRIMARY) cv.round_rect_stroke(r, rad, Sf(1), bord);
		SIZE z = cv.measure(it.text.c_str(), fBody);
		const int iw = it.icon != gfx::IC_NONE ? S(22) : 0;
		int x = it.rc.left + (it.rc.right - it.rc.left - z.cx - iw) / 2;
		if (iw) cv.icon(it.icon, (float)x + Sf(8), (r.y + r.h / 2), Sf(14), txt);
		RECT tr = {x + iw, it.rc.top, it.rc.right, it.rc.bottom};
		cv.text(it.text.c_str(), tr, it.kind == K_PRIMARY ? fBold : fBody, txt, DT_SINGLELINE | DT_VCENTER | DT_LEFT);
	}

	void draw_toggle_switch(int x, int cy, bool on, bool enabled, bool hover) {
		const theme::Palette& p = *pal;
		const float w = Sf(40), h = Sf(20);
		RectF r = {(float)x, (float)cy - h / 2, w, h};
		if (on) {
			cv.round_rect(r, h / 2, enabled ? (hover ? p.accentHover : p.accent) : p.disabled);
			cv.circle(r.x + w - h / 2, (float)cy, Sf(hover ? 7 : 6), enabled ? p.accentText : p.card);
		} else {
			cv.round_rect(r, h / 2, hover && enabled ? p.ctrlHover : p.ctrlFill);
			cv.round_rect_stroke(r, h / 2, Sf(1), enabled ? p.text2 : p.disabled);
			cv.circle(r.x + h / 2, (float)cy, Sf(hover ? 6 : 5), enabled ? p.text2 : p.disabled);
		}
	}

	void draw_item(const Item& it, int idx) {
		const theme::Palette& p = *pal;
		const bool h = idx == hot && it.enabled;
		switch (it.kind) {
		case K_BUTTON: case K_PRIMARY: draw_button(it, idx); break;
		case K_ICON: {
			RectF r = gfx::rf(it.rc);
			if (h) cv.round_rect(r, Sf(5), idx == pressed ? p.ctrlPress : p.ctrlHover);
			cv.icon(it.icon, r.x + r.w / 2, r.y + r.h / 2, Sf(16), p.text);
			break; }
		case K_SEG: {
			RectF r = gfx::rf(it.rc);
			const bool first = idx == 0 || items[idx - 1].group != it.group;
			const bool last = idx + 1 >= (int)items.size() || items[idx + 1].group != it.group;
			if (first) {
				// container spanning the group
				int j = idx; while (j + 1 < (int)items.size() && items[j + 1].group == it.group) j++;
				RectF g = {r.x, r.y, (float)(items[j].rc.right - it.rc.left), r.h};
				cv.round_rect(g, Sf(6), p.ctrlFill);
				cv.round_rect_stroke(g, Sf(6), Sf(1), p.ctrlBorder);
			}
			(void)last;
			RectF in = {r.x + Sf(3), r.y + Sf(3), r.w - Sf(6), r.h - Sf(6)};
			if (it.on) {
				cv.round_rect(in, Sf(4), p.dark ? p.cardHover : p.card);
				cv.round_rect_stroke(in, Sf(4), Sf(1), p.ctrlBorder);
				cv.line(in.x + in.w / 2 - Sf(8), in.y + in.h - Sf(1.5f), in.x + in.w / 2 + Sf(8), in.y + in.h - Sf(1.5f), Sf(3), p.accent);
			} else if (h) cv.round_rect(in, Sf(4), p.ctrlHover);
			const Color c = it.on ? p.text : p.text2;
			if (it.group == 1) cv.icon(it.icon, r.x + r.w / 2, r.y + r.h / 2, Sf(15), c);
			else {
				SIZE z = cv.measure(it.text.c_str(), it.on ? fBold : fBody);
				const bool showIcon = r.w > z.cx + Sf(40);
				const int iw = showIcon ? S(22) : 0;
				int x = it.rc.left + (int)((r.w - z.cx - iw) / 2);
				if (showIcon) cv.icon(it.icon, (float)x + Sf(7), r.y + r.h / 2, Sf(14), c);
				RECT tr = {x + iw, it.rc.top, it.rc.right, it.rc.bottom};
				cv.text(it.text.c_str(), tr, it.on ? fBold : fBody, c, DT_SINGLELINE | DT_VCENTER | DT_LEFT);
			}
			break; }
		case K_TOGGLE: {
			RectF r = gfx::rf(it.rc);
			if (it.val && h) cv.round_rect(r, Sf(6), p.cardHover);
			RECT t1 = {it.rc.left + S(14), it.rc.top + S(10), it.rc.right - S(70), it.rc.top + S(32)};
			RECT t2 = {it.rc.left + S(14), it.rc.top + S(32), it.rc.right - S(70), it.rc.bottom - S(6)};
			cv.text(it.text.c_str(), t1, fBold, it.enabled ? p.text : p.disabled, DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS);
			cv.text(it.sub.c_str(), t2, fSmall, it.warn && it.val && *it.val ? p.warn : p.text2, DT_SINGLELINE | DT_TOP | DT_END_ELLIPSIS);
			if (it.val) draw_toggle_switch(it.rc.right - S(14) - S(40), (it.rc.top + it.rc.bottom) / 2, *it.val, it.enabled, h);
			break; }
		case K_SMALLTOGGLE: {
			draw_toggle_switch(it.rc.left, (it.rc.top + it.rc.bottom) / 2, it.val && *it.val, it.enabled, h);
			RECT t = {it.rc.left + S(48), it.rc.top, it.rc.right, it.rc.bottom};
			cv.text(it.text.c_str(), t, fBody, p.text2, DT_SINGLELINE | DT_VCENTER);
			break; }
		case K_LINK: {
			const Color c = h ? p.accentHover : p.accent;
			int x = it.rc.left;
			if (it.icon != gfx::IC_NONE && it.id != ID_LOG_TOGGLE) {
				RECT tr = it.rc; tr.left = x;
				SIZE z = cv.measure(it.text.c_str(), fBody);
				cv.text(it.text.c_str(), tr, fBody, c, DT_SINGLELINE | DT_VCENTER);
				cv.icon(it.icon, (float)(x + z.cx + S(10)), (it.rc.top + it.rc.bottom) / 2.0f, Sf(11), c);
			} else if (it.id == ID_LOG_TOGGLE) {
				cv.icon(it.icon, (float)x + Sf(8), (it.rc.top + it.rc.bottom) / 2.0f, Sf(13), p.text2);
				RECT tr = it.rc; tr.left = x + S(22);
				cv.text(it.text.c_str(), tr, fBold, h ? p.text : p.text2, DT_SINGLELINE | DT_VCENTER);
			} else {
				cv.text(it.text.c_str(), it.rc, fBody, h ? p.text : p.text2, DT_SINGLELINE | DT_VCENTER | DT_CENTER);
			}
			break; }
		case K_FIELD: {
			if (it.id == ID_LIST) break;
			RectF r = gfx::rf(it.rc);
			cv.round_rect(r, Sf(5), it.enabled ? p.field : p.card);
			cv.round_rect_stroke(r, Sf(5), Sf(1), p.fieldBorder);
			break; }
		}
		if (idx == focus && it.enabled && GetFocus() == hwnd) {
			RectF r = gfx::rf(it.rc);
			cv.round_rect_stroke({r.x - Sf(2), r.y - Sf(2), r.w + Sf(4), r.h + Sf(4)}, Sf(7), Sf(2), p.focusRing);
		}
	}

	void draw_list() {
		const theme::Palette& p = *pal;
		cv.clip(&listRc);
		if (files.empty()) {
			RectF d = gfx::rf(dropRc);
			cv.dashed_round_rect(d, Sf(8), Sf(1.5f), Sf(6), p.text3);
			const float cx = d.x + d.w / 2, cy = d.y + d.h / 2 - Sf(28);
			cv.circle(cx, cy, Sf(26), p.selFill);
			cv.icon(gfx::IC_DROP, cx, cy, Sf(24), p.accent);
			RECT t1 = {dropRc.left + S(12), (int)(cy + Sf(36)), dropRc.right - S(12), (int)(cy + Sf(60))};
			cv.text(L"Drop models or folders here", t1, fBold, p.text, DT_SINGLELINE | DT_CENTER | DT_VCENTER);
			RECT t2 = {dropRc.left + S(12), t1.bottom, dropRc.right - S(12), t1.bottom + S(40)};
			cv.text(L".xps  .mesh  .mesh.ascii  .pmx  .obj  .smd  .3ds  .yobj\nor use Add files (Ctrl+O)", t2, fSmall, p.text2, DT_CENTER | DT_WORDBREAK);
			cv.clip(nullptr);
			return;
		}
		const int x0 = listRc.left, x1 = listRc.right - S(8);
		for (size_t i = 0; i < files.size(); i++) {
			const int y = listRc.top + (int)i * rowH - listScroll;
			if (y + rowH < listRc.top || y > listRc.bottom) continue;
			const Entry& e = files[i];
			RectF rr = {(float)x0 + Sf(2), (float)y + Sf(2), (float)(x1 - x0) - Sf(4), (float)rowH - Sf(4)};
			if (e.sel) cv.round_rect(rr, Sf(5), p.selFill);
			else if ((int)i == hotRow) cv.round_rect(rr, Sf(5), p.cardHover);
			if (e.sel) cv.round_rect({rr.x, rr.y + rr.h * 0.25f, Sf(3), rr.h * 0.5f}, Sf(1.5f), p.accent);
			const float icx = (float)x0 + Sf(24), icy = (float)y + rowH / 2.0f;
			switch (e.st) {
			case FS_PENDING: cv.icon(gfx::IC_FILE, icx, icy, Sf(18), p.text2); break;
			case FS_RUNNING: cv.icon(gfx::IC_SPINNER, icx, icy, Sf(18), p.accent, spin); break;
			case FS_OK: cv.icon(gfx::IC_CHECK_CIRCLE, icx, icy, Sf(18), p.ok); break;
			case FS_FAIL: cv.icon(gfx::IC_ERROR_CIRCLE, icx, icy, Sf(18), p.err); break;
			}
			const std::wstring name = W(filenameFromPath(e.path));
			const std::wstring dir = W(getFilenamePath(e.path));
			const int infoW = e.info.empty() ? 0 : std::min<int>((x1 - x0) / 2, cv.measure(e.info.c_str(), fSmall).cx + S(4));
			RECT t1 = {x0 + S(44), y + S(7), x1 - S(10) - infoW - S(8), y + rowH / 2 + S(1)};
			cv.text(name.c_str(), t1, fBold, p.text, DT_SINGLELINE | DT_BOTTOM | DT_END_ELLIPSIS);
			RECT t2 = {x0 + S(44), y + rowH / 2 + S(1), x1 - S(10), y + rowH - S(6)};
			cv.text(dir.c_str(), t2, fSmall, p.text3, DT_SINGLELINE | DT_TOP | DT_PATH_ELLIPSIS);
			if (infoW) {
				RECT t3 = {x1 - S(10) - infoW, y + S(7), x1 - S(10), y + rowH / 2 + S(1)};
				cv.text(e.info.c_str(), t3, fSmall, e.st == FS_FAIL ? p.err : p.text2, DT_SINGLELINE | DT_BOTTOM | DT_RIGHT | DT_END_ELLIPSIS);
			}
		}
		// scrollbar
		const int total = (int)files.size() * rowH, view = listRc.bottom - listRc.top;
		if (total > view) {
			const float th = std::max<float>(Sf(24), (float)view * view / total);
			const float ty = listRc.top + (float)(view - th) * listScroll / (total - view);
			cv.round_rect({(float)listRc.right - Sf(6), ty, Sf(3), th}, Sf(1.5f), p.scroll);
		}
		cv.clip(nullptr);
	}

	void paint(HDC dc) {
		const theme::Palette& p = *pal;
		RECT cr; GetClientRect(hwnd, &cr);
		cv.resize(dc, cr.right, cr.bottom);
		cv.clip(nullptr);
		cv.clear(p.bg);
		const int m = S(16);

		// header
		if (appIcon) DrawIconEx(cv.dc(), m, m, appIcon, S(32), S(32), 0, nullptr, DI_NORMAL);
		RECT tt = {m + S(44), m - S(2), cr.right / 2, m + S(20)};
		cv.text(kAppName, tt, fTitle, p.text, DT_SINGLELINE | DT_VCENTER);
		RECT ts = {m + S(44), m + S(19), cr.right / 2 + S(120), m + S(36)};
		std::wstring sub = std::wstring(L"XNALara / XPS and friends to MikuMikuDance PMX   \x00B7   v") + kVersion;
		cv.text(sub.c_str(), ts, fSmall, p.text2, DT_SINGLELINE | DT_VCENTER);

		// cards
		const int top = m + S(48);
		const int bottom = cr.bottom - footerH() - logH() - S(8);
		const int split = m + (cr.right - 2 * m) * 52 / 100;
		for (RECT c : {RECT{m, top, split - S(6), bottom}, RECT{split + S(6), top, cr.right - m, bottom}}) {
			RectF r = gfx::rf(c);
			cv.round_rect({r.x, r.y + Sf(1), r.w, r.h}, Sf(8), p.dark ? gfx::argb(0x60, 0x000000) : gfx::argb(0x10, 0x000000));
			cv.round_rect(r, Sf(8), p.card);
			cv.round_rect_stroke(r, Sf(8), Sf(1), p.cardBorder);
		}
		// files card title
		{
			RECT t = {m + S(16), top + S(12), m + S(200), top + S(44)};
			std::wstring ft = L"Files";
			cv.text(ft.c_str(), t, fBold, p.text, DT_SINGLELINE | DT_VCENTER);
			if (!files.empty()) {
				SIZE z = cv.measure(ft.c_str(), fBold);
				std::wstring n = fmt_num((unsigned long)files.size());
				SIZE nz = cv.measure(n.c_str(), fSmall);
				RectF b = {(float)t.left + z.cx + Sf(8), (float)(t.top + t.bottom) / 2 - Sf(9), (float)nz.cx + Sf(14), Sf(18)};
				cv.round_rect(b, Sf(9), p.selFill);
				RECT nr = {(int)b.x, (int)b.y, (int)(b.x + b.w), (int)(b.y + b.h)};
				cv.text(n.c_str(), nr, fSmall, p.text, DT_SINGLELINE | DT_VCENTER | DT_CENTER);
			}
		}
		draw_list();

		// log panel background
		if (logOpen) {
			const int ly = cr.bottom - footerH() - logH();
			RectF r = {(float)m, (float)ly + Sf(34), (float)(cr.right - 2 * m), (float)logH() - Sf(38)};
			cv.round_rect(r, Sf(6), p.field);
		}

		for (size_t i = 0; i < items.size(); i++) draw_item(items[i], (int)i);

		// footer status + progress
		{
			const int fy = cr.bottom - footerH() + S(14), fh = S(36);
			int right = cr.right - m;
			for (const Item& it : items) if (it.id == ID_OPENDIR) right = it.rc.left - S(16);
			RECT st = {m + S(4), fy, right, fy + fh / 2 + S(2)};
			if (busy) {
				std::wstring s = L"Converting " + std::to_wstring(progIndex + 1) + L" of " + std::to_wstring(progTotal) + L"  \x00B7  " + progStage;
				cv.text(s.c_str(), st, fBody, p.text, DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS);
				RectF bar = {(float)m + Sf(4), (float)fy + fh / 2 + Sf(8), (float)(right - m - S(4)), Sf(4)};
				cv.round_rect(bar, Sf(2), p.ctrlBorder);
				const float frac = progTotal ? std::min(1.0f, ((float)progIndex + (progStage == L"writing" ? 0.6f : 0.15f)) / (float)progTotal) : 0.0f;
				cv.round_rect({bar.x, bar.y, std::max(bar.h, bar.w * frac), bar.h}, Sf(2), p.accent);
			} else {
				RECT s2 = {m + S(4), fy, right, fy + fh};
				const Color sc = statusKind == ST_OK ? p.ok : statusKind == ST_WARN ? p.warn : statusKind == ST_ERR ? p.err : p.text2;
				cv.text(status.c_str(), s2, fBody, sc, DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS);
			}
		}
		cv.blit(dc, 0, 0, cr.right, cr.bottom);
	}

	// ---------------------------------------------------------- list -----
	void clamp_scroll() {
		const int total = (int)files.size() * std::max(rowH, 1), view = listRc.bottom - listRc.top;
		listScroll = std::max(0, std::min(listScroll, total - view));
	}
	int row_at(int x, int y) const {
		if (x < listRc.left || x >= listRc.right || y < listRc.top || y >= listRc.bottom || files.empty()) return -1;
		const int r = (y - listRc.top + listScroll) / std::max(rowH, 1);
		return r < (int)files.size() ? r : -1;
	}

	void add_paths(const std::vector<std::wstring>& paths) {
		namespace fs = std::filesystem;
		size_t before = files.size(); int skipped = 0;
		auto push = [&](const std::string& p) {
			for (auto& e : files) if (lcase(e.path) == lcase(p)) return;
			Entry e; e.path = p; files.push_back(e);
		};
		for (const auto& w0 : paths) {
			std::error_code ec;
			const std::wstring w = W(plat::absolute_path(U8(w0)));
			fs::path pp(w);
			if (fs::is_directory(pp, ec)) {
				for (fs::recursive_directory_iterator it(pp, fs::directory_options::skip_permission_denied, ec), end; !ec && it != end; it.increment(ec)) {
					if (!it->is_regular_file(ec)) continue;
					const std::string s = U8(it->path().wstring());
					if (conv::is_supported(s) && lcase(getFilenameType(s)) != ".pmx") push(s);
				}
			} else {
				const std::string s = U8(w);
				if (conv::is_supported(s)) push(s); else skipped++;
			}
		}
		const size_t added = files.size() - before;
		if (added) { user.lastOpenedFile = files.back().path; set_status(fmt_num((unsigned long)added) + (added == 1 ? L" file added" : L" files added")); }
		if (skipped) set_status(std::to_wstring(skipped) + L" unsupported file(s) skipped", ST_WARN);
		relayout();
	}

	// ---------------------------------------------------------- actions --
	void set_status(const std::wstring& s, StatusKind k = ST_NORMAL) { status = s; statusKind = k; InvalidateRect(hwnd, nullptr, FALSE); }

	void relayout() { layout(); InvalidateRect(hwnd, nullptr, FALSE); }

	void browse_files() {
		std::vector<wchar_t> buf(1 << 16, L'\0');
		OPENFILENAMEW ofn = {};
		ofn.lStructSize = sizeof(ofn);
		ofn.hwndOwner = hwnd;
		ofn.lpstrFilter =
			L"All supported\0*.xps;*.mesh;*.ascii;*.pmx;*.obj;*.smd;*.3ds;*.yobj;*.sge\0"
			L"XNALara / XPS (*.xps, *.mesh, *.mesh.ascii)\0*.xps;*.mesh;*.ascii\0"
			L"MikuMikuDance (*.pmx)\0*.pmx\0"
			L"Wavefront OBJ (*.obj)\0*.obj\0"
			L"Valve SMD (*.smd)\0*.smd\0"
			L"3D Studio (*.3ds)\0*.3ds\0"
			L"Yuke's RRXX (*.yobj)\0*.yobj\0"
			L"All files (*.*)\0*.*\0";
		ofn.lpstrFile = buf.data();
		ofn.nMaxFile = (DWORD)buf.size();
		ofn.Flags = OFN_EXPLORER | OFN_FILEMUSTEXIST | OFN_HIDEREADONLY | OFN_ALLOWMULTISELECT | OFN_NOCHANGEDIR;
		std::wstring init;
		if (!user.lastOpenedFile.empty()) { init = W(getFilenamePath(user.lastOpenedFile)); ofn.lpstrInitialDir = init.c_str(); }
		if (!GetOpenFileNameW(&ofn)) return;
		std::vector<std::wstring> parts;
		for (const wchar_t* p = buf.data(); *p; p += wcslen(p) + 1) parts.push_back(p);
		std::vector<std::wstring> out;
		if (parts.size() == 1) out = parts;
		else for (size_t i = 1; i < parts.size(); i++) out.push_back(parts[0] + L"\\" + parts[i]);
		add_paths(out);
	}

	std::wstring pick_folder(const std::wstring& start) {
		std::wstring res;
		IFileOpenDialog* dlg = nullptr;
		if (SUCCEEDED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dlg)))) {
			DWORD o = 0; dlg->GetOptions(&o); dlg->SetOptions(o | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM);
			if (!start.empty()) {
				IShellItem* si = nullptr;
				if (SUCCEEDED(SHCreateItemFromParsingName(start.c_str(), nullptr, IID_PPV_ARGS(&si)))) { dlg->SetFolder(si); si->Release(); }
			}
			if (SUCCEEDED(dlg->Show(hwnd))) {
				IShellItem* it = nullptr;
				if (SUCCEEDED(dlg->GetResult(&it))) {
					PWSTR p = nullptr;
					if (SUCCEEDED(it->GetDisplayName(SIGDN_FILESYSPATH, &p))) { res = p; CoTaskMemFree(p); }
					it->Release();
				}
			}
			dlg->Release();
		}
		return res;
	}

	void open_text_file(const std::string& rel, const char* header) {
		std::string path = user.resolve(rel);
		if (!plat::file_exists(path)) plat::write_file(path, header, strlen(header));
		const std::wstring w = W(path);
		if ((INT_PTR)ShellExecuteW(hwnd, L"open", w.c_str(), nullptr, nullptr, SW_SHOWNORMAL) <= 32)
			ShellExecuteW(hwnd, L"open", L"notepad.exe", (L"\"" + w + L"\"").c_str(), nullptr, SW_SHOWNORMAL);
	}

	void read_fields() {
		const double sc = bitStringAsFloat(U8(get_text(eScale)));
		user.mesh_scale = sc > 0 ? (float)sc : 1.0f;
		user.texture_save_path = U8(get_text(eTex));
		user.output_dir = customOut ? U8(get_text(eOut)) : std::string();
		user.pmxEditorLocation = U8(get_text(eEditor));
	}

	void open_output_folder() {
		std::string target;
		for (auto& e : files) if (e.sel && !e.output.empty()) target = e.output;
		if (target.empty()) for (auto& e : files) if (!e.output.empty()) target = e.output;
		if (!target.empty() && plat::file_exists(target)) {
			ShellExecuteW(hwnd, nullptr, L"explorer.exe", (L"/select,\"" + W(target) + L"\"").c_str(), nullptr, SW_SHOWNORMAL);
		} else {
			std::string dir = customOut ? user.output_dir : (files.empty() ? "" : getFilenamePath(files[0].path));
			if (!dir.empty()) ShellExecuteW(hwnd, L"open", W(dir).c_str(), nullptr, nullptr, SW_SHOWNORMAL);
		}
	}

	void start() {
		if (busy || files.empty()) return;
		read_fields();
		if (user.copy_texs_to_path && user.texture_save_path.empty()) {
			tab = TAB_TEX; relayout(); SetFocus(eTex);
			set_status(L"Pick a folder for Copy textures only first", ST_WARN);
			return;
		}
		if (customOut && user.output_dir.empty()) {
			tab = TAB_OUT; relayout(); SetFocus(eOut);
			set_status(L"Pick an output folder, or switch Custom output folder off", ST_WARN);
			return;
		}
		if (user.replace_bone_names) user.loadLangTable();
		user.store();
		std::vector<std::string> list;
		for (auto& e : files) { e.st = FS_PENDING; e.info.clear(); e.output.clear(); list.push_back(e.path); }
		busy = true; cancel = false; progIndex = 0; progTotal = list.size(); progStage = L"starting";
		runStart = GetTickCount();
		log_line(pmxlog::Info, "---- converting " + std::to_string(list.size()) + " file(s)");
		pmxlog::set_min_level(verbose ? pmxlog::Debug : pmxlog::Info);
		SetTimer(hwnd, 1, 30, nullptr);
		relayout();
		HWND h = hwnd;
		settings* u = &user;
		std::atomic<bool>* c = &cancel;
		worker = std::thread([h, u, c, list] {
			auto* res = new std::vector<conv::FileResult>();
			*res = conv::run(*u, list, [h](const conv::Progress& p) {
				auto* pp = new conv::Progress(p);
				PostMessageW(h, WM_APP_PROGRESS, 0, (LPARAM)pp);
			}, c);
			PostMessageW(h, WM_APP_DONE, 0, (LPARAM)res);
		});
	}

	void finished(std::vector<conv::FileResult>* res) {
		if (worker.joinable()) worker.join();
		busy = false;
		KillTimer(hwnd, 1);
		int ok = 0, bad = 0;
		std::string lastOut;
		const bool merged = user.merge_inputs && files.size() > 1 && !user.copy_texs_to_path;
		for (auto& e : files) e.st = FS_PENDING;
		for (const auto& r : *res) {
			for (auto& e : files) {
				if (!merged && plat::absolute_path(e.path) != r.input) continue;
				e.st = r.ok ? FS_OK : FS_FAIL;
				e.output = r.output;
				if (r.ok) {
					e.info = user.copy_texs_to_path ? L"textures copied" :
						fmt_num(r.verts) + L" verts \x00B7 " + fmt_num(r.bones) + L" bones \x00B7 " + fmt_num(r.mats) + L" mats";
					if (merged) e.info = L"merged \x00B7 " + e.info;
				} else e.info = W(r.error);
			}
			if (r.ok) { ok++; if (!r.output.empty()) lastOut = r.output; } else bad++;
			if (r.ok) log_line(pmxlog::Info, "ok    " + filenameFromPath(r.input) + (r.output.empty() ? std::string() : " -> " + r.output));
			else log_line(pmxlog::Error, "FAIL  " + filenameFromPath(r.input) + ": " + r.error);
		}
		const double secs = (GetTickCount() - runStart) / 1000.0;
		wchar_t tbuf[32]; swprintf(tbuf, 32, L"%.1f s", secs);
		if (cancel) set_status(L"Cancelled", ST_WARN);
		else if (bad == 0) set_status((merged ? std::wstring(L"Merged ") + fmt_num((unsigned long)files.size()) + L" files" : L"Converted " + fmt_num((unsigned long)ok) + (ok == 1 ? L" file" : L" files")) + L" in " + tbuf, ST_OK);
		else set_status(fmt_num((unsigned long)ok) + L" converted, " + fmt_num((unsigned long)bad) + L" failed  \x00B7  see log", ST_ERR);
		if (bad && !logOpen) logOpen = true;
		delete res;
		relayout();
		if (!cancel && user.launch_pmxeditor_after_conv && !lastOut.empty() && plat::file_exists(user.pmxEditorLocation)) {
			const std::wstring ed = W(user.pmxEditorLocation);
			ShellExecuteW(hwnd, L"open", ed.c_str(), (L"\"" + W(lastOut) + L"\"").c_str(), W(getFilenamePath(user.pmxEditorLocation)).c_str(), SW_SHOWNORMAL);
		}
		if (GetForegroundWindow() != hwnd) {
			FLASHWINFO fi = {sizeof(fi), hwnd, FLASHW_TRAY | FLASHW_TIMERNOFG, 0, 0};
			FlashWindowEx(&fi);
		}
	}

	void log_line(pmxlog::Level l, const std::string& s) {
		if (!eLog) return;
		static const char* tag[] = {"  ", "", "warning: ", "error: "};
		std::wstring w = W(std::string(tag[l]) + s) + L"\r\n";
		int len = GetWindowTextLengthW(eLog);
		if (len > 400000) { SendMessageW(eLog, EM_SETSEL, 0, 200000); SendMessageW(eLog, EM_REPLACESEL, FALSE, (LPARAM)L""); len = GetWindowTextLengthW(eLog); }
		SendMessageW(eLog, EM_SETSEL, len, len);
		SendMessageW(eLog, EM_REPLACESEL, FALSE, (LPARAM)w.c_str());
	}

	void activate(int idx) {
		if (idx < 0 || idx >= (int)items.size()) return;
		Item it = items[idx];
		if (!it.enabled) return;
		switch (it.id) {
		case ID_ADD: browse_files(); break;
		case ID_REMOVE: files.erase(std::remove_if(files.begin(), files.end(), [](const Entry& e) { return e.sel; }), files.end()); relayout(); break;
		case ID_CLEAR: files.clear(); listScroll = 0; set_status(L""); relayout(); break;
		case ID_CONVERT: if (busy) { cancel = true; progStage = L"cancelling"; InvalidateRect(hwnd, nullptr, FALSE); } else start(); break;
		case ID_OPENDIR: open_output_folder(); break;
		case ID_THEME0: case ID_THEME1: case ID_THEME2: user.theme = it.id - ID_THEME0; apply_theme(); relayout(); break;
		case ID_TAB0: case ID_TAB1: case ID_TAB2: case ID_TAB3: tab = (Tab)(it.id - ID_TAB0); relayout(); break;
		case ID_HELP: help_menu(it.rc); break;
		case ID_EDIT_LANG: open_text_file(user.langFileLocation.empty() ? "lang.ini" : user.langFileLocation, ";\n; Bone name table: Japanese<TAB>English, one per line\n;\n"); break;
		case ID_EDIT_PATHS: open_text_file(user.pathSearchTableLocation.empty() ? "paths.ini" : user.pathSearchTableLocation, ";\n; Texture search folders, one per line (sub folders are searched)\n;\n"); break;
		case ID_BROWSE_TEX: { auto f = pick_folder(get_text(eTex)); if (!f.empty()) SetWindowTextW(eTex, f.c_str()); break; }
		case ID_BROWSE_OUT: { auto f = pick_folder(get_text(eOut)); if (!f.empty()) SetWindowTextW(eOut, f.c_str()); break; }
		case ID_BROWSE_EDITOR: {
			wchar_t buf[MAX_PATH * 4] = L"";
			OPENFILENAMEW ofn = {}; ofn.lStructSize = sizeof(ofn); ofn.hwndOwner = hwnd;
			ofn.lpstrFilter = L"PmxEditor (PmxEditor.exe)\0PmxEditor*.exe\0Programs (*.exe)\0*.exe\0";
			ofn.lpstrFile = buf; ofn.nMaxFile = MAX_PATH * 4; ofn.Flags = OFN_FILEMUSTEXIST | OFN_HIDEREADONLY | OFN_NOCHANGEDIR;
			if (GetOpenFileNameW(&ofn)) SetWindowTextW(eEditor, buf);
			break; }
		case ID_LOG_TOGGLE: logOpen = !logOpen; relayout(); break;
		case ID_LOG_CLEAR: SetWindowTextW(eLog, L""); break;
		default:
			if (it.val && !busy) {
				*it.val = !*it.val;
				if (it.id == ID_LOG_VERBOSE) pmxlog::set_min_level(verbose ? pmxlog::Debug : pmxlog::Info);
				if (it.id == ID_COPYTEX && user.copy_texs_to_path) set_status(L"Copy textures only: conversion is skipped while this is on", ST_WARN);
				relayout();
			}
			break;
		}
	}

	void help_menu(const RECT& at) {
		HMENU m = CreatePopupMenu();
		AppendMenuW(m, MF_STRING, 1, L"Watch the usage video");
		AppendMenuW(m, MF_STRING, 2, L"Open settings folder");
		AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
		AppendMenuW(m, MF_STRING, 3, L"About PMX Converter");
		POINT pt = {at.left, at.bottom};
		ClientToScreen(hwnd, &pt);
		const int cmd = TrackPopupMenu(m, TPM_RETURNCMD | TPM_RIGHTBUTTON, pt.x, pt.y, 0, hwnd, nullptr);
		DestroyMenu(m);
		if (cmd == 1) ShellExecuteW(hwnd, L"open", kGuideUrl, nullptr, nullptr, SW_SHOWNORMAL);
		if (cmd == 2) ShellExecuteW(hwnd, L"open", W(user.fpath).c_str(), nullptr, nullptr, SW_SHOWNORMAL);
		if (cmd == 3) {
			std::wstring t = std::wstring(kAppName) + L" " + kVersion +
				L"\n\nConverts XNALara / XNALara Posing Studio models (and OBJ, SMD, 3DS, "
				L"Yuke's YOBJ, PMX) to MikuMikuDance PMX.\n\n"
				L"By Corey Nguyen (mariokart64n).\n"
				L"XPS format notes: johnzero7 (XNALaraMesh).\n"
				L"Unicode handling notes: yumetodo.\n\n"
				L"No third-party libraries. Drag files onto the window or the exe; "
				L"pmxconv-cli.exe does the same from the command line.";
			MessageBoxW(hwnd, t.c_str(), L"About", MB_OK | MB_ICONINFORMATION);
		}
	}

	int focusable_next(int from, int dir) {
		const int n = (int)items.size();
		for (int k = 1; k <= n; k++) {
			int i = ((from < 0 ? (dir > 0 ? -1 : 0) : from) + dir * k + n * 4) % n;
			const Item& it = items[i];
			if (it.enabled && it.kind != K_FIELD && !(it.kind == K_TOGGLE && !it.val)) return i;
		}
		return -1;
	}

	int hit(int x, int y) const {
		POINT p = {x, y};
		for (int i = (int)items.size() - 1; i >= 0; i--) {
			const Item& it = items[i];
			if (it.kind == K_FIELD) continue;
			if (it.kind == K_TOGGLE && !it.val) continue;
			if (PtInRect(&it.rc, p)) return i;
		}
		return -1;
	}

	// ---------------------------------------------------------- window ---
	HWND mk_edit(DWORD extra, const std::wstring& txt) {
		HWND e = CreateWindowExW(0, L"EDIT", txt.c_str(), WS_CHILD | WS_TABSTOP | ES_AUTOHSCROLL | extra, 0, 0, 10, 10, hwnd, nullptr, inst, nullptr);
		SendMessageW(e, WM_SETFONT, (WPARAM)fBody, FALSE);
		return e;
	}

	void create_children() {
		wchar_t sc[32]; swprintf(sc, 32, L"%g", user.mesh_scale);
		eScale = mk_edit(0, sc);
		eTex = mk_edit(0, W(user.texture_save_path));
		eOut = mk_edit(0, W(user.output_dir));
		eEditor = mk_edit(0, W(user.pmxEditorLocation));
		SendMessageW(eTex, EM_SETCUEBANNER, TRUE, (LPARAM)L"Folder to copy textures into");
		SendMessageW(eOut, EM_SETCUEBANNER, TRUE, (LPARAM)L"Output folder");
		SendMessageW(eEditor, EM_SETCUEBANNER, TRUE, (LPARAM)L"Path to PmxEditor.exe");
		eLog = CreateWindowExW(0, L"EDIT", L"", WS_CHILD | WS_VSCROLL | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | ES_NOHIDESEL,
			0, 0, 10, 10, hwnd, nullptr, inst, nullptr);
		SendMessageW(eLog, WM_SETFONT, (WPARAM)fMono, FALSE);
		SendMessageW(eLog, EM_SETLIMITTEXT, 0, 0);
	}

	LRESULT proc(UINT msg, WPARAM wp, LPARAM lp) {
		switch (msg) {
		case WM_CREATE: {
			typedef UINT (WINAPI *GetDpiForWindow_t)(HWND);
			auto gd = (GetDpiForWindow_t)(void*)GetProcAddress(GetModuleHandleW(L"user32.dll"), "GetDpiForWindow");
			if (gd) dpi = gd(hwnd); else { HDC dc = GetDC(hwnd); dpi = GetDeviceCaps(dc, LOGPIXELSX); ReleaseDC(hwnd, dc); }
			if (!dpi) dpi = 96;
			NONCLIENTMETRICSW ncm = {}; ncm.cbSize = sizeof(ncm);
			if (SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof(ncm), &ncm, 0)) face = ncm.lfMessageFont.lfFaceName;
			if (has_font(L"Segoe UI")) face = L"Segoe UI";
			make_fonts();
			appIcon = (HICON)LoadImageW(inst, MAKEINTRESOURCEW(IDI_APP), IMAGE_ICON, 0, 0, LR_DEFAULTSIZE | LR_SHARED);
			create_children();
			customOut = !user.output_dir.empty();
			DragAcceptFiles(hwnd, TRUE);
			apply_theme();
			pmxlog::set_sink([this](pmxlog::Level l, const std::string& s) {
				PostMessageW(hwnd, WM_APP_LOG, (WPARAM)l, (LPARAM)new std::string(s));
			});
			set_status(L"Ready");
			return 0;
		}
		case WM_SIZE: layout(); InvalidateRect(hwnd, nullptr, FALSE); return 0;
		case WM_GETMINMAXINFO: { auto* mm = (MINMAXINFO*)lp; mm->ptMinTrackSize.x = S(860); mm->ptMinTrackSize.y = S(620); return 0; }
		case WM_DPICHANGED: {
			dpi = HIWORD(wp);
			make_fonts();
			RECT* r = (RECT*)lp;
			SetWindowPos(hwnd, nullptr, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE);
			relayout();
			return 0;
		}
		case WM_ERASEBKGND: return 1;
		case WM_PAINT: {
			PAINTSTRUCT ps; HDC dc = BeginPaint(hwnd, &ps);
			paint(dc);
			EndPaint(hwnd, &ps);
			return 0;
		}
		case WM_CTLCOLOREDIT: case WM_CTLCOLORSTATIC: {
			HDC dc = (HDC)wp; HWND c = (HWND)lp;
			const bool en = IsWindowEnabled(c);
			SetTextColor(dc, gfx::cref(c == eLog ? pal->text2 : en ? pal->text : pal->disabled));
			SetBkColor(dc, gfx::cref(en || c == eLog ? pal->field : pal->card));
			return (LRESULT)(en || c == eLog ? brField : brCard);
		}
		case WM_SETTINGCHANGE:
			if (lp && lstrcmpiW((LPCWSTR)lp, L"ImmersiveColorSet") == 0 && user.theme == 0) { apply_theme(); relayout(); }
			return 0;
		case WM_MOUSEMOVE: {
			const int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp);
			const int h = hit(x, y), r = row_at(x, y);
			if (!tracking) { TRACKMOUSEEVENT t = {sizeof(t), TME_LEAVE, hwnd, 0}; TrackMouseEvent(&t); tracking = true; }
			if (h != hot || r != hotRow) { hot = h; hotRow = r; InvalidateRect(hwnd, nullptr, FALSE); }
			SetCursor(LoadCursorW(nullptr, (h >= 0 && items[h].enabled) ? IDC_HAND : IDC_ARROW));
			return 0;
		}
		case WM_SETCURSOR:
			if (LOWORD(lp) == HTCLIENT) return TRUE;
			break;
		case WM_MOUSELEAVE: tracking = false; hot = -1; hotRow = -1; InvalidateRect(hwnd, nullptr, FALSE); return 0;
		case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK: {
			SetFocus(hwnd);
			const int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp);
			pressed = hit(x, y);
			if (pressed >= 0) { SetCapture(hwnd); InvalidateRect(hwnd, nullptr, FALSE); return 0; }
			const int r = row_at(x, y);
			if (r >= 0) {
				if (msg == WM_LBUTTONDBLCLK && !files[r].output.empty()) {
					ShellExecuteW(hwnd, nullptr, L"explorer.exe", (L"/select,\"" + W(files[r].output) + L"\"").c_str(), nullptr, SW_SHOWNORMAL);
					return 0;
				}
				if (wp & MK_SHIFT && lastClickRow >= 0) {
					for (auto& e : files) e.sel = false;
					for (int i = std::min(r, lastClickRow); i <= std::max(r, lastClickRow); i++) files[i].sel = true;
				} else if (wp & MK_CONTROL) files[r].sel = !files[r].sel;
				else { for (auto& e : files) e.sel = false; files[r].sel = true; lastClickRow = r; }
				relayout();
			} else if (PtInRect(&listRc, POINT{x, y})) {
				for (auto& e : files) e.sel = false;
				if (files.empty() && !busy) browse_files();
				relayout();
			}
			return 0;
		}
		case WM_LBUTTONUP: {
			if (GetCapture() == hwnd) ReleaseCapture();
			const int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp);
			const int h = hit(x, y), p = pressed;
			pressed = -1;
			InvalidateRect(hwnd, nullptr, FALSE);
			if (p >= 0 && p == h) { focus = -1; activate(p); }
			return 0;
		}
		case WM_MOUSEWHEEL: {
			POINT pt = {GET_X_LPARAM(lp), GET_Y_LPARAM(lp)}; ScreenToClient(hwnd, &pt);
			if (PtInRect(&listRc, pt)) {
				listScroll -= GET_WHEEL_DELTA_WPARAM(wp) * rowH * 3 / WHEEL_DELTA / 2;
				clamp_scroll();
				InvalidateRect(hwnd, nullptr, FALSE);
			}
			return 0;
		}
		case WM_KEYDOWN: {
			const bool ctrl = GetKeyState(VK_CONTROL) < 0;
			if (wp == VK_TAB) {
				focus = focusable_next(focus, GetKeyState(VK_SHIFT) < 0 ? -1 : 1);
				InvalidateRect(hwnd, nullptr, FALSE);
				return 0;
			}
			if ((wp == VK_SPACE || wp == VK_RETURN) && focus >= 0) { activate(focus); return 0; }
			if (wp == VK_DELETE && !busy) { files.erase(std::remove_if(files.begin(), files.end(), [](const Entry& e) { return e.sel; }), files.end()); relayout(); return 0; }
			if (ctrl && wp == 'A') { for (auto& e : files) e.sel = true; relayout(); return 0; }
			if (ctrl && wp == 'O' && !busy) { browse_files(); return 0; }
			if (wp == VK_F5 || (ctrl && wp == VK_RETURN)) { if (!busy) start(); return 0; }
			if (wp == VK_ESCAPE && busy) { cancel = true; return 0; }
			break;
		}
		case WM_SETFOCUS: case WM_KILLFOCUS: InvalidateRect(hwnd, nullptr, FALSE); return 0;
		case WM_DROPFILES: {
			HDROP d = (HDROP)wp;
			UINT n = DragQueryFileW(d, 0xFFFFFFFF, nullptr, 0);
			std::vector<std::wstring> v;
			for (UINT i = 0; i < n; i++) {
				UINT len = DragQueryFileW(d, i, nullptr, 0);
				std::wstring s(len + 1, L'\0');
				DragQueryFileW(d, i, &s[0], len + 1); s.resize(len);
				v.push_back(s);
			}
			DragFinish(d);
			if (!busy) add_paths(v);
			return 0;
		}
		case WM_TIMER: spin += 0.045f; if (spin > 1) spin -= 1; InvalidateRect(hwnd, &listRc, FALSE); return 0;
		case WM_APP_LOG: {
			std::string* s = (std::string*)lp;
			log_line((pmxlog::Level)wp, *s);
			if ((pmxlog::Level)wp >= pmxlog::Warn && !logOpen) { logOpen = true; relayout(); }
			delete s;
			return 0;
		}
		case WM_APP_PROGRESS: {
			conv::Progress* p = (conv::Progress*)lp;
			progIndex = p->index; progTotal = p->total; progStage = W(p->stage);
			for (auto& e : files) if (e.st == FS_RUNNING) e.st = FS_PENDING;
			for (auto& e : files) if (plat::absolute_path(e.path) == p->file) e.st = FS_RUNNING;
			delete p;
			InvalidateRect(hwnd, nullptr, FALSE);
			return 0;
		}
		case WM_APP_DONE: finished((std::vector<conv::FileResult>*)lp); return 0;
		case WM_CLOSE:
			if (busy) {
				if (MessageBoxW(hwnd, L"A conversion is still running. Cancel it and quit?", kAppName, MB_YESNO | MB_ICONQUESTION) != IDYES) return 0;
				cancel = true;
				if (worker.joinable()) worker.join();
			}
			read_fields();
			user.store();
			DestroyWindow(hwnd);
			return 0;
		case WM_DESTROY:
			pmxlog::set_sink(nullptr);
			if (worker.joinable()) { cancel = true; worker.join(); }
			PostQuitMessage(0);
			return 0;
		}
		return DefWindowProcW(hwnd, msg, wp, lp);
	}

	static LRESULT CALLBACK wndproc(HWND h, UINT m, WPARAM w, LPARAM l) {
		App* a = (App*)GetWindowLongPtrW(h, GWLP_USERDATA);
		if (m == WM_NCCREATE) {
			a = (App*)((CREATESTRUCTW*)l)->lpCreateParams;
			a->hwnd = h;
			SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)a);
		}
		return a ? a->proc(m, w, l) : DefWindowProcW(h, m, w, l);
	}
};

static void enable_dpi_awareness() {
	typedef BOOL (WINAPI *SetCtx_t)(HANDLE);
	auto f = (SetCtx_t)(void*)GetProcAddress(GetModuleHandleW(L"user32.dll"), "SetProcessDpiAwarenessContext");
	if (f && f((HANDLE)-4 /*PER_MONITOR_AWARE_V2*/)) return;
	SetProcessDPIAware();
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, PWSTR, int show) {
	enable_dpi_awareness();
	CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
	theme::apply_menus(theme::system_prefers_dark());

	App* app = new App();
	app->inst = inst;
	app->user.fpath = plat::exe_dir();
	app->user.import();

	WNDCLASSEXW wc = {sizeof(wc)};
	wc.style = CS_DBLCLKS;
	wc.lpfnWndProc = App::wndproc;
	wc.hInstance = inst;
	wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
	wc.hIcon = (HICON)LoadImageW(inst, MAKEINTRESOURCEW(IDI_APP), IMAGE_ICON, 0, 0, LR_DEFAULTSIZE | LR_SHARED);
	wc.hIconSm = (HICON)LoadImageW(inst, MAKEINTRESOURCEW(IDI_APP), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_SHARED);
	wc.lpszClassName = L"pmxconv2";
	RegisterClassExW(&wc);

	// size in physical pixels for the primary monitor's DPI
	HDC sdc = GetDC(nullptr); const int sdpi = GetDeviceCaps(sdc, LOGPIXELSY); ReleaseDC(nullptr, sdc);
	const int ww = MulDiv(1000, sdpi, 96), wh = MulDiv(720, sdpi, 96);
	RECT wa; SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
	const int wx = wa.left + std::max(0, (int)(wa.right - wa.left - ww) / 2), wy = wa.top + std::max(0, (int)(wa.bottom - wa.top - wh) / 2);
	HWND hwnd = CreateWindowExW(0, wc.lpszClassName, kAppName, WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
		wx, wy, std::min(ww, (int)(wa.right - wa.left)), std::min(wh, (int)(wa.bottom - wa.top)), nullptr, nullptr, inst, app);
	if (!hwnd) return 1;
	ShowWindow(hwnd, show);
	UpdateWindow(hwnd);

	// files passed on the command line (drag & drop onto the exe): queue and run
	int argc = 0;
	wchar_t** argv = CommandLineToArgvW(GetCommandLineW(), &argc);
	std::vector<std::wstring> args;
	for (int i = 1; i < argc; i++) args.push_back(argv[i]);
	LocalFree(argv);
	if (!args.empty()) {
		app->add_paths(args);
		if (!app->files.empty()) app->start();
	}

	MSG m;
	while (GetMessageW(&m, nullptr, 0, 0) > 0) {
		// Tab inside an EDIT goes back to our own focus ring
		if (m.message == WM_KEYDOWN && m.wParam == VK_TAB && m.hwnd != hwnd && GetParent(m.hwnd) == hwnd) {
			SetFocus(hwnd);
			continue;
		}
		if (m.message == WM_KEYDOWN && m.wParam == VK_RETURN && m.hwnd != hwnd && GetParent(m.hwnd) == hwnd) {
			SetFocus(hwnd);
			continue;
		}
		TranslateMessage(&m);
		DispatchMessageW(&m);
	}
	delete app;
	CoUninitialize();
	return 0;
}
