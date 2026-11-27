#include "helper.h"
#include <locale>


color::color (float c_r, float c_g, float c_b, float c_a) {
	r = c_r; g = c_g; b = c_b; a = c_a;
	}


p2::p2 (float p_x, float p_y) {
	x = p_x; y = p_y;
	}

float p2::getDistance (p2 point) {
	return std::sqrt(pow(point.x - x, 2) + pow(point.y - y, 2) * 1.0);
	}

uv::uv (float p_u, float p_v) {
	u = p_u; v = p_v;
	}

p3::p3 (float p_x, float p_y, float p_z) {
	x = p_x; y = p_y; z = p_z;
	}

void p3::normalize () {
	double div = std::sqrt((x * x) + (y * y) + (z * z));
	if (x == 0 && y == 0 && z == 0) {
		x = 1.0f; y = 0.0f; z = 0.0f;
		}
	else {
		x = x / div; y = y / div; z = z / div;
		}
	}

p4::p4 (float p_x, float p_y, float p_z, float p_w) {
	x = p_x; y = p_y;  z = p_z;  w = p_w;
	}

polyface3::polyface3 (float p_a, float p_b, float p_c) {
	a = p_a; b = p_b;  c = p_c;
	}

unsigned long roundToMultiple (unsigned long numToRound, unsigned long multiple) {
	unsigned long remainder = numToRound % multiple;
	if (remainder == 0) {
		return numToRound;
		}
	return (numToRound + multiple - remainder);
	}

signed long findIntArrayItem (signed long item, signed long* &arr, signed long arrCount) {
	signed long index = -1;
	if (arrCount > 0) {
		for (signed int i = 0; i < arrCount; i++) {
			if (arr[i] == item) {
				index = i;
				break;
				}
			}
		}
	return index;
	}

void sortIntArray (signed long* &arr, signed long arrCount) {
	signed long i = 1;
	signed long hold;
	i = arrCount - 1;
	if (i > 0) {
		//arr = new signed long[arrCount];
		while (i > 0) {
			if (arr[i] > arr[i - 1]) {
				hold = arr[i];
				arr[i] = arr[i - 1];
				arr[i - 1] = hold;
				if (i < arrCount - 1) {
					i += 1;
					}
				}
			else {
				i -= 1;
				}
			}
		}
	}

bool getBit (unsigned long val, unsigned char bit) {
	return ((val & ( 1 << bit )) >> bit);
	}

long floordiv (long num, long den) {
	if (0 < (num^den)) {
		return num/den;
		}
	else {
		ldiv_t res = ldiv(num,den);
		return (res.rem)? res.quot-1 : res.quot;
		}
	}

unsigned long getpadding (unsigned long num, unsigned long alignment) {
	return ((alignment-(num % alignment)) % alignment);
	}

std::string ucase(const std::string &s) {
	std::string ret(s.size(), char());
	for (unsigned int i = 0; i < s.size(); ++i) {
		ret[i] = (s[i] <= 'z' && s[i] >= 'a') ? s[i]-('a'-'A') : s[i];
		}
	return ret;
	}

std::string lcase(const std::string &s) {
	std::string ret(s.size(), char());
	for (unsigned int i = 0; i < s.size(); ++i) {
		ret[i] = (s[i] <= 'Z' && s[i] >= 'A') ? s[i]-('A'-'a') : s[i];
		}
	return ret;
	}
/*
std::string rtrim(std::string s, char* t = " \t\n\r\f\v") {
    s.erase(s.find_last_not_of(t) + 1);
    return s;
	}
// trim from beginning of string (left)
std::string ltrim(std::string s, char* t = " \t\n\r\f\v") {
    s.erase(0, s.find_first_not_of(t));
    return s;
	}
// trim from both ends of string (right then left)
std::string trim(std::string s, char* t = " \t\n\r\f\v") {
    return ltrim(rtrim(s, t), t);
	}
*/
std::string rtrim (std::string str) {
	if (str.size() > 0) {
		std::string blank(str.size(), ' ');
		if (str!=blank) {
			int start2 = 0, end2 = str.length() - 1;
			while(isspace(str[start2]) || isspace(str[end2])) {
				if(isspace(str[start2])) {start2++;}
				if(isspace(str[end2])) {end2--;}
				}
			str.erase(0,start2);
			str.erase((end2 - start2) + 1);
			}
		else {str = "UNKNOWN";}
		}
	return str;
	}

