// settings.cpp - user options (settings.ini) and bone name table (lang.ini).
//
// Rewritten in 2026: the old reader upper-cased every line (so saved paths
// came back as C:\USERS\...), read UTF-16 into a 4-byte wchar_t on non-Windows
// targets, checked relative paths with find("/\\") (a literal two-char
// sequence, so it never matched) and spun for 10s on locked files.
#include "pmx_mesh.h"
#include "platform.h"

#include <sstream>
#include <locale>

static const char* kLangHeader =
	";\n; Language Conversion Chart (Japanese, English) separate with a tab\n;\n";
static const char* kPathsHeader =
	";\n; Search Paths for Textures, one folder per line.\n; !Warning: all sub folders are searched!\n;\n";

// Decode a text file to UTF-8 lines: UTF-8 (BOM optional), UTF-16 LE/BE (BOM),
// otherwise Shift-JIS/ANSI if it isn't valid UTF-8.
static bool read_text_lines (const std::string &path, std::vector<std::string> &lines) {
	std::vector<char> raw;
	lines.clear();
	if (!plat::read_file(path, raw)) return false;
	std::string text;
	const unsigned char* b = (const unsigned char*)raw.data();
	const size_t n = raw.size();
	if (n >= 2 && ((b[0] == 0xFF && b[1] == 0xFE) || (b[0] == 0xFE && b[1] == 0xFF))) {
		const bool be = b[0] == 0xFE;
		std::vector<uint16_t> w;
		for (size_t i = 2; i + 1 < n; i += 2) w.push_back(be ? (uint16_t)((b[i] << 8) | b[i + 1]) : (uint16_t)(b[i] | (b[i + 1] << 8)));
		text = plat::utf16_to_utf8(w.data(), w.size());
		}
	else {
		size_t off = (n >= 3 && b[0] == 0xEF && b[1] == 0xBB && b[2] == 0xBF) ? 3 : 0;
		text.assign(raw.begin() + off, raw.end());
		if (!plat::is_valid_utf8(text)) text = plat::sjis_to_utf8(text);
		}
	std::string cur;
	for (char c : text) {
		if (c == '\n' || c == '\r') { if (!cur.empty()) lines.push_back(cur); cur.clear(); }
		else cur += c;
		}
	if (!cur.empty()) lines.push_back(cur);
	return true;
	}

static bool is_absolute (const std::string &p) {
	if (p.size() >= 2 && p[1] == ':') return true;            // C:\...
	if (!p.empty() && (p[0] == '\\' || p[0] == '/')) return true; // \\server or /unix
	return false;
	}

static bool parse_bool (const std::string &v) {
	const std::string u = ucase(trim(v));
	return u == "1" || u == "T" || u == "TRUE" || u == "Y" || u == "YES" || u == "ON";
	}

settings::settings () {
	langFileCount = 0;
	langArray = NULL;
	mesh_scale = 1.0f;
	theme = 0;
	replace_bone_names = false;
	remove_unused_bones = false;
	reduce_vertex_weights = false;
	hide_hidden_meshes = false;
	weld_vertices = false;
	flipUV = false;
	merge_inputs = false;
	launch_pmxeditor_after_conv = false;
	repair_filepaths = false;
	copy_texs_to_path = false;
	overwrite_output = true;
	}

settings::~settings () {
	clear();
	}

void settings::clear () {
	delete[] langArray;
	langArray = NULL;
	langFileCount = 0;
	}

std::string settings::resolve (const std::string &p) const {
	if (p.empty() || is_absolute(p)) return p;
	return fpath + p;
	}

void settings::setParamFromStr (std::string line) {
	line = trim(line);
	if (line.empty() || line[0] == ';' || line[0] == '#') return;
	const size_t eq = line.find('=');
	if (eq == std::string::npos) return;
	const std::string key = ucase(trim(line.substr(0, eq)));
	const std::string val = trim(line.substr(eq + 1));
	if      (key == "LASTOPENED")   lastOpenedFile = val;
	else if (key == "LANGFILE")     langFileLocation = val;
	else if (key == "PMXEDITOREXE") pmxEditorLocation = val;
	else if (key == "TEXSAVEPATH")  texture_save_path = val;
	else if (key == "SEARCHPATHS")  pathSearchTableLocation = val;
	else if (key == "OUTPUTDIR")    output_dir = val;
	else if (key == "MSCALE")       { double d = bitStringAsFloat(val); mesh_scale = (d > 0.0) ? (float)d : 1.0f; }
	else if (key == "THEME")        { theme = (int)bitStringAsInt(val); if (theme < 0 || theme > 2) theme = 0; }
	else if (key == "USELANG")      replace_bone_names = parse_bool(val);
	else if (key == "CULLBONES")    remove_unused_bones = parse_bool(val);
	else if (key == "OPTWEIGHTS")   reduce_vertex_weights = parse_bool(val);
	else if (key == "HIDEMESHES")   hide_hidden_meshes = parse_bool(val);
	else if (key == "FLIPUVS")      flipUV = parse_bool(val);
	else if (key == "OPTVERTS")     weld_vertices = parse_bool(val);
	else if (key == "RUNPMXEDITOR") launch_pmxeditor_after_conv = parse_bool(val);
	else if (key == "FIXPATHS")     repair_filepaths = parse_bool(val);
	else if (key == "COPYTEXS")     copy_texs_to_path = parse_bool(val);
	else if (key == "MERGEFILES")   merge_inputs = parse_bool(val);
	else if (key == "OVERWRITE")    overwrite_output = parse_bool(val);
	}

