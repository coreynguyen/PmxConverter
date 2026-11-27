// convert.h - front-end independent conversion driver shared by the GUI
// and the command line tool.
#ifndef PMXCONV_CONVERT_H
#define PMXCONV_CONVERT_H

#include <atomic>
#include <functional>
#include <string>
#include <vector>

struct settings;

namespace conv {

struct FileResult {
	std::string input;
	std::string output;     // empty on failure / texture-copy mode
	bool ok = false;
	std::string error;
	unsigned long verts = 0, faces = 0, bones = 0, mats = 0, morphs = 0;
	double seconds = 0.0;
};

struct Progress {
	size_t index = 0, total = 0;   // file index being processed
	std::string file;
	std::string stage;             // "reading", "writing", ...
};

using ProgressFn = std::function<void(const Progress&)>;

// Supported input extensions (lower case, with dot). ".ascii" covers
// ".mesh.ascii".
const std::vector<std::string>& input_extensions();
bool is_supported(const std::string& path);

// Default output path for 'input' honoring settings.output_dir and the
// overwrite flag ("<name>_new.pmx", "<first>_merged.pmx" when merging).
std::string output_path_for(const settings& user, const std::string& input, bool merged);

// Runs the job described by 'user' (merge / copy textures / per file).
// Never throws; per-file errors land in the results.
std::vector<FileResult> run(settings& user, const std::vector<std::string>& files,
                            const ProgressFn& progress = nullptr,
                            const std::atomic<bool>* cancel = nullptr);

} // namespace conv

#endif