std::string trim(const std::string &s) {
	std::string::const_iterator it = s.begin();
	while (it != s.end() && isspace(*it)) {it++;}
	std::string::const_reverse_iterator rit = s.rbegin();
	while (rit.base() != it && isspace(*rit)) {rit++;}
	return std::string(it, rit.base());
	}

std::string bitIntAsString (double a) {
	std::string result = "";
	std::ostringstream temp;
	temp << a;
	if (temp.good ()) {
		result = temp.str();
		}
	return result;
	}

std::string bitIntAsHex(int number, int length = 2) {
	std::string s;
	std::ostringstream temp;
	temp << std::hex << number;
	s = ucase(temp.str());
	s.insert(s.begin(), length - s.length(), '0');
	return ("0x" + s);
	}

signed long bitStringAsInt (std::string s) {
	std::stringstream str(s);
	signed long num = 0;
	size_t i = 0;
	i = s.find("x",0);
	if (i <= s.size()) {
		str << std::hex << "00000000" << s.substr(i + 1,s.size()-(i+1));
		str >> num;
		}
	else {
		str >> num;
		}
	return num;
	}

p3 bitStringAsP3 (std::string s) {
	p3 result;
	result.x = bitStringAsFloat(s.substr(0, s.find(" ")));
	result.y = bitStringAsFloat(s.substr(s.find(" ") + 1, s.find_last_of(" ") - s.find(" ") - 1));
	result.z = bitStringAsFloat(s.substr(s.find_last_of(" ") + 1));
	return result;
	}

p4 bitStringAsP4 (std::string s) {
	p4 result;
	result.x = bitStringAsFloat(s.substr(0, s.find(" ")));
	s = s.substr(s.find(" ") + 1);
	result.y = bitStringAsFloat(s.substr(0, s.find(" ")));
	s = s.substr(s.find(" ") + 1);
	result.z = bitStringAsFloat(s.substr(0, s.find(" ")));
	s = s.substr(s.find(" ") + 1);
	result.w = bitStringAsFloat(s.substr(0, s.find(" ")));
	return result;
	}

std::string Replace(std::string subject, const std::string& search, const std::string& replace) {
	size_t pos = 0;
	while ((pos = subject.find(search, pos)) != std::string::npos) {
		subject.replace(pos, search.length(), replace);
		pos += replace.length();
		}
	return subject;
	}

std::string padString (std::string str, unsigned int len, std::string pad, bool addToLeft = true) {
	std::string temp = str;
	std::string padding = "";
	if (temp.size() > len) {
		temp = temp.substr(0, len);
		}
	if ((len - temp.size()) > 0) {
		for (unsigned int i = 0; i < ((len - temp.size())); i++){
			padding += pad;
			}
		}
	if (addToLeft) {
		return (padding + temp);
		}
	else {
		return (temp + padding);
		}
	}

std::string filenameFromPath(const std::string &str) {
	// filenameFromPath file  -- returns: "myImage.jpg"
	size_t found;
	std::string strt;
	found = str.find_last_of("/\\");
	if (found < str.size()) {
		strt = str.substr(found + 1, -1);
		return strt;
		}
	else {
		return str;
		}
	}

std::string getFilenamePath (const std::string &str) {
	// getFilenamePath file   -- returns: "g:\subdir1\subdir2\"
	size_t found;
	std::string strt;
	found = str.find_last_of("/\\");
	if (found != std::string::npos) {
		strt = str.substr(0, found);
		return (strt + "\\");
		}
	else {
		return "";
		}
	}
std::string getFilenameFile(const std::string &str) {
	// getFilenameFile file   -- returns: "myImage"
	size_t found;
	std::string strt;
	found = str.find_last_of("/\\");
	if (found < str.size()) {
		strt = str.substr(found + 1, -1);
		found = strt.find(".");
		if (found < strt.size()) {
			strt = strt.substr(0, found);
			}
		//return strt;
		}
	else {
		strt = str;
		//return str;
		}
	size_t lastdot = strt.find_last_of(".");
	if (lastdot == std::string::npos) return strt;
	return strt.substr(0, lastdot);
	}
std::string getFilenameType (std::string const &path ) {
	// getFilenameType file -- returns: ".jpg"
	std::string ext;
	size_t dotIdx = path.find_last_of( "." );
	if ( dotIdx != std::string::npos ) {
		size_t dirSepIdx = path.find_last_of( "/\\" );
		if ( dotIdx > dirSepIdx + 1 ) {
			ext = path.substr( dotIdx );
			}
		}
	return ext;
	}
