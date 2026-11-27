// platform.h - the only place the core touches the OS.
// All strings in the core are UTF-8. Paths are UTF-8 and converted to
// UTF-16 at the boundary on Windows.
#ifndef PMXCONV_PLATFORM_H
#define PMXCONV_PLATFORM_H

#include <cstdint>
#include <string>
#include <vector>

namespace plat {

// ---- text ----------------------------------------------------------------
// Encode one code point as UTF-8 (invalid / surrogate -> U+FFFD).
std::string    cp_to_utf8(uint32_t cp);
// UTF-8 <-> UTF-16 with surrogate pairs; malformed input -> U+FFFD.
std::u16string utf8_to_utf16(const std::string& s);
std::string    utf16_to_utf8(const std::u16string& s);
std::string    utf16_to_utf8(const uint16_t* p, size_t n);
// Shift-JIS (CP932) -> UTF-8. Windows: MultiByteToWideChar, POSIX: iconv.
std::string    sjis_to_utf8(const std::string& s);
bool           is_ascii(const std::string& s);
bool           is_valid_utf8(const std::string& s);

#ifdef _WIN32
std::wstring   widen(const std::string& utf8);
std::string    narrow(const std::wstring& w);
#endif

// ---- files ---------------------------------------------------------------
bool read_file(const std::string& path, std::vector<char>& out);
// Writes atomically-ish: <path>.tmp then rename over the target.
bool write_file(const std::string& path, const void* data, size_t n, bool append = false);
bool file_exists(const std::string& path);
bool dir_exists(const std::string& path);
bool make_dirs(const std::string& path);
bool copy_file(const std::string& from, const std::string& to, bool overwrite = false);
// Recursive search under 'dir' for a file named 'name' (case-insensitive
// on Windows). Returns full path or "".
std::string find_file_recursive(const std::string& name, const std::string& dir);
std::string absolute_path(const std::string& path);   // "" on failure
std::string exe_path();       // full path to running executable
std::string exe_dir();        // directory incl. trailing separator

} // namespace plat

#endif
