#include "read_binary.h"
#include "platform.h"

#include <cstring>

memory::memory () : pos(0), endian(little_endian) {}
memory::~memory () {}

void memory::fail (uint32_t n) const {
	throw pmx_read_error("unexpected end of data in '" + filenameFromPath(fsource) +
		"' (offset " + std::to_string(pos) + ", need " + std::to_string(n) +
		" bytes, size " + std::to_string(buf.size()) + ")");
	}

std::string memory::getFilepath () {return fsource;}
std::string memory::getPath () {return fpath;}
std::string memory::getFilename () {return fname;}
std::string memory::getFileExt () {return fext;}
unsigned long memory::ftell () {return pos;}
unsigned long memory::size () {return (unsigned long)buf.size();}

void memory::seek (unsigned long offset, unsigned long dir) {
	// 32-bit modular math on purpose: callers do seek(-4, cur).
	const uint32_t off = (uint32_t)offset;
	const uint32_t sz = (uint32_t)buf.size();
	switch (dir) {
		case seekType::set: pos = off; break;
		case seekType::end: pos = sz - off; break;
		case seekType::cur: pos = pos + off; break;
		}
	}

void memory::alignCursor (unsigned long alignment) {
	if (alignment == 0) return;
	seek((unsigned long)((alignment - (pos % alignment)) % alignment), seekType::cur);
	}

bool memory::openFile (std::string filename) {
	close();
	if (!plat::read_file(filename, buf)) {
		pmxlog::warn() << "failed to open '" << filename << "'" << std::endl;
		return false;
		}
	if (buf.empty()) {
		pmxlog::warn() << "file is empty: '" << filename << "'" << std::endl;
		}
	fname = getFilenameFile(filename);
	fpath = getFilenamePath(filename);
	fext = getFilenameType(filename);
	fsource = filename;
	return true;
	}

void memory::setSource (const std::string &filename) {
	fname = getFilenameFile(filename);
	fpath = getFilenamePath(filename);
	fext = getFilenameType(filename);
	fsource = filename;
	}

bool memory::writeFile (std::string filename, size_t wpos, size_t wsize, bool doAppend) {
	if (wpos > buf.size()) return false;
	if (wsize < 1) wsize = buf.size() - wpos;
	if (wpos + wsize > buf.size()) wsize = buf.size() - wpos;
	return plat::write_file(filename, buf.data() + wpos, wsize, doAppend);
	}

void memory::close () {
	std::vector<char>().swap(buf);
	pos = 0;
	endian = little_endian;
	}

void memory::sizeBuffer (size_t memSize) {
	if (memSize > 0) {
		close();
		buf.assign(memSize, 0);
		pos = 0;
		}
	}

std::string memory::readstring (int length, unsigned char term, bool isXNAaraL, bool isWideChar) {
	std::string result;
	if (length < 0) {
		// read until terminator or end of buffer
		while (pos < buf.size()) {
			const unsigned char c = (unsigned char)buf[pos++];
			if (c == term) break;
			result += (char)c;
			}
		return result;
		}
	if (length == 0) return result;
	if (length >= 128 && isXNAaraL) {
		// XNALara 7-bit varint length: low 7 bits + next byte * 128
		const uint32_t hi = readbyte();
		length = (length % 128) + (int)(hi * 128);
		}
	if (isWideChar) {
		need((uint32_t)length * 2);
		std::vector<uint16_t> w;
		for (int i = 0; i < length; ++i) {
			const uint16_t c = (uint16_t)((uint8_t)buf[pos] | ((uint8_t)buf[pos + 1] << 8));
			pos += 2;
			if (c == 0) { pos += (uint32_t)(length - i - 1) * 2; break; }
			w.push_back(c);
			}
		return plat::utf16_to_utf8(w.data(), w.size());
		}
	need((uint32_t)length);
	bool term_hit = false;
	for (int i = 0; i < length; ++i) {
		const char c = buf[pos++];
		if (c == 0) term_hit = true;
		if (!term_hit) result += c;
		}
	return result;
	}

