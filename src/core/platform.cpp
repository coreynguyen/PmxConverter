#include "platform.h"

#include <cstdio>
#include <cstring>
#include <system_error>
#include <filesystem>

#ifdef _WIN32
  #ifndef WIN32_LEAN_AND_MEAN
  #define WIN32_LEAN_AND_MEAN
  #endif
  #include <windows.h>
#else
  #include <iconv.h>
  #include <unistd.h>
  #include <climits>
#endif

namespace fs = std::filesystem;

namespace plat {

// ---------------------------------------------------------------- text ----
std::string cp_to_utf8(uint32_t cp) {
	std::string o;
	if (cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF)) cp = 0xFFFD;
	if (cp < 0x80) { o += char(cp); }
	else if (cp < 0x800) { o += char(0xC0 | (cp >> 6)); o += char(0x80 | (cp & 0x3F)); }
	else if (cp < 0x10000) {
		o += char(0xE0 | (cp >> 12)); o += char(0x80 | ((cp >> 6) & 0x3F)); o += char(0x80 | (cp & 0x3F));
	} else {
		o += char(0xF0 | (cp >> 18)); o += char(0x80 | ((cp >> 12) & 0x3F));
		o += char(0x80 | ((cp >> 6) & 0x3F)); o += char(0x80 | (cp & 0x3F));
	}
	return o;
}

// Decodes one code point at s[i]; advances i. Malformed -> U+FFFD, i += 1.
static uint32_t next_cp(const std::string& s, size_t& i, bool* bad = nullptr) {
	const unsigned char c = (unsigned char)s[i];
	int n; uint32_t cp, min;
	if (bad) *bad = false;
	if (c < 0x80)                { i++; return c; }
	else if ((c & 0xE0) == 0xC0) { n = 1; cp = c & 0x1F; min = 0x80; }
	else if ((c & 0xF0) == 0xE0) { n = 2; cp = c & 0x0F; min = 0x800; }
	else if ((c & 0xF8) == 0xF0) { n = 3; cp = c & 0x07; min = 0x10000; }
	else { i++; if (bad) *bad = true; return 0xFFFD; }
	if (i + n >= s.size()) { i++; if (bad) *bad = true; return 0xFFFD; }
	for (int k = 1; k <= n; k++) {
		const unsigned char cc = (unsigned char)s[i + k];
		if ((cc & 0xC0) != 0x80) { i++; if (bad) *bad = true; return 0xFFFD; }
		cp = (cp << 6) | (cc & 0x3F);
	}
	i += n + 1;
	if (cp < min || cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF)) { if (bad) *bad = true; return 0xFFFD; }
	return cp;
}

std::u16string utf8_to_utf16(const std::string& s) {
	std::u16string o; o.reserve(s.size());
	for (size_t i = 0; i < s.size();) {
		uint32_t cp = next_cp(s, i);
		if (cp >= 0x10000) { cp -= 0x10000; o += char16_t(0xD800 + (cp >> 10)); o += char16_t(0xDC00 + (cp & 0x3FF)); }
		else o += char16_t(cp);
	}
	return o;
}

std::string utf16_to_utf8(const uint16_t* p, size_t n) {
	std::string o; o.reserve(n);
	for (size_t i = 0; i < n; i++) {
		uint32_t c = p[i];
		if (c >= 0xD800 && c <= 0xDBFF && i + 1 < n && p[i + 1] >= 0xDC00 && p[i + 1] <= 0xDFFF) {
			c = 0x10000 + ((c - 0xD800) << 10) + (p[i + 1] - 0xDC00); i++;
		}
		o += cp_to_utf8(c);
	}
	return o;
}
std::string utf16_to_utf8(const std::u16string& s) {
	return utf16_to_utf8(reinterpret_cast<const uint16_t*>(s.data()), s.size());
}

bool is_ascii(const std::string& s) {
	for (unsigned char c : s) if (c >= 0x80) return false;
	return true;
}
bool is_valid_utf8(const std::string& s) {
	for (size_t i = 0; i < s.size();) {
		bool bad; next_cp(s, i, &bad);
		if (bad) return false;
	}
	return true;
}

#ifdef _WIN32
std::wstring widen(const std::string& u) {
	std::u16string w = utf8_to_utf16(u);
	return std::wstring(w.begin(), w.end());
}
std::string narrow(const std::wstring& w) {
	return utf16_to_utf8(reinterpret_cast<const uint16_t*>(w.data()), w.size());
}
static fs::path P(const std::string& u) { return fs::path(widen(u)); }
static std::string U(const fs::path& p) { return narrow(p.wstring()); }
#else
// The core builds Windows-style paths ("dir\\file"); on POSIX treat '\\' as a
// separator so the same code paths work (test builds, wine-less CI).
static std::string posix(std::string u) { for (char& c : u) if (c == '\\') c = '/'; return u; }
static fs::path P(const std::string& u) { return fs::path(posix(u)); }
static std::string U(const fs::path& p) { return p.string(); }
#endif

