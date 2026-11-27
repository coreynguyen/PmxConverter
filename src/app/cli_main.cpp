// pmxconv-cli - command line front end.
//
//   pmxconv-cli [options] file [file ...]
//
// Options keep the 1.x spelling (-MSCALE 1.5, -USELANG 1, ...) so old batch
// files keep working; GNU style (--scale=1.5, --rename-bones) also works.
#include "convert.h"
#include "../core/pmx_mesh.h"
#include "../core/platform.h"

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#include <shellapi.h>
#endif

static const char* kVersion = "2.0.0";

static void usage() {
	std::printf(
		"pmxconv %s - XNALara/XPS (and friends) to MikuMikuDance PMX converter\n\n"
		"usage: pmxconv-cli [options] <file> [file ...]\n\n"
		"inputs : .xps .mesh .mesh.ascii .pmx .obj .smd .3ds .yobj .sge\n"
		"output : <name>_new.pmx next to the input (or in -o DIR)\n\n"
		"options (1.x names in brackets, booleans take 0/1):\n"
		"  -o, --out DIR          write outputs to DIR\n"
		"  --scale N              mesh scale              [-MSCALE]\n"
		"  --rename-bones         english -> japanese     [-USELANG]\n"
		"  --cull-bones           remove unused bones     [-CULLBONES]\n"
		"  --reduce-weights       drop weak influences    [-OPTWEIGHTS]\n"
		"  --weld                 weld vertices (exp.)    [-OPTVERTS]\n"
		"  --hide-meshes          hide XPS hidden meshes  [-HIDEMESHES]\n"
		"  --flip-uv              flip V                  [-FLIPUVS]\n"
		"  --fix-paths            repair texture paths    [-FIXPATHS]\n"
		"  --merge                merge all inputs        [-MERGEFILES]\n"
		"  --copy-textures DIR    copy textures only      [-COPYTEXS 1 -TEXSAVEPATH DIR]\n"
		"  --lang FILE            bone name table         [-LANGFILE]\n"
		"  --paths FILE           texture search paths    [-SEARCHPATHS]\n"
		"  --no-overwrite         never replace existing outputs\n"
		"  --no-settings          ignore settings.ini next to the exe\n"
		"  -v, --verbose          debug log\n"
		"  -q, --quiet            errors only\n"
		"  -h, --help             this text\n", kVersion);
}

static bool truthy(const std::string& v) {
	const std::string u = ucase(trim(v));
	return u == "1" || u == "T" || u == "TRUE" || u == "Y" || u == "YES" || u == "ON";
}

