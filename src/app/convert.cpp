#include "convert.h"
#include "../core/pmx_mesh.h"
#include "../core/platform.h"

#include <chrono>
#include <exception>

namespace conv {

const std::vector<std::string>& input_extensions() {
	static const std::vector<std::string> e = {
		".xps", ".mesh", ".ascii", ".pmx", ".obj", ".smd", ".3ds", ".yobj", ".sge"
	};
	return e;
}

bool is_supported(const std::string& path) {
	const std::string ext = lcase(getFilenameType(path));
	for (const auto& e : input_extensions()) if (e == ext) return true;
	return false;
}

// "C:\a\generic_item.mesh.ascii" -> "generic_item"; "x.y.xps" -> "x.y"
static std::string base_name(const std::string& path) {
	std::string f = filenameFromPath(path);
	const std::string l = lcase(f);
	auto strip = [&](const char* ext) {
		const size_t n = std::char_traits<char>::length(ext);
		if (l.size() > n && l.compare(l.size() - n, n, ext) == 0) { f.resize(f.size() - n); return true; }
		return false;
	};
	if (!strip(".mesh.ascii")) {
		const size_t d = f.find_last_of('.');
		if (d != std::string::npos && d > 0) f.resize(d);
	}
	return f;
}

std::string output_path_for(const settings& user, const std::string& input, bool merged) {
	std::string dir = user.output_dir.empty() ? getFilenamePath(input) : user.output_dir;
	if (!dir.empty() && dir.back() != '\\' && dir.back() != '/') dir += '\\';
#ifndef _WIN32
	for (char& c : dir) if (c == '\\') c = '/';
#endif
	const std::string stem = base_name(input) + (merged ? "_merged" : "_new");
	std::string out = dir + stem + ".pmx";
	if (!user.overwrite_output) {
		for (int n = 2; plat::file_exists(out) && n < 1000; n++)
			out = dir + stem + " (" + std::to_string(n) + ").pmx";
	}
	return out;
}

static void fill_stats(FileResult& r, const pmxmesh& m) {
	r.verts = m.vertexCount(); r.faces = m.faceCount(); r.bones = m.boneCount();
	r.mats = m.materialCount(); r.morphs = m.morphCount();
}

static double now_s() {
	using namespace std::chrono;
	return duration<double>(steady_clock::now().time_since_epoch()).count();
}

std::vector<FileResult> run(settings& user, const std::vector<std::string>& files_in,
                            const ProgressFn& progress, const std::atomic<bool>* cancel) {
	// absolute paths: texture paths get rebased relative to the output
	std::vector<std::string> files;
	for (const auto& f : files_in) files.push_back(plat::absolute_path(f));
	if (!user.output_dir.empty()) user.output_dir = plat::absolute_path(user.output_dir);
	std::vector<FileResult> results;
	auto cancelled = [&] { return cancel && cancel->load(); };
	pmxlog::take_error();
	auto report = [&](size_t i, const std::string& f, const char* stage) {
		if (progress) { Progress p; p.index = i; p.total = files.size(); p.file = f; p.stage = stage; progress(p); }
	};
	if (files.empty()) return results;

	if (!user.output_dir.empty() && !plat::dir_exists(user.output_dir)) plat::make_dirs(user.output_dir);

	// ---- texture copy mode: no conversion, just gather textures -----------
	if (user.copy_texs_to_path) {
		std::string dest = user.texture_save_path;
		if (dest.empty()) {
			FileResult r; r.error = "Copy Textures is enabled but no destination folder is set";
			results.push_back(r);
			return results;
		}
		fixPathSlashes(dest);
		for (size_t i = 0; i < files.size() && !cancelled(); i++) {
			FileResult r; r.input = files[i];
			const double t0 = now_s();
			report(i, files[i], "copying textures");
			try {
				pmxmesh pmx;
				if (pmx.importToPmxfile(user, files[i])) {
					pmx.copy_textures(dest);
					fill_stats(r, pmx);
					r.ok = true;
				} else { r.error = pmxlog::take_error(); if (r.error.empty()) r.error = "could not read file"; }
				pmx.free();
			} catch (const std::exception& e) { r.error = e.what(); }
			  catch (...) { r.error = "unknown error"; }
			r.seconds = now_s() - t0;
			results.push_back(r);
		}
		return results;
	}

	// ---- merge mode: everything into the first file's name ----------------
	if (user.merge_inputs && files.size() > 1) {
		FileResult r; r.input = files[0];
		const double t0 = now_s();
		try {
			pmxmesh pmx;
			size_t merged = 0;
			for (size_t i = 0; i < files.size() && !cancelled(); i++) {
				report(i, files[i], "reading");
				pmxmesh part;
				try {
					if (!part.importToPmxfile(user, files[i])) {
						const std::string why = pmxlog::take_error();
						pmxlog::warn() << "skipped " << filenameFromPath(files[i]) << (why.empty() ? std::string() : ": " + why) << std::endl;
						part.free();
						continue;
					}
				} catch (const std::exception& e) {
					pmxlog::warn() << filenameFromPath(files[i]) << ": " << e.what() << std::endl;
					part.free();
					continue;
				}
				pmx.merge(part);
				part.free();
				merged++;
			}
			if (cancelled()) r.error = "cancelled";
			else if (merged == 0) r.error = "none of the inputs could be read";
			else {
				report(files.size() - 1, files[0], "writing");
				r.output = output_path_for(user, files[0], true);
				r.ok = pmx.writePMXfile(user, r.output);
				fill_stats(r, pmx);
				if (!r.ok) { r.error = "could not write output"; r.output.clear(); }
			}
			pmx.free();
		} catch (const std::exception& e) { r.error = e.what(); r.output.clear(); }
		  catch (...) { r.error = "unknown error"; r.output.clear(); }
		r.seconds = now_s() - t0;
		results.push_back(r);
		return results;
	}

	// ---- one output per input --------------------------------------------
	for (size_t i = 0; i < files.size(); i++) {
		FileResult r; r.input = files[i];
		if (cancelled()) { r.error = "cancelled"; results.push_back(r); continue; }
		const double t0 = now_s();
		try {
			pmxmesh pmx;
			report(i, files[i], "reading");
			if (pmx.importToPmxfile(user, files[i])) {
				report(i, files[i], "writing");
				r.output = output_path_for(user, files[i], false);
				r.ok = pmx.writePMXfile(user, r.output);
				fill_stats(r, pmx);
				if (!r.ok) { r.error = "could not write output"; r.output.clear(); }
			} else {
				r.error = pmxlog::take_error();
				if (r.error.empty()) r.error = "could not read file";
			}
			pmx.free();
		} catch (const std::exception& e) { r.error = e.what(); r.output.clear(); }
		  catch (...) { r.error = "unknown error"; r.output.clear(); }
		r.seconds = now_s() - t0;
		results.push_back(r);
	}
	return results;
}

} // namespace conv