std::string sjis_to_utf8(const std::string& s) {
	if (s.empty() || is_ascii(s)) return s;
#ifdef _WIN32
	int n = MultiByteToWideChar(932, 0, s.data(), (int)s.size(), nullptr, 0);
	if (n <= 0) return s;
	std::wstring w(n, L'\0');
	MultiByteToWideChar(932, 0, s.data(), (int)s.size(), &w[0], n);
	return narrow(w);
#else
	iconv_t cd = iconv_open("UTF-8", "CP932");
	if (cd == (iconv_t)-1) cd = iconv_open("UTF-8", "SHIFT_JIS");
	if (cd == (iconv_t)-1) return s;
	std::string in = s, out(s.size() * 4 + 4, '\0');
	char* ip = &in[0]; char* op = &out[0];
	size_t il = in.size(), ol = out.size();
	while (il > 0) {
		if (iconv(cd, &ip, &il, &op, &ol) == (size_t)-1) {
			if (ol < 4) break;
			// skip invalid byte, emit U+FFFD
			ip++; il--; memcpy(op, "\xEF\xBF\xBD", 3); op += 3; ol -= 3;
		}
	}
	iconv_close(cd);
	out.resize(out.size() - ol);
	return out;
#endif
}

// --------------------------------------------------------------- files ----
static FILE* fopen_u8(const std::string& path, const char* mode) {
#ifdef _WIN32
	return _wfopen(widen(path).c_str(), widen(mode).c_str());
#else
	return std::fopen(posix(path).c_str(), mode);
#endif
}

bool read_file(const std::string& path, std::vector<char>& out) {
	out.clear();
	FILE* f = fopen_u8(path, "rb");
	if (!f) return false;
	bool ok = true;
	if (std::fseek(f, 0, SEEK_END) == 0) {
		long long n;
#ifdef _WIN32
		n = _ftelli64(f);
#else
		n = ftello(f);
#endif
		std::fseek(f, 0, SEEK_SET);
		if (n < 0 || n > 0x7FFFFFFFLL) ok = false;
		else {
			out.resize((size_t)n);
			if (n && std::fread(out.data(), 1, (size_t)n, f) != (size_t)n) ok = false;
		}
	} else ok = false;
	std::fclose(f);
	if (!ok) out.clear();
	return ok;
}

bool write_file(const std::string& path, const void* data, size_t n, bool append) {
	if (append) {
		FILE* f = fopen_u8(path, "ab");
		if (!f) return false;
		bool ok = std::fwrite(data, 1, n, f) == n;
		return (std::fclose(f) == 0) && ok;
	}
	const std::string tmp = path + ".tmp";
	FILE* f = fopen_u8(tmp, "wb");
	if (!f) return false;
	bool ok = (n == 0) || std::fwrite(data, 1, n, f) == n;
	ok = (std::fclose(f) == 0) && ok;
	std::error_code ec;
	if (ok) {
		fs::rename(P(tmp), P(path), ec);   // replaces existing on both platforms
		if (ec) ok = false;
	}
	if (!ok) fs::remove(P(tmp), ec);
	return ok;
}

bool file_exists(const std::string& p) {
	if (p.empty()) return false;
	std::error_code ec; return fs::is_regular_file(P(p), ec);
}
bool dir_exists(const std::string& p) {
	if (p.empty()) return false;
	std::error_code ec; return fs::is_directory(P(p), ec);
}
bool make_dirs(const std::string& p) {
	if (p.empty()) return false;
	std::error_code ec;
	fs::create_directories(P(p), ec);
	return dir_exists(p);
}
bool copy_file(const std::string& from, const std::string& to, bool overwrite) {
	std::error_code ec;
	fs::copy_file(P(from), P(to),
		overwrite ? fs::copy_options::overwrite_existing : fs::copy_options::skip_existing, ec);
	return !ec && file_exists(to);
}

static bool name_eq(const std::string& a, const std::string& b) {
#ifdef _WIN32
	if (a.size() != b.size()) return false;
	for (size_t i = 0; i < a.size(); i++) {
		char x = a[i], y = b[i];
		if (x >= 'A' && x <= 'Z') x += 32;
		if (y >= 'A' && y <= 'Z') y += 32;
		if (x != y) return false;
	}
	return true;
#else
	return a == b;
#endif
}

std::string find_file_recursive(const std::string& name, const std::string& dir) {
	std::error_code ec;
	fs::recursive_directory_iterator it(P(dir), fs::directory_options::skip_permission_denied, ec), end;
	for (; !ec && it != end; it.increment(ec)) {
		if (it->is_regular_file(ec) && name_eq(U(it->path().filename()), name))
			return U(it->path());
	}
	return "";
}

std::string absolute_path(const std::string& p) {
	if (p.empty()) return p;
	std::error_code ec;
	fs::path a = fs::absolute(P(p), ec);
	if (ec) return p;
	return U(a.lexically_normal());
}

std::string exe_path() {
#ifdef _WIN32
	std::wstring b(32768, L'\0');
	DWORD n = GetModuleFileNameW(nullptr, &b[0], (DWORD)b.size());
	b.resize(n);
	return narrow(b);
#else
	char b[PATH_MAX]; ssize_t n = readlink("/proc/self/exe", b, sizeof(b) - 1);
	return n > 0 ? std::string(b, (size_t)n) : std::string();
#endif
}
std::string exe_dir() {
	std::string p = exe_path();
	size_t s = p.find_last_of("/\\");
	return s == std::string::npos ? std::string() : p.substr(0, s + 1);
}

} // namespace plat
