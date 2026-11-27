#ifndef HELPER_H
#define HELPER_H

#include <iostream>
#include <sstream>
#include <fstream>
#include <string>
#include <cstring>
#include <cstdint>
#include "log.h"
#include "platform.h"
#include <cmath>
#include <vector>
#include "matrix_4x4.h"



struct color {
	float r;
	float g;
	float b;
	float a;
	color (float c_r = 0.0, float c_g = 0.0, float c_b = 0.0, float c_a = 1.0);
	};

struct p2 {
	float x;
	float y;
	p2 (float p_x = 0.0, float p_y = 0.0);
	float getDistance (p2 point);
	};

struct uv {
	float u;
	float v;
	uv (float p_u = 0.0, float p_v = 0.0);
	};

struct p3 {
	float x;
	float y;
	float z;
	p3 (float p_x = 0.0, float p_y = 0.0, float p_z = 0.0);
	void normalize ();
	p3 cross(p3 crossProd);
	};

struct p4 {
	float x;
	float y;
	float z;
	float w;
	p4 (float p_x = 0.0, float p_y = 0.0, float p_z = 0.0, float p_w = 0.0);
	};

struct weight4 {
	float w1;
	float w2;
	float w3;
	float w4;
	signed long b1;
	signed long b2;
	signed long b3;
	signed long b4;
	};

struct polyface3 {
	unsigned long a;
	unsigned long b;
	unsigned long c;
	polyface3 (float p_a = 0.0, float p_b = 0.0, float p_c = 0.0);
	};





std::string unicode_2_utf8 (uint32_t x);
unsigned long roundToMultiple (unsigned long numToRound, unsigned long multiple);
signed long findIntArrayItem (signed long item, signed long* &arr, signed long arrCount);
void sortIntArray (signed long* &arr, signed long arrCount);
bool getBit (unsigned long val, unsigned char bit);
long floordiv (long num, long den);
unsigned long getpadding (unsigned long num, unsigned long alignment = 16);
std::string ucase(const std::string &s);
std::string lcase(const std::string &s);
std::string rtrim (std::string str);
std::string trim(const std::string &s);
std::string bitIntAsString (double a);
std::string bitIntAsHex(int number, int length);
signed long bitStringAsInt (std::string s);
double bitStringAsFloat (std::string s);
p3 bitStringAsP3 (std::string s);
p4 bitStringAsP4 (std::string s);
color bitStringAsColor (std::string s);
std::string Replace(std::string subject, const std::string& search, const std::string& replace);
std::string padString (std::string str, unsigned int len, std::string pad, bool addToLeft);
std::string filenameFromPath(const std::string &str);
std::string getFilenamePath (const std::string &str);
std::string getFilenameFile(const std::string &str);
std::string getFilenameType (std::string const &path );
bool isPathRelative (std::string &path);
void fixPathSlashes (std::string &path);
std::string getAbsolutePathFromRelative (std::string basePath, std::string relPath);
std::string getRelativePathFromAbsolute (std::string basePath, std::string targetPath);
bool isFileWritable (std::string filename);
bool doesFileExist (std::string fileName);
bool doesFolderExist (std::string dirName_in);
bool makeDir (std::string path);
bool copyFile (std::string existing_filename, std::string target_filename);
std::string runningPath();
class stringArray {
private:
	unsigned long num_elements;
	std::string* tmp;
	bool compareStrings (std::string str1, std::string str2, unsigned int campareMode);
	void dim (std::string* &myArray, unsigned dim_size);
	void copyTo (std::string* &srcArray, unsigned long &srcArraySize, std::string* &desArray);
	void redim (std::string* &myArray, unsigned long &myArraySize, unsigned long dim_size = 0);

public:
	std::string* strArray;
	stringArray ();
	~stringArray ();
	unsigned int count ();
	void free ();
	void size (unsigned long myArraySize);
	void append (std::string item);
	void deleteItem (unsigned long index);
	void insertItem (std::string item, unsigned long index);
	void join (stringArray &mrgArray);
	void filterString (std::string input, std::string delimiter);
	signed long findItem (std::string item);
	void appendIfUnique (std::string item);
	void sort ();
	void print ();
	};

#endif // HELPER_H
