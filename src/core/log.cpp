#include "log.h"

#include <cstdio>
#include <mutex>
#include <streambuf>

namespace pmxlog {

static std::mutex g_mtx;
static Sink g_sink;
static Level g_min = Info;

void set_sink(Sink s) { std::lock_guard<std::mutex> l(g_mtx); g_sink = std::move(s); }
void set_min_level(Level l) { g_min = l; }
Level min_level() { return g_min; }

void write(Level l, const std::string& line) {
	if (l < g_min) return;
	std::lock_guard<std::mutex> lk(g_mtx);
	if (g_sink) { g_sink(l, line); return; }
	static const char* tag[] = {"debug: ", "", "warning: ", "error: "};
	FILE* o = l >= Warn ? stderr : stdout;
	std::fprintf(o, "%s%s\n", tag[l], line.c_str());
	std::fflush(o);
}

namespace {
class LineBuf : public std::streambuf {
public:
	explicit LineBuf(Level l) : lvl(l) {}
protected:
	int_type overflow(int_type c) override {
		if (c == traits_type::eof()) return c;
		if (lvl < g_min) return c;               // cheap drop
		if (c == '\n') { write(lvl, line); line.clear(); }
		else if (c != '\r') line += char(c);
		return c;
	}
	std::streamsize xsputn(const char* s, std::streamsize n) override {
		if (lvl < g_min) return n;
		for (std::streamsize i = 0; i < n; i++) overflow((unsigned char)s[i]);
		return n;
	}
private:
	Level lvl;
	std::string line;
};

struct Streams {
	LineBuf b0{Debug}, b1{Info}, b2{Warn}, b3{Error};
	std::ostream s0{&b0}, s1{&b1}, s2{&b2}, s3{&b3};
};
Streams& tls() { thread_local Streams s; return s; }
}

static thread_local std::string t_error;
void fail(const std::string& reason) { t_error = reason; write(Debug, "fail: " + reason); }
std::string take_error() { std::string e; e.swap(t_error); return e; }

std::ostream& dbg()  { return tls().s0; }
std::ostream& info() { return tls().s1; }
std::ostream& warn() { return tls().s2; }
std::ostream& err()  { return tls().s3; }

} // namespace pmxlog