bool isPathRelative (std::string &path) {
	if (path.length() > 1) {
		if (path.substr(0, 2) == "..") {
			return true;
			}
		}
	return false;
	}
void fixPathSlashes (std::string &path) {
	if (path.length() > 0) {
		for (unsigned long i = 0; i < path.length(); i++) {
			if (path[i] == '/') {path[i] = '\\';}
			}
		if (path[path.length() - 1] != '\\') {
			path += "\\";
			}
		}
	}
std::string getAbsolutePathFromRelative (std::string basePath, std::string relPath) {
	size_t i = 0;
	unsigned long b = 0;
	size_t s = 0;

	// check if path valid
	if (relPath.length() < 3 || basePath.length() < 3) {return "";}

	// basically remove all / slashes to make things a bit easier
	// donno if that messes up anything, but ohwell
	// also appends a slash to the end of the string
	fixPathSlashes(basePath);
	fixPathSlashes(relPath);

	// removed the slash from basePath while doing the check
	s = basePath.find_last_of("\\");
	if (s != std::string::npos) {basePath = basePath.substr(0, s);}

	// check the string size again
	if (relPath.length() > 3) {
		// scan for back dir prefix '../'
		while (i < relPath.length()) {
			// if prefix is found, push cursor and count prefixes found
			if (relPath.substr(i, 3) == "..\\") {b++; i+=3;}
			else {
				// if prefix is not found, store remainder of string and break loop
				if (b > 0) {
					relPath = relPath.substr(i, relPath.length() - i);
					}
				i += relPath.length();
				}
			}
		}
	// check if prefixes were found
	if (b > 0) {
		// severe string based on our prefix count
		for (i = 0; i < b; i++) {
			s = basePath.find_last_of("\\");
			if (s != std::string::npos) {basePath = basePath.substr(0, s);}
			}
		}
	// append slashes to end of base path again
	basePath += "\\";
	// assemble new string
	return (basePath + relPath);
	}
std::string getRelativePathFromAbsolute (std::string basePath, std::string targetPath) {
	fixPathSlashes(basePath);
	fixPathSlashes(targetPath);
	size_t s1;
	size_t s2;
	std::string ss1 = basePath;
	std::string ss2 = targetPath;
	std::string sss1;
	std::string sss2;
	std::string commonPath = "";
	unsigned long b = 0;
	do {
		s1 = ss1.find("\\");
		s2 = ss2.find("\\");
		if (s1 != std::string::npos) {
			sss1 = ss1.substr(0, s1);
			ss1 = ss1.substr(s1 + 1, ss1.length() - s1 - 1);
			}
		if (s2 != std::string::npos) {
			sss2 = ss2.substr(0, s2);
			ss2 = ss2.substr(s2 + 1, ss2.length() - s2 - 1);
			}
		if (sss1 == sss2) {
			commonPath += sss1 + "\\";
			b++;
			}
		}
	while (s1 != std::string::npos && s2 != std::string::npos && sss1 == sss2 && ss1.length() > 0 && ss2.length() > 0);
	if (commonPath.length() == 0) {return targetPath;}
	ss1 = basePath.substr(commonPath.length(), basePath.length() - commonPath.length());
	ss2 = "";
	do {
		s1 = ss1.find_last_of("\\");
		if (s1 != std::string::npos) {
			ss1 = ss1.substr(0, s1);
			ss2 += "..\\";
			}
		}
	while (s1 != std::string::npos);
	ss1 = targetPath.substr(commonPath.length(), targetPath.length() - commonPath.length());
    //pmxlog::dbg() << "CommonPath:\t" << commonPath << std::endl;
	return (ss2 + ss1);
	}

std::string unicode_2_utf8 (uint32_t x) {
	return plat::cp_to_utf8(x);
	}

p3 p3::cross (p3 b) {
	// this x b  (the old version overwrote b.x before using it)
	return p3(y * b.z - z * b.y, z * b.x - x * b.z, x * b.y - y * b.x);
	}

double bitStringAsFloat (std::string s) {
	// locale independent, 0.0 on garbage (the old version returned an
	// uninitialised value when parsing failed)
	std::istringstream str(s);
	str.imbue(std::locale::classic());
	double num = 0.0;
	if (!(str >> num)) num = 0.0;
	return num;
	}

