#ifndef FMTYOBJ_H
#define FMTYOBJ_H

#include <iostream>
#include <string>
#include "read_binary.h"

struct fmtYOBJ_Polygon {
	uint32_t unk01;  // always 6?
	uint32_t face_count;
	uint32_t face_offset;
	uint16_t* faces;
	uint32_t faces_count;
	fmtYOBJ_Polygon ();
	~fmtYOBJ_Polygon ();
	void read_obj_poly (memory &f, size_t &spos);
	};

struct fmtYOBJ_Vertex {
	float position[3];
	float normal[3];
	unsigned char colour[4];
	void read_obj_vert (memory &f);
	};

struct fmtYOBJ_TVertex {
	float texcoord[2];
	unsigned char colour[4];
	void read_obj_tvert (memory &f) {
		texcoord[0] = f.readfloat();
		texcoord[1] = f.readfloat();
		}
	};

struct fmtYOBJ_Skeleton { // 80 bytes
	std::string bone_name;
	float bone_position[4];
	float bone_rotation[4];
	int32_t bone_parent;
	float unknown[3];
	float bone_end[4];
	void read_obj_skel (memory &f);
	};

struct fmtYOBJ_Material_Param {
	std::string name;
	uint16_t type;
	uint16_t size;
	float value[4];
	int32_t index;
	void read_obj_mat_param (memory &f);
	};

struct fmtYOBJ_Material { // 180 bytes
	size_t hpos;
	uint32_t vertex_count; // always 4
	uint32_t element_count; // always 0
	uint32_t num_bones;
	uint32_t bone_map[20];
	uint32_t num_bone_weights;
	uint32_t group_index;
	uint32_t unk10; // always 1
	uint32_t vertex_offset;
	uint32_t weight_offset;
	uint32_t uvw_offset;
	uint32_t unk14; // always 1
	std::string name;
	uint32_t unk15;
	uint32_t unk16;
	uint32_t texture_count; // not textures, these are material params
	uint32_t texture_offset;
	fmtYOBJ_Material_Param* mat_param;
	uint32_t element_offset;
	uint32_t tvert_count;
	uint32_t unk21;
	float position[4];
	fmtYOBJ_Vertex* vertices;
	fmtYOBJ_TVertex* tvertices;
	float* weights;
	int32_t* boneids;
	fmtYOBJ_Polygon* mesh;
	fmtYOBJ_Material ();
	~fmtYOBJ_Material ();
	void read_obj_mat (memory &f, size_t &spos);
	};

struct fmtYOBJ_Name {
	std::string n;
	uint32_t unkA1; // always 1
	uint32_t unkA2; // always 0
	uint32_t unkA3; // how may textures object uses
	uint32_t unkA4; // always 0
	void read_obj_name (memory &f);
	};

struct fmtYOBJ {
	size_t pos; // start of data
	uint32_t magic; // YOBJ
	uint32_t filesize; // end of header
	uint32_t unk01; // always 0?
	uint32_t pof0_offset;
	uint32_t unk02; // always 0
	uint32_t unk03; // always 0
	uint32_t mat_count;
	uint32_t mat_offset;
	uint32_t skel_count;
	uint32_t tex_name_count;
	uint32_t skel_offset;
	uint32_t tex_name_offset;
	uint32_t obj_name_offset;
	uint32_t obj_name_count;
	uint32_t unk07; // always 0
	uint32_t unk08; // always 0
	std::string* texNames;
	fmtYOBJ_Name* objNames;
	fmtYOBJ_Material* objs;
	fmtYOBJ_Skeleton* skel;
	fmtYOBJ ();
	~fmtYOBJ ();
	void read (std::string filename);
	};

#endif // FMTYOBJ_H
