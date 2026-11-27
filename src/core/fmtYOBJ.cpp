#include "fmtYOBJ.h"


fmtYOBJ_Polygon::fmtYOBJ_Polygon () {
	faces = NULL;
	faces_count = 0;
	}

fmtYOBJ_Polygon::~fmtYOBJ_Polygon () {
	if (faces != NULL) {delete[] faces;}
	faces_count = 0;
	faces = NULL;
	}

void fmtYOBJ_Polygon::read_obj_poly (memory &f, size_t &spos) {
	unk01 = f.readlong();
	face_count = f.readlong();
	face_offset = f.readlong() + spos;
	size_t pos = f.ftell();
	//pmxlog::dbg() << "face_count: \t" << face_count << std::endl;
	//pmxlog::dbg() << "face_offset: \t" << face_offset << std::endl;
	//pmxlog::dbg() << "unk01: \t" << unk01 << std::endl;
	if (face_count > 0) {
		uint16_t fa, fb, fc;
		bool faceCW = true;


		f.seek(face_offset, seekType::set);

		faces = new uint16_t[face_count * 3];

		int i = 0;
		unsigned int x = 0;
		while (x < face_count) {
			faceCW = true;
			fa = f.readshort();
			fb = f.readshort();
			x += 2;
			while (x < face_count) {
				fc = f.readshort();

				if (fc == 0xFFFF) {break;}

				if (fa != fb && fb != fc && fc != fa) {
					if (faceCW) {
						faces[i++] = fa;
						faces[i++] = fb;
						faces[i++] = fc;
						}
					else {
						faces[i++] = fa;
						faces[i++] = fc;
						faces[i++] = fb;
						}
					}
				faceCW = !faceCW;
				fa = fb;
				fb = fc;
				x++;
				}
			}


		faces_count = i;
		//pmxlog::dbg() << "faces_count: \t" << faces_count << std::endl;

		f.seek(pos, seekType::set);
		}
	}

void fmtYOBJ_Vertex::read_obj_vert (memory &f) {
	position[0] = f.readfloat();
	position[1] = f.readfloat();
	position[2] = f.readfloat();
	normal[0] = f.readfloat();
	normal[1] = f.readfloat();
	normal[2] = f.readfloat();
	colour[0] = f.readbyte();
	colour[1] = f.readbyte();
	colour[2] = f.readbyte();
	colour[3] = f.readbyte();
	}

void fmtYOBJ_Skeleton::read_obj_skel (memory &f) {
	bone_name = f.readstring(0x10, 0, 0, 0);
	bone_position[0] = f.readfloat();
	bone_position[1] = f.readfloat();
	bone_position[2] = f.readfloat();
	bone_position[3] = f.readfloat();
	bone_rotation[0] = f.readfloat();
	bone_rotation[1] = f.readfloat();
	bone_rotation[2] = f.readfloat();
	bone_rotation[3] = f.readfloat();
	bone_parent = f.readlong();
	unknown[0] = f.readfloat();
	unknown[1] = f.readfloat();
	unknown[2] = f.readfloat();
	f.endian = little_endian;
	bone_end[0] = f.readfloat();
	bone_end[1] = f.readfloat();
	bone_end[2] = f.readfloat();
	bone_end[3] = f.readfloat();
	f.endian = big_endian;
	}


void fmtYOBJ_Material_Param::read_obj_mat_param (memory &f) {
	//size_t p = f.ftell();
	name = f.readstring(0x10, 0, 0, 0);
	type = f.readshort();
	size = f.readshort();
	switch (type) {
		case 0x05: {
			index = f.readlong();
			break;
			}
		case 0x0A: {
			value[0] = f.readfloat();
			break;
			}
		case 0x0D: {
			value[0] = f.readfloat();
			value[1] = f.readfloat();
			value[2] = f.readfloat();
			value[3] = f.readfloat();
			break;
			}
		case 0x10: {
			index = f.readlong();
			break;
			}
		default: index = f.readlong();
		}
	//f.seek(p + size);
	}

fmtYOBJ_Material::fmtYOBJ_Material () {
	tvertices = NULL;
	vertices = NULL;
	weights = NULL;
	boneids = NULL;
	mat_param = NULL;
	mesh = NULL;
	}

fmtYOBJ_Material::~fmtYOBJ_Material () {
	if (tvertices != NULL) {delete[] tvertices;}
	if (vertices != NULL) {delete[] vertices;}
	if (weights != NULL) {delete[] weights;}
	if (boneids != NULL) {delete[] boneids;}
	if (mat_param != NULL) {delete[] mat_param;}
	if (mesh != NULL) {delete[] mesh;}
	weights = NULL;
	boneids = NULL;
	tvertices = NULL;
	vertices = NULL;
	mat_param = NULL;
	mesh = NULL;
	}