color bitStringAsColor (std::string s) {
	// "R G B A" in 0..255. The old version stored G and B swapped.
	std::istringstream str(s);
	str.imbue(std::locale::classic());
	float c[4] = {0.0f, 0.0f, 0.0f, 255.0f};
	for (int i = 0; i < 4 && (str >> c[i]); i++) {}
	return color(c[0] / 255.0f, c[1] / 255.0f, c[2] / 255.0f, c[3] / 255.0f);
	}

bool isFileWritable (std::string filename) {
	// the old version spun for up to 10s waiting on an ifstream; a plain
	// existence check is all the callers actually need
	return plat::file_exists(filename);
	}
bool doesFileExist (std::string fileName) {
	return plat::file_exists(fileName);
	}
bool doesFolderExist (std::string dirName_in) {
	return plat::dir_exists(dirName_in);
	}
bool makeDir (std::string path) {
	return plat::make_dirs(path);
	}
bool copyFile (std::string existing_filename, std::string target_filename) {
	return plat::copy_file(existing_filename, target_filename, false);
	}
std::string runningPath () {
	return plat::exe_path();
	}


bool stringArray::compareStrings (std::string str1, std::string str2, unsigned int campareMode = 0) {
	unsigned int i = 1;
	unsigned int len = 0;
	bool result = false;
	std::string s = " ";
	std::string ss = " ";
	switch (campareMode) {
		case 0: {	// < LessThan
			len = str1.size();
			if (str2.size() > len) {
				len = str2.size();
				}
			if (len > 0) {
				for (i = 0; i < len; i++) {
					s = "";
					ss = "";
					if (i <= str1.size()) {
						s = str1[i];
						}
					if (i <= str2.size()) {
						ss = str2[i];
						}
					if (s != ss) {
						if (s < ss) {
							result = true;
							}
						break;
						}
					}
				}
			break;
			}
		}
	return result;
	}
void stringArray::dim (std::string* &myArray, unsigned dim_size = 0) {
	if (myArray!=NULL) {
		delete[] myArray;
		}
	if (dim_size > 0) {
		myArray = new std::string[dim_size];
		}
	}
void stringArray::copyTo (std::string* &srcArray, unsigned long &srcArraySize, std::string* &desArray) {
	unsigned int i;
	if (srcArraySize > 0) {
		dim(desArray, srcArraySize);
		for (i = 0; i < srcArraySize; i++) {
			desArray[i] = srcArray[i];
			}
		}
	}
void stringArray::redim (std::string* &myArray, unsigned long &myArraySize, unsigned long dim_size) {
	unsigned int i;
	if (dim_size > 0) {
		copyTo(myArray, myArraySize, tmp);
		}
	dim(myArray, dim_size);
	if (dim_size > 0) {
		for (i = 0; i < dim_size; i++) {
			if (i < myArraySize) {
				myArray[i] = tmp[i];
				}
			}
		//delete[] tmp;
		}
	myArraySize = dim_size;
	}


stringArray::stringArray () {
	tmp = NULL;
	strArray = NULL;
	num_elements = 0;
	};
stringArray::~stringArray () {
	if (tmp != NULL) {delete[] tmp;}
	if (strArray != NULL) {delete[] strArray;}
	tmp = NULL;
	strArray = NULL;
	num_elements = 0;
	};
unsigned int stringArray::count () {
	return num_elements;
	}
void stringArray::free () {
	if (tmp != NULL) {
		delete[] tmp;
		}
	if (strArray != NULL) {
		delete[] strArray;
		}
	num_elements = 0;
	strArray = NULL;
	tmp = NULL;
	}
void stringArray::size (unsigned long myArraySize = 0) {
	if (myArraySize > 0) {
		dim(strArray, myArraySize);
		}
	num_elements = myArraySize;
	}
void stringArray::append (std::string item = "") {
	unsigned int i;
	if (num_elements > 0) {
		dim(tmp, num_elements);
		for (i = 0; i < num_elements; i++) {
			tmp[i] = strArray[i];
			}
		dim(strArray, num_elements + 1);
		for (i = 0; i < num_elements; i++) {
			strArray[i] = tmp[i];
			}
		delete[] tmp;
		tmp = NULL;
		}
	else {
		dim(strArray, num_elements + 1);
		}
	strArray[num_elements] = item;
	num_elements+=1;
	}
