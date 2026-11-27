#ifndef READ_BINARY_H
#define READ_BINARY_H

// memory - in-memory file cursor used by every reader/writer in the core.
//
// Changes vs the 2020 version:
//  * reads are bounds checked and throw pmx_read_error instead of walking
//    off the heap on truncated / hostile files
//  * writes grow the buffer, so an under-estimated sizeOf() can't overflow
//  * file IO goes through plat:: (UTF-8 paths, works for non-ASCII on Windows)
//  * the cursor uses 32-bit modular arithmetic exactly like the original
//    (callers rely on seek(-4, cur) via unsigned wrap)

#include "helper.h"
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

enum seekType {set, end, cur};
enum fileEndian {little_endian, big_endian};

struct pmx_read_error : std::runtime_error {
	explicit pmx_read_error(const std::string& m) : std::runtime_error(m) {}
};

class memory {
private:
	std::vector<char> buf;
	uint32_t pos;
	std::string fname;
	std::string fpath;
	std::string fext;
	std::string fsource;
	inline void need(uint32_t n) const {
		if ((uint64_t)pos + n > buf.size()) fail(n);
	}
	[[noreturn]] void fail(uint32_t n) const;
	inline void room(uint32_t n) {
		if ((uint64_t)pos + n > buf.size()) buf.resize((size_t)pos + n);
	}
public:
	memory ();
	~memory ();
	std::string getFilepath ();
	std::string getPath ();
	std::string getFilename ();
	std::string getFileExt ();
	fileEndian endian;
	unsigned long ftell ();
	unsigned long size ();
	bool eof () const { return pos >= buf.size(); }
	const char* data () const { return buf.data(); }
	void seek (unsigned long offset = 0, unsigned long dir = 0);
	void alignCursor (unsigned long alignment);
	bool openFile (std::string filename);
	void setSource (const std::string &filename);	// path metadata only
	bool writeFile (std::string filename, size_t pos = 0, size_t wsize = 0, bool doAppend = false);
	void close ();
	void sizeBuffer (size_t memSize);
	std::string readstring (int length = -1, unsigned char term = 0, bool isXNAaraL = true, bool isWideChar = false);
	std::string readline ();
	unsigned int readbyte ();
	unsigned short readshort ();
	unsigned long readlong ();
	long long readlonglong ();
	float readHalffloat ();
	float readfloat ();
	double readdouble ();
	void writebyte (unsigned char val);
	void writeshort (unsigned short val);
	void writelong (unsigned long val);
	void writefloat (float val);
	void writestring (std::string str, unsigned long length = 0, bool isWide = false);
	};

#endif // READ_BINARY_H