void fmtYOBJ_Material::read_obj_mat (memory &f, size_t &spos) {
	hpos = f.ftell();
	//pmxlog::dbg() << "MaterialPos: \t" << hpos << std::endl;
	vertex_count = f.readlong();
	element_count = f.readlong();
	num_bones = f.readlong();
	for (unsigned int i = 0; i < 20; i++) {
		bone_map[i] = f.readlong();
		}
	num_bone_weights = f.readlong();
	group_index = f.readlong();
	unk10 = f.readlong();
	vertex_offset = f.readlong() + spos;
	weight_offset = f.readlong() + spos;
	uvw_offset = f.readlong() + spos;
	unk14 = f.readlong();
	name = f.readstring(0x10, 0, 0, 0);
	unk15 = f.readlong();
	unk16 = f.readlong();
	texture_count = f.readlong();
	texture_offset = f.readlong() + spos;
	element_offset = f.readlong() + spos;
	tvert_count = f.readlong();
	unk21 = f.readlong();
	position[0] = f.readfloat();
	position[1] = f.readfloat();
	position[2] = f.readfloat();
	position[3] = f.readfloat();

	//size_t pos = f.ftell();


	if (texture_count > 0) {
		mat_param = new fmtYOBJ_Material_Param[texture_count];
		for (unsigned int i = 0; i < texture_count; i++) {
			f.seek(texture_offset + (i * 4));
			f.seek(f.readlong() + spos);
			mat_param[i].read_obj_mat_param(f);
//			pmxlog::dbg() << "\t\t^v^v^v^v^v^v^v^v^v^v^v^v" << std::endl;
//			pmxlog::dbg() << "\t\tparam: \t" << i << std::endl;
//			pmxlog::dbg() << "\t\tname: \t" << mat_param[i].name << std::endl;
//			pmxlog::dbg() << "\t\ttype: \t" << mat_param[i].type << std::endl;
//			pmxlog::dbg() << "\t\tsize: \t" << mat_param[i].size << std::endl;
			}
		}

	if (tvert_count > 0) {
		f.seek(uvw_offset);

		tvertices = new fmtYOBJ_TVertex[tvert_count];
		for (unsigned int v = 0; v < tvert_count; v++) {
			tvertices[v].read_obj_tvert(f);
			}
		}

	if (vertex_count > 0) {
		f.seek(vertex_offset);
		f.seek(f.readlong() + spos);
		//size_t vertpos = f.ftell();
		vertices = new fmtYOBJ_Vertex[vertex_count];
		for (unsigned int v = 0; v < vertex_count; v++) {
			vertices[v].read_obj_vert(f);
			}

		f.seek(weight_offset);
		weights = new float[vertex_count * num_bone_weights];
		boneids = new int32_t[vertex_count * num_bone_weights];
		for (unsigned int v = 0; v < vertex_count; v++) {
			for (unsigned int x = 0; x < num_bone_weights; x++) {
				boneids[(v * num_bone_weights) + x] = f.readlong();
				weights[(v * num_bone_weights) + x] = f.readfloat();
				}
			}
		}

	if (element_count > 0) {
		f.seek(element_offset);

		mesh = new fmtYOBJ_Polygon[element_count];

		for (unsigned int v = 0; v < element_count; v++) {
			//f.seek(element_offset + (0x0C * v));
			mesh[v].read_obj_poly(f, spos);
			}
		}
	f.seek(hpos + 180);
	}

void fmtYOBJ_Name::read_obj_name (memory &f) {
	n = f.readstring(0x10, 0, 0, 0);
	unkA1 = f.readlong();
	unkA2 = f.readlong();
	unkA3 = f.readlong();
	unkA4 = f.readlong();
	pmxlog::dbg() << "\t[" << unkA1 << ", " << unkA2 << ", " << unkA3 << ", " << unkA4 << "]\t" << n << "\n";
	}

fmtYOBJ::fmtYOBJ () {
	texNames = NULL;
	objNames = NULL;
	objs = NULL;
	skel = NULL;
	}

fmtYOBJ::~fmtYOBJ () {
	if (texNames != NULL) {delete[] texNames;}
	if (objs != NULL) {delete[] objs;}
	if (objNames != NULL) {delete[] objNames;}
	if (skel != NULL) {delete[] skel;}
	texNames = NULL;
	objs = NULL;
	objNames = NULL;
	skel = NULL;
	}