static int run_cli(std::vector<std::string> args) {
	settings user;
	user.fpath = plat::exe_dir();
	bool use_ini = true;
	for (const auto& a : args) if (a == "--no-settings") use_ini = false;
	if (use_ini) user.import();
	else { user.iniFileLocation.clear(); user.loadLangTable(); }

	std::vector<std::string> files;
	for (size_t i = 0; i < args.size(); i++) {
		const std::string a = args[i];
		const std::string U = ucase(a);
		auto next = [&](std::string& dst) -> bool {
			if (i + 1 >= args.size()) { std::fprintf(stderr, "missing value for %s\n", a.c_str()); return false; }
			dst = args[++i]; return true;
		};
		std::string v;
		// --opt=value form
		std::string key = a, inl;
		const size_t eq = a.find('=');
		const bool has_inl = a.rfind("--", 0) == 0 && eq != std::string::npos;
		if (has_inl) { key = a.substr(0, eq); inl = a.substr(eq + 1); }
		auto val = [&](std::string& dst) -> bool { if (has_inl) { dst = inl; return true; } return next(dst); };

		if (key == "-h" || key == "--help" || U == "/?") { usage(); return 0; }
		else if (key == "--version") { std::printf("%s\n", kVersion); return 0; }
		else if (key == "-v" || key == "--verbose") pmxlog::set_min_level(pmxlog::Debug);
		else if (key == "-q" || key == "--quiet") pmxlog::set_min_level(pmxlog::Error);
		else if (key == "--no-settings") {}
		else if (key == "-o" || key == "--out") { if (!val(user.output_dir)) return 2; }
		else if (key == "--scale" || U == "-MSCALE") { if (!val(v)) return 2; user.mesh_scale = (float)bitStringAsFloat(v); if (user.mesh_scale <= 0) user.mesh_scale = 1.0f; }
		else if (key == "--rename-bones") user.replace_bone_names = true;
		else if (key == "--cull-bones") user.remove_unused_bones = true;
		else if (key == "--reduce-weights") user.reduce_vertex_weights = true;
		else if (key == "--weld") user.weld_vertices = true;
		else if (key == "--hide-meshes") user.hide_hidden_meshes = true;
		else if (key == "--flip-uv") user.flipUV = true;
		else if (key == "--fix-paths") user.repair_filepaths = true;
		else if (key == "--merge") user.merge_inputs = true;
		else if (key == "--no-overwrite") user.overwrite_output = false;
		else if (key == "--copy-textures") { if (!val(user.texture_save_path)) return 2; user.copy_texs_to_path = true; }
		else if (key == "--lang" || U == "-LANGFILE") { if (!val(user.langFileLocation)) return 2; user.loadLangTable(); }
		else if (key == "--paths" || U == "-SEARCHPATHS") { if (!val(user.pathSearchTableLocation)) return 2; }
		else if (U == "-TEXSAVEPATH") { if (!next(user.texture_save_path)) return 2; }
		else if (U == "-PMXEDITOREXE") { if (!next(user.pmxEditorLocation)) return 2; }
		else if (U == "-LASTOPENED") { if (!next(v)) return 2; }
		else if (U == "-USELANG")     { if (!next(v)) return 2; user.replace_bone_names = truthy(v); }
		else if (U == "-CULLBONES")   { if (!next(v)) return 2; user.remove_unused_bones = truthy(v); }
		else if (U == "-MERGEFILES")  { if (!next(v)) return 2; user.merge_inputs = truthy(v); }
		else if (U == "-OPTWEIGHTS")  { if (!next(v)) return 2; user.reduce_vertex_weights = truthy(v); }
		else if (U == "-HIDEMESHES")  { if (!next(v)) return 2; user.hide_hidden_meshes = truthy(v); }
		else if (U == "-OPTVERTS")    { if (!next(v)) return 2; user.weld_vertices = truthy(v); }
		else if (U == "-FLIPUVS")     { if (!next(v)) return 2; user.flipUV = truthy(v); }
		else if (U == "-RUNPMXEDITOR"){ if (!next(v)) return 2; }
		else if (U == "-FIXPATHS")    { if (!next(v)) return 2; user.repair_filepaths = truthy(v); }
		else if (U == "-COPYTEXS")    { if (!next(v)) return 2; user.copy_texs_to_path = truthy(v); }
		else if (!a.empty() && a[0] == '-' && !plat::file_exists(a)) {
			std::fprintf(stderr, "unknown option %s (try --help)\n", a.c_str()); return 2;
		}
		else {
			std::string f = a;
			if (!plat::file_exists(f) && plat::file_exists(user.fpath + f)) f = user.fpath + f;
			if (!plat::file_exists(f)) { std::fprintf(stderr, "not found: %s\n", a.c_str()); continue; }
			files.push_back(f);
		}
	}
	if (files.empty()) { usage(); return 2; }

	auto results = conv::run(user, files, [](const conv::Progress& p) {
		pmxlog::dbg() << "[" << (p.index + 1) << "/" << p.total << "] " << p.stage << " " << p.file << std::endl;
	});
	int failed = 0;
	for (const auto& r : results) {
		if (r.ok) {
			pmxlog::info() << "ok    " << filenameFromPath(r.input) << " -> " << (r.output.empty() ? std::string("(textures copied)") : r.output)
				<< "  [" << r.verts << " verts, " << r.faces << " tris, " << r.bones << " bones, " << r.mats << " materials]" << std::endl;
		} else {
			failed++;
			pmxlog::err() << "FAIL  " << filenameFromPath(r.input) << ": " << r.error << std::endl;
		}
	}
	return failed ? 1 : 0;
}

#ifdef _WIN32
// UTF-8 argv on Windows regardless of the console code page.
int wmain(int argc, wchar_t** wargv) {
	SetConsoleOutputCP(CP_UTF8);
	std::vector<std::string> args;
	for (int i = 1; i < argc; i++) args.push_back(plat::narrow(wargv[i]));
	return run_cli(args);
}
#ifndef _MSC_VER
// MinGW without -municode: fetch the wide command line ourselves.
int main() {
	int argc = 0;
	wchar_t** w = CommandLineToArgvW(GetCommandLineW(), &argc);
	int r = wmain(argc, w);
	LocalFree(w);
	return r;
}
#endif
#else
int main(int argc, char** argv) {
	std::vector<std::string> args(argv + 1, argv + argc);
	return run_cli(args);
}
#endif