std::string memory::readline () {
	const uint32_t start = pos;
	const uint32_t sz = (uint32_t)buf.size();
	while (pos < sz && buf[pos] != 0x0A && buf[pos] != 0x0D) pos++;
	std::string line;
	if (pos > start) line.assign(&buf[start], pos - start);
	// swallow the whole run of CR/LF (blank lines are skipped; the ascii
	// importers depend on this)
	while (pos < sz && (buf[pos] == 0x0A || buf[pos] == 0x0D)) pos++;
	return line;
	}

unsigned int memory::readbyte () {
	need(1);
	return (uint8_t)buf[pos++];
	}

unsigned short memory::readshort () {
	need(2);
	const uint8_t* p = (const uint8_t*)&buf[pos];
	pos += 2;
	return endian == little_endian ? (unsigned short)(p[0] | (p[1] << 8))
	                               : (unsigned short)(p[1] | (p[0] << 8));
	}

unsigned long memory::readlong () {
	need(4);
	const uint8_t* p = (const uint8_t*)&buf[pos];
	pos += 4;
	uint32_t v = endian == little_endian
		? (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24)
		: (uint32_t)p[3] | ((uint32_t)p[2] << 8) | ((uint32_t)p[1] << 16) | ((uint32_t)p[0] << 24);
	return (unsigned long)v;
	}

long long memory::readlonglong () {
	need(8);
	const uint8_t* p = (const uint8_t*)&buf[pos];
	pos += 8;
	uint64_t v = 0;
	for (int i = 0; i < 8; i++) {
		const int b = endian == little_endian ? i : 7 - i;
		v |= (uint64_t)p[b] << (8 * i);
		}
	return (long long)v;
	}

float memory::readHalffloat () {
	// IEEE 754 binary16 -> binary32 (handles zero, subnormals, inf/nan)
	const uint16_t h = readshort();
	const uint32_t sign = (uint32_t)(h >> 15) << 31;
	uint32_t exp = (h >> 10) & 0x1F, man = h & 0x3FF, bits;
	if (exp == 0) {
		if (man == 0) bits = sign;
		else {
			exp = 127 - 15 + 1;
			while ((man & 0x400) == 0) { man <<= 1; exp--; }
			man &= 0x3FF;
			bits = sign | (exp << 23) | (man << 13);
			}
		}
	else if (exp == 31) bits = sign | 0x7F800000 | (man << 13);
	else bits = sign | ((exp + 127 - 15) << 23) | (man << 13);
	float f; memcpy(&f, &bits, 4);
	return f;
	}

float memory::readfloat () {
	const uint32_t b = (uint32_t)readlong();
	float r; memcpy(&r, &b, 4);
	return r;
	}

double memory::readdouble () {
	const uint64_t b = (uint64_t)readlonglong();
	double r; memcpy(&r, &b, 8);
	return r;
	}

void memory::writebyte (unsigned char val) {
	room(1);
	buf[pos++] = (char)val;
	}

void memory::writeshort (unsigned short val) {
	room(2);
	if (endian != little_endian) { buf[pos] = (char)(val >> 8); buf[pos + 1] = (char)val; }
	else { buf[pos] = (char)val; buf[pos + 1] = (char)(val >> 8); }
	pos += 2;
	}

void memory::writelong (unsigned long v) {
	room(4);
	const uint32_t val = (uint32_t)v;
	for (int i = 0; i < 4; i++) {
		const int b = endian == little_endian ? i : 3 - i;
		buf[pos + b] = (char)(val >> (8 * i));
		}
	pos += 4;
	}

void memory::writefloat (float val) {
	uint32_t b; memcpy(&b, &val, 4);
	writelong(b);
	}

void memory::writestring (std::string str, unsigned long length, bool isWide) {
	if (isWide) {
		const std::u16string w = plat::utf8_to_utf16(str);
		if (length > 0) {
			for (unsigned long i = 0; i < length; i++) writeshort(i < w.size() ? (uint16_t)w[i] : 0);
			}
		else if (!w.empty()) {
			for (char16_t c : w) writeshort((uint16_t)c);
			writeshort(0);
			}
		}
	else {
		if (length > 0) {
			for (unsigned long i = 0; i < length; i++) writebyte(i < str.size() ? (unsigned char)str[i] : 0);
			}
		else if (!str.empty()) {
			for (char c : str) writebyte((unsigned char)c);
			writebyte(0);
			}
		}
	}
