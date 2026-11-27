#ifndef MATRIX_4X4_H
#define MATRIX_4X4_H
#ifndef M_PI
    #define M_PI 3.14159265358979323846
#endif

// https://gamedev.stackexchange.com/a/112271

#include <iostream>
#include <cmath>
#include <iomanip> // needed for setprecision
#include <sstream>
#include "log.h"
#include <string>
std::string padString (std::string str, unsigned int len, std::string pad, bool addToLeft);

//float toRadians(float degrees) {
//	return degrees * (M_PI / 180);
//	}
//
//float toDegrees(float radians) {
//	return radians * (180 / M_PI);
//	}

class Vec4 {
public:
    Vec4(float x, float y, float z, float w) :
        x(x), y(y), z(z), w(w) {}

    float dot(const Vec4& other) const {
        return x * other.x + y * other.y + z * other.z + w * other.w;
		};

    float x, y, z, w;
	};

class Mat4x4 {
public:
    float values[16];
	Mat4x4() {
		values[0] =  1.0;
		values[1] =  0.0;
		values[2] =  0.0;
		values[3] =  0.0;
		values[4] =  0.0;
		values[5] =  1.0;
		values[6] =  0.0;
		values[7] =  0.0;
		values[8] =  0.0;
		values[9] =  0.0;
		values[10] = 1.0;
		values[11] = 0.0;
		values[12] = 0.0;
		values[13] = 0.0;
		values[14] = 0.0;
		values[15] = 1.0;
		}
    Mat4x4(float v00, float v01, float v02, float v03,
            float v10, float v11, float v12, float v13,
            float v20, float v21, float v22, float v23,
            float v30, float v31, float v32, float v33) {
        values[0] =  v00;
        values[1] =  v01;
        values[2] =  v02;
        values[3] =  v03;
        values[4] =  v10;
        values[5] =  v11;
        values[6] =  v12;
        values[7] =  v13;
        values[8] =  v20;
        values[9] =  v21;
        values[10] = v22;
        values[11] = v23;
        values[12] = v30;
        values[13] = v31;
        values[14] = v32;
        values[15] = v33;
    	}
	void identity() {
		values[0] =  1.0;
		values[1] =  0.0;
		values[2] =  0.0;
		values[3] =  0.0;
		values[4] =  0.0;
		values[5] =  1.0;
		values[6] =  0.0;
		values[7] =  0.0;
		values[8] =  0.0;
		values[9] =  0.0;
		values[10] = 1.0;
		values[11] = 0.0;
		values[12] = 0.0;
		values[13] = 0.0;
		values[14] = 0.0;
		values[15] = 1.0;
		}
    void print () {
        pmxlog::dbg() << "Matrix 4x4" << std::endl;
        std::ostringstream ss;
        int len = 9;
        bool align = true;
        ss << std::fixed << std::setprecision(5) << values[0]; pmxlog::dbg() << padString(ss.str(), len, " ", align) << "\t"; ss.str(""); ss.clear();
        ss << std::fixed << std::setprecision(5) << values[1]; pmxlog::dbg() << padString(ss.str(), len, " ", align) << "\t"; ss.str(""); ss.clear();
        ss << std::fixed << std::setprecision(5) << values[2]; pmxlog::dbg() << padString(ss.str(), len, " ", align) << "\t"; ss.str(""); ss.clear();
        ss << std::fixed << std::setprecision(5) << values[3]; pmxlog::dbg() << padString(ss.str(), len, " ", align) << "\n"; ss.str(""); ss.clear();
        ss << std::fixed << std::setprecision(5) << values[4]; pmxlog::dbg() << padString(ss.str(), len, " ", align) << "\t"; ss.str(""); ss.clear();
        ss << std::fixed << std::setprecision(5) << values[5]; pmxlog::dbg() << padString(ss.str(), len, " ", align) << "\t"; ss.str(""); ss.clear();
        ss << std::fixed << std::setprecision(5) << values[6]; pmxlog::dbg() << padString(ss.str(), len, " ", align) << "\t"; ss.str(""); ss.clear();
        ss << std::fixed << std::setprecision(5) << values[7]; pmxlog::dbg() << padString(ss.str(), len, " ", align) << "\n"; ss.str(""); ss.clear();
        ss << std::fixed << std::setprecision(5) << values[8]; pmxlog::dbg() << padString(ss.str(), len, " ", align) << "\t"; ss.str(""); ss.clear();
        ss << std::fixed << std::setprecision(5) << values[9]; pmxlog::dbg() << padString(ss.str(), len, " ", align) << "\t"; ss.str(""); ss.clear();
        ss << std::fixed << std::setprecision(5) << values[10]; pmxlog::dbg() << padString(ss.str(), len, " ", align) << "\t"; ss.str(""); ss.clear();
        ss << std::fixed << std::setprecision(5) << values[11]; pmxlog::dbg() << padString(ss.str(), len, " ", align) << "\n"; ss.str(""); ss.clear();
        ss << std::fixed << std::setprecision(5) << values[12]; pmxlog::dbg() << padString(ss.str(), len, " ", align) << "\t"; ss.str(""); ss.clear();
        ss << std::fixed << std::setprecision(5) << values[13]; pmxlog::dbg() << padString(ss.str(), len, " ", align) << "\t"; ss.str(""); ss.clear();
        ss << std::fixed << std::setprecision(5) << values[14]; pmxlog::dbg() << padString(ss.str(), len, " ", align) << "\t"; ss.str(""); ss.clear();
        ss << std::fixed << std::setprecision(5) << values[15]; pmxlog::dbg() << padString(ss.str(), len, " ", align) << "\n"; ss.str(""); ss.clear();
        }
    Vec4 row(const int row) const {
		return Vec4(
			values[row*4],
			values[row*4+1],
			values[row*4+2],
			values[row*4+3]
			);
		}
    Vec4 column(const int column) const {
		return Vec4(
			values[column],
			values[column + 4],
			values[column + 8],
			values[column + 12]
			);
		}
	Mat4x4 multiply(const Mat4x4& other) const {
		Mat4x4 result;
		for (int row = 0; row < 4; ++row) {
			for (int column = 0; column < 4; ++column) {
				result.values[row*4+column] = this->row(row).dot(other.column(column));
				}
			}
		return result;
		}
    void extractEulerAngleXYZ(float& rotXangle, float& rotYangle, float& rotZangle) const {
        rotXangle = atan2(-row(1).z, row(2).z);
        float cosYangle = sqrt(pow(row(0).x, 2) + pow(row(0).y, 2));
        rotYangle = atan2(row(0).z, cosYangle);
        float sinXangle = sin(rotXangle);
        float cosXangle = cos(rotXangle);
        rotZangle = atan2(cosXangle * row(1).x + sinXangle * row(2).x, cosXangle * row(1).y + sinXangle * row(2).y);
        }
	void eulerAsMatrix (double bank, double attitude, double heading) { // give in radians
		// https://stackoverflow.com/a/47283530
		float cosY = cos(heading);     // Yaw
		float sinY = sin(heading);

		float cosP = cos(attitude);     // Pitch
		float sinP = sin(attitude);

		float cosR = cos(bank);     // Roll
		float sinR = sin(bank);

		values[5] = cosY * cosR + sinY * sinP * sinR;
		values[9] = cosR * sinY * sinP - sinR * cosY;
		values[1] = cosP * sinY;

		values[6] = cosP * sinR;
		values[10] = cosR * cosP;
		values[2] = -sinP;

		values[4] = sinR * cosY * sinP - sinY * cosR;
		values[8] = sinY * sinR + cosR * cosY * sinP;
		values[0] = cosP * cosY;
		}
	};