void fmtYOBJ::read (std::string filename) {
	memory f;
	if (f.openFile(filename)) {
		f.endian = fileEndian::big_endian;
		// header is 72 bytes
		magic = f.readlong();
		if (magic == 0x4A424F59) {

			filesize = f.readlong();
			pos = f.ftell();
			unk01 = f.readlong();
			pof0_offset = f.readlong() + pos;
			unk02 = f.readlong();
			unk03 = f.readlong();
			mat_count = f.readlong();
			mat_offset = f.readlong() + pos;
			skel_count = f.readlong();
			tex_name_count = f.readlong();
			skel_offset = f.readlong() + pos;
			tex_name_offset = f.readlong() + pos;
			obj_name_offset = f.readlong() + pos;
			obj_name_count = f.readlong();
			unk07 = f.readlong();
			unk08 = f.readlong();



			pmxlog::dbg() << "filesize: \t" << filesize << std::endl;
			pmxlog::dbg() << "mat_count: \t" << mat_count << std::endl;
			pmxlog::dbg() << "tex_name_count: \t" << tex_name_count << std::endl;
			pmxlog::dbg() << "skel_count: \t" << skel_count << std::endl;
			pmxlog::dbg() << "obj_name_count: \t" << obj_name_count << std::endl;
			pmxlog::dbg() << "--------------------------------------" << std::endl;
			pmxlog::dbg() << "mat_offset: \t" << mat_offset << std::endl;
			pmxlog::dbg() << "tex_name_offset: \t" << tex_name_offset << std::endl;
			pmxlog::dbg() << "obj_name_offset: \t" << obj_name_offset << std::endl;
			pmxlog::dbg() << "skel_offset: \t" << skel_offset << std::endl;
			pmxlog::dbg() << "pof0_offset: \t" << pof0_offset << std::endl;
			pmxlog::dbg() << "--------------------------------------" << std::endl;
			pmxlog::dbg() << "unk01: \t" << unk01 << std::endl;
			pmxlog::dbg() << "unk02: \t" << unk02 << std::endl;
			pmxlog::dbg() << "unk03: \t" << unk03 << std::endl;
			pmxlog::dbg() << "unk07: \t" << unk07 << std::endl;
			pmxlog::dbg() << "unk08: \t" << unk08 << std::endl;

			//pmxlog::dbg() << "Header Unknowns:\n\t[" << unk01 << ", " << unk02 << ", " << unk03 << ", " << unk07 << ", " << unk08 << "]\n\n";

			f.seek(mat_offset, seekType::set);
			if (mat_count > 0) {
				//pmxlog::dbg() << "\nMesh Info Unknowns\n";
				objs = new fmtYOBJ_Material[mat_count];
				for (unsigned int i = 0; i < mat_count; i++) {
//					pmxlog::dbg() << "--------------------------------------" << std::endl;
//					pmxlog::dbg() << "\tObject \t" << i << std::endl;
					objs[i].read_obj_mat(f, pos);

//					pmxlog::dbg() << "\tnum_bone_weights: \t" << objs[i].num_bone_weights << std::endl;
//					pmxlog::dbg() << "\ttexture_count: \t" << objs[i].texture_count << std::endl;
//					pmxlog::dbg() << "\ttexture_offset: \t" << objs[i].texture_offset  << std::endl;
//					pmxlog::dbg() << "\ttvert_count: \t" << objs[i].tvert_count << std::endl;
//					pmxlog::dbg() << "\tvertex_count: \t" << objs[i].vertex_count << std::endl;
//					pmxlog::dbg() << "\tsubmesh_count: \t" << objs[i].element_count << std::endl;
//					pmxlog::dbg() << "\tnum_bones: \t" << objs[i].num_bones << std::endl;
//					pmxlog::dbg() << "\tvertex_offset: \t" << objs[i].vertex_offset << std::endl;



					}
				//pmxlog::dbg() << "\n";
				}

			if (tex_name_count > 0) {
				f.seek(tex_name_offset);
				texNames = new std::string[tex_name_count];
				for (unsigned int i = 0; i < tex_name_count; i++) {
					texNames[i] = f.readstring(0x10, 0, 0, 0);
					//pmxlog::dbg() << "texNames [" << i << "]: \t" << texNames[i] << std::endl;
					}
				}

			f.seek(obj_name_offset, seekType::set);
			if (obj_name_count > 0) {
				//pmxlog::dbg() << "Texture Name Unknowns\n";
				objNames = new fmtYOBJ_Name[obj_name_count];
				for (unsigned int i = 0; i < obj_name_count; i++) {
					objNames[i].read_obj_name(f);
					}
				}


			if (skel_count > 0) {
				skel = new fmtYOBJ_Skeleton[skel_count];
				for (unsigned int i = 0; i < skel_count; i++) {
					f.seek(skel_offset + (i * 80));
					skel[i].read_obj_skel(f);
					}
				}

			pmxlog::dbg() << "finished parsing yobj...\n";
			} else {pmxlog::dbg() << "invalid file format\n";}
		f.close();
		} else {pmxlog::dbg() << "failed to open file\n";}
	}

