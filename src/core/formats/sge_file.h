#ifndef SGE_FILE_H
#define SGE_FILE_H

#include "helper.h"


class sge_file {
public:
	p3* vertices;
	uv* tvertices;
	p3* normals;
	unsigned long* faces;
	unsigned long* matCounts;
	unsigned long mat_count = 0;
	unsigned long vert_count = 0;
	unsigned long face_count = 0;
	sge_file () {
		vertices = NULL;
		tvertices = NULL;
		normals = NULL;
		faces = NULL;
		matCounts = NULL;
		vert_count = 0;
		face_count = 0;
		mat_count = 0;
		}
	sge_file (const sge_file&) = delete;
	sge_file& operator= (const sge_file&) = delete;
	~sge_file () {
		delete[] faces;
		delete[] matCounts;
		if (vertices != NULL) {delete[] vertices;}
		if (tvertices != NULL) {delete[] tvertices;}
		if (normals != NULL) {delete[] normals;}
		vertices = NULL;
		tvertices = NULL;
		normals = NULL;
		matCounts = NULL;
		vert_count = 0;
		face_count = 0;
		mat_count = 0;
		}
	bool readfile (memory &f) {
		unsigned long b = 0;
		unsigned long hits = 0;
		//size_t fs = 0;
		unsigned long v = 0;
		//unsigned long vpos = 0;
		unsigned long fpos = 0;
		unsigned long pos = 0;
		float mscale = 25.4f / 2.0f;
		unsigned long i = 0;
		unsigned long ii = 0;
		unsigned long maxv = 0;
		unsigned long voffset = 0;
		unsigned long last_face = 0;
		unsigned long face[3] = {0, 1, 2};
		bool isFirst = false;


		f.seek(2, seekType::end);
		while (f.ftell() != 0) {
			b = f.readshort();
			f.seek(-4, seekType::cur);
			if (b == 0xFFFF) {
				break;
				}
			}
		fpos = f.ftell();
		pmxlog::dbg() << "Guessed Face Start Offset @ " << f.ftell() << std::endl;

		while (f.ftell() != 0) {
			b = f.readshort();
			f.seek(-4, seekType::cur);
			if (b == 0xFFFF) {
				hits += 1;
				}
			else {
				hits = 0;
				}
			if (hits >= 4) {
				break;
				}
			}
		//vpos = f.ftell();

		pmxlog::dbg() << "Guessed Vertex Start Offset @ " << f.ftell() << std::endl;

		while ((f.ftell() + 16) < f.size()) {
			f.seek(getpadding(f.ftell(), 16) + 8, seekType::cur);
			b = f.readlong();
			if (b == 1) {
				break;
				}
			}

		pmxlog::dbg() << "Guessed Vertex Start Offset2 @ " << f.ftell() << std::endl;

		f.seek(4, seekType::cur);
		vert_count = f.readlong();
		f.seek(4, seekType::cur);
		face_count = f.readlong();
		f.seek(4, seekType::cur);

		// sanity: 56 bytes per vertex, 4 per index
		if (vert_count == 0 || face_count == 0 || vert_count > f.size() / 56 || face_count > f.size() / 4) {
			return false;
			}
		if (vert_count > 0) {
			vertices = new p3[vert_count];
			tvertices = new uv[vert_count];
			normals = new p3[vert_count];
			}
		if (face_count > 0) {
			faces = new unsigned long[face_count];
			matCounts = new unsigned long[face_count];
			}

		for (v = 0; v < vert_count; v++) {
			pos = f.ftell() + 56;
			vertices[v] = p3(f.readfloat() * mscale, f.readfloat() * mscale, f.readfloat() * mscale);
			f.seek(16, seekType::cur);
			normals[v] = p3(f.readfloat(), f.readfloat(), f.readfloat());
			f.seek(4, seekType::cur);
			tvertices[v] = uv(f.readfloat(), f.readfloat());

			vertices[v] = p3(
				vertices[v].z,
				vertices[v].y,
				vertices[v].x
				);
			normals[v] = p3(
				normals[v].z,
				normals[v].y,
				normals[v].x
				);
			f.seek(pos, seekType::set);
			}

		pmxlog::dbg() << "Vertex Count:\t" << vert_count << std::endl;

		f.seek(fpos, seekType::set);
		f.seek(getpadding(f.ftell(), 16), seekType::cur);

		pmxlog::dbg() << "Guessed Vertex face Offset2 @ " << f.ftell() << std::endl;

		voffset = 0;
		maxv = 0;
		isFirst = true;
		last_face = 0;
		mat_count = 0;
		for (v = 0; v < face_count / 3; v++) {
			face[0] = f.readlong();
			face[1] = f.readlong();
			face[2] = f.readlong();

			if (isFirst == false && face[0] == 0 && face[1] == 1 && face[2] == 2) {
				matCounts[mat_count] = v - last_face;
				mat_count++;

				for (i = last_face; i < v; i++) {
					for (ii = 0; ii < 3; ii++) {
						if (faces[(i * 3) + ii] > maxv) {
							maxv = faces[(i * 3) + ii];
							}
						}
					}
				voffset = maxv + 1;

				pmxlog::dbg() << "Element:\t" << (f.ftell() - 12) << std::endl;
				/*
				if vertArray.count > 0 do (
					try(

						build vertArray tvertArray faceArray normArray
						)
					catch(
						format "Error\n"
						)

					faceArray = #()
					)
				*/
				pmxlog::dbg() << "voffset:\t" << voffset << std::endl;
				faces[(v * 3) + 0] = face[0] + voffset;
				faces[(v * 3) + 1] = face[1] + voffset;
				faces[(v * 3) + 2] = face[2] + voffset;
				last_face = v;
				}
			else {
				faces[(v * 3) + 0] = face[0] + voffset;
				faces[(v * 3) + 1] = face[1] + voffset;
				faces[(v * 3) + 2] = face[2] + voffset;
				}


			isFirst = false;
			}
		matCounts[mat_count] = (face_count / 3) - last_face;
		mat_count++;
		/*
		if faceArray.count > 0 do (
			try(
				build vertArray tvertArray faceArray normArray
				)
			catch(
				format "Error\n"
				)
			)
		*/




		return true;
		}
	};

#endif // SGE_FILE_H
