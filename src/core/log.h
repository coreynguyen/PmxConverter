// log.h - core logging. The core never pops UI; it reports through here and
// the front end (CLI / GUI) decides what to show.
#ifndef PMXCONV_LOG_H
#define PMXCONV_LOG_H

#include <ostream>
#include <string>
#include <functional>

namespace pmxlog {

enum Level { Debug = 0, Info = 1, Warn = 2, Error = 3 };

// Sink receives complete lines. Default sink: stdout/stderr, Info and above.
using Sink = std::function<void(Level, const std::string&)>;
void set_sink(Sink s);
void set_min_level(Level l);
Level min_level();

// Line-buffered streams; a line is flushed to the sink on '\n'.
// Thread-local so a worker thread can log while the UI thread logs too.
std::ostream& dbg();
std::ostream& info();
std::ostream& warn();
std::ostream& err();

void write(Level l, const std::string& line);

// Failure reason for the current thread, without printing it. The front end
// picks it up with take_error() and shows it next to the file.
void fail(const std::string& reason);
std::string take_error();

} // namespace pmxlog

#endif