void settings::checkFileExistsIfNotWrite (std::string &file_path_to_check, std::string &path_verified_at, std::string file_default_path, std::string file_default_msg) {
	path_verified_at = resolve(file_path_to_check);
	if (!doesFileExist(path_verified_at)) {
		if (!file_default_path.empty()) {
			file_path_to_check = file_default_path;
			path_verified_at = resolve(file_path_to_check);
			}
		}
	if (!path_verified_at.empty() && !doesFileExist(path_verified_at)) {
		if (plat::write_file(path_verified_at, file_default_msg.data(), file_default_msg.size())) {
			pmxlog::dbg() << "created " << path_verified_at << std::endl;
			}
		}
	}

bool settings::loadLangTable () {
	clear();
	if (langFileLocation.empty()) langFileLocation = "lang.ini";
	std::string path;
	checkFileExistsIfNotWrite(langFileLocation, path, "lang.ini", kLangHeader);
	std::vector<std::string> lines;
	if (!read_text_lines(path, lines)) {
		pmxlog::warn() << "could not read bone name table '" << path << "'" << std::endl;
		return false;
		}
	std::vector<pmx_lang_str> tbl;
	for (const std::string &l : lines) {
		if (l.empty() || l[0] == ';') continue;
		const size_t t = l.find('\t');
		if (t == std::string::npos) continue;
		pmx_lang_str e;
		e.jpn = trim(l.substr(0, t));
		e.eng = ucase(trim(l.substr(t + 1)));
		if (!e.jpn.empty() && !e.eng.empty()) tbl.push_back(e);
		}
	if (!tbl.empty()) {
		langArray = new pmx_lang_str[tbl.size()];
		for (size_t i = 0; i < tbl.size(); i++) langArray[i] = tbl[i];
		langFileCount = (unsigned long)tbl.size();
		}
	pmxlog::dbg() << "bone name table: " << langFileCount << " entries from " << path << std::endl;
	return true;
	}

void settings::import () {
	if (fpath.empty()) fpath = plat::exe_dir();
	iniFileLocation = fpath + "settings.ini";
	std::vector<std::string> lines;
	if (read_text_lines(iniFileLocation, lines)) {
		for (const std::string &l : lines) setParamFromStr(l);
		}
	else {
		store();	// first run: write defaults
		}
	loadLangTable();
	std::string tex_path;
	if (pathSearchTableLocation.empty()) pathSearchTableLocation = "paths.ini";
	checkFileExistsIfNotWrite(pathSearchTableLocation, tex_path, "paths.ini", kPathsHeader);
	}

void settings::store () {
	if (iniFileLocation.empty()) {
		if (fpath.empty()) fpath = plat::exe_dir();
		iniFileLocation = fpath + "settings.ini";
		}
	std::ostringstream o;
	o.imbue(std::locale::classic());
	o << "; pmxconv settings (UTF-8)\n";
	o << "LASTOPENED=" << lastOpenedFile << "\n";
	o << "LANGFILE=" << langFileLocation << "\n";
	o << "PMXEDITOREXE=" << pmxEditorLocation << "\n";
	o << "OUTPUTDIR=" << output_dir << "\n";
	o << "MSCALE=" << mesh_scale << "\n";
	o << "THEME=" << theme << "\n";
	o << "USELANG=" << replace_bone_names << "\n";
	o << "CULLBONES=" << remove_unused_bones << "\n";
	o << "OPTWEIGHTS=" << reduce_vertex_weights << "\n";
	o << "HIDEMESHES=" << hide_hidden_meshes << "\n";
	o << "OPTVERTS=" << weld_vertices << "\n";
	o << "FLIPUVS=" << flipUV << "\n";
	o << "RUNPMXEDITOR=" << launch_pmxeditor_after_conv << "\n";
	o << "FIXPATHS=" << repair_filepaths << "\n";
	o << "COPYTEXS=" << copy_texs_to_path << "\n";
	o << "MERGEFILES=" << merge_inputs << "\n";
	o << "OVERWRITE=" << overwrite_output << "\n";
	o << "TEXSAVEPATH=" << texture_save_path << "\n";
	o << "SEARCHPATHS=" << pathSearchTableLocation << "\n";
	const std::string s = o.str();
	if (!plat::write_file(iniFileLocation, s.data(), s.size())) {
		pmxlog::warn() << "could not write " << iniFileLocation << std::endl;
		}
	}