void stringArray::deleteItem (unsigned long index) {
	unsigned int i = 0;
	unsigned int ii = 0;
	if (num_elements > 0 && index < num_elements) {
		dim(tmp, num_elements);
		for (i = 0; i < num_elements; i++) {
			tmp[i] = strArray[i];
			}
		dim(strArray, num_elements - 1);
		for (i = 0; i < num_elements; i++) {
			if (i != index) {
				strArray[ii] = tmp[i];
				ii++;
				}
			}
		num_elements-=1;
		delete[] tmp;
		tmp = NULL;
		}
	}
void stringArray::insertItem (std::string item, unsigned long index) {
	unsigned int i = 0;
	unsigned int ii = 0;
	if (index <= num_elements) {
		if (num_elements > 0) {
			dim(tmp, num_elements);
			for (i = 0; i < num_elements; i++) {
				tmp[i] = strArray[i];
				}
			dim(strArray, num_elements + 1);
			strArray[index] = item;
			for (i = 0; i < num_elements; i++) {
				if (i != index) {
					strArray[ii] = tmp[i];
					}
				else {
					ii += 1;
					strArray[ii] = tmp[i];
					}
				ii += 1;
				}
			delete[] tmp;
			tmp = NULL;
			}
		else {
			dim(strArray, num_elements + 1);
			strArray[num_elements] = item;
			}
		num_elements+=1;
		}
	}
void stringArray::join (stringArray &mrgArray) {
	unsigned int i;
	unsigned int ii = 0;
	if (mrgArray.count() > 0) {
		redim(strArray, num_elements, num_elements + mrgArray.count());
		i = num_elements - mrgArray.count();
		for (i = num_elements - mrgArray.count(); i < num_elements; i++) {
			strArray[i] = mrgArray.strArray[ii];
			ii++;
			}
		}
	//delete[] tmp;
	}
void stringArray::filterString (std::string input, std::string delimiter) {
	unsigned long num_splits = 0;

	bool isFound = false;
	bool logStr = false;
	std::string tmp = "";
	if (input.length() > 0 && delimiter.length() > 0) {
		delimiter = ucase(delimiter);
		scanStr:
		// loop through each character of our string
		for (unsigned long s = 0; s < input.length(); s++) {

			isFound = false; // store state for if we found a delimiter or not

			// check that none of the delimiters are in the character
			for (unsigned long d = 0; d < delimiter.length(); d++) {
				if (ucase(input.substr(s, 1)) == delimiter.substr(d, 1)) {
					isFound = true;
					break;
					}
				}

			// if delimiter was found then increase split count
			if (isFound) {
				if (tmp.length() > 0) {
					if (logStr) {strArray[num_splits] = tmp;}
					num_splits++;
					tmp = "";
					}
				}
			else {
				tmp += input.substr(s, 1);
				}
			}
		if (tmp.length() > 0) {
			if (logStr) {strArray[num_splits] = tmp;}
			num_splits++;
			}
		if (!logStr) {
			logStr = true;
			size(num_splits);
			num_splits = 0;
			tmp = "";
			goto scanStr;
			}
		}
	}
signed long stringArray::findItem (std::string item) {
	signed long index = -1;
	if (num_elements > 0) {
		for (unsigned int i = 0; i < num_elements; i++) {
			if (strArray[i] == item) {
				index = i;
				break;
				}
			}
		}
	return index;
	}
void stringArray::appendIfUnique (std::string item) {
	if (findItem(item) < 0) {
		append(item);
		}
	}
void stringArray::sort () {
	unsigned int i = 1;
	std::string hold;
	i = num_elements - 1;
	while (i > 0) {
		if (compareStrings(strArray[i], strArray[i - 1])) {
			hold = strArray[i];
			strArray[i] = strArray[i - 1];
			strArray[i - 1] = hold;
			if (i < num_elements - 1) {
				i += 1;
				}
			}
		else {
			i -= 1;
			}
		}
	}
void stringArray::print () {
	pmxlog::dbg() << "StringCount:\t" << num_elements << "\n" << std::endl;
	if (num_elements > 0) {
		for (unsigned long i = 0; i < num_elements; i++) {
			pmxlog::dbg() << "    " << (i + 1) << ").\t[" << strArray[i] << "]" <<std::endl;
			}
		}
	}