/*
int main() {
    float rotXangle = toRadians(15);
    float rotYangle = toRadians(30);
    float rotZangle = toRadians(60);

    Mat4x4 rotX(
        1, 0,               0,              0,
        0, cos(rotXangle), -sin(rotXangle), 0,
        0, sin(rotXangle),  cos(rotXangle), 0,
        0, 0,               0,              1
    	);
    Mat4x4 rotY(
         cos(rotYangle), 0, sin(rotYangle), 0,
         0,              1, 0,              0,
        -sin(rotYangle), 0, cos(rotYangle), 0,
        0,               0, 0,              1
    	);
    Mat4x4 rotZ(
        cos(rotZangle), -sin(rotZangle), 0, 0,
        sin(rotZangle),  cos(rotZangle), 0, 0,
        0,               0,              1, 0,
        0,               0,              0, 1
    	);

    Mat4x4 concatenatedRotationMatrix = rotX.multiply(rotY.multiply(rotZ));

    float extractedXangle = 0, extractedYangle = 0, extractedZangle = 0;
    concatenatedRotationMatrix.extractEulerAngleXYZ(extractedXangle, extractedYangle, extractedZangle);

    pmxlog::dbg() << toDegrees(extractedXangle) << ' ' << toDegrees(extractedYangle) << ' ' << toDegrees(extractedZangle) << std::endl;

    return 0;
}

*/

#endif // MATRIX_4X4_H
