#ifndef M3DS_FILE_H
#define M3DS_FILE_H

#include "read_binary.h"
#include "helper.h"

struct chunk_3ds {
	unsigned long pos;
	unsigned short id;
	unsigned long size;
	void read (memory &file) {
		id = file.readshort();
		size = file.readlong() - 6;
		pos = file.ftell();
		//pmxlog::dbg() << "Chunk:\t" << bitIntAsHex(id, 4) << std::endl;
		//file.seek(size - 6, seekType::set);
		}
	};
struct chunk_3ds_map {
	std::string filename;
	};
struct chunk_3ds_material {
	std::string name;
	color ambient;
	color diffuse;
	color specular;
	unsigned short glossiness;
	unsigned short specularLevel;
	unsigned short opacity;
	chunk_3ds_map diffuseMap;
	chunk_3ds_map reflectionMap;
	chunk_3ds_material () {
		name = "";
		ambient = color(0, 0, 0);
		diffuse = color(0, 0, 0);
		specular = color(0, 0, 0);
		glossiness = 10;
		specularLevel = 20;
		opacity = 100;
		diffuseMap.filename = "";
		reflectionMap.filename = "";
		}
	};
struct chunk_3ds_face_material {
	std::string name;
	unsigned long num_ids;
	signed long *indices;
	void free () {
		if (indices != NULL) {
			delete[] indices;
			}
		name = "";
		num_ids = 0;
		indices = NULL;
		}
	chunk_3ds_face_material () {
		name = "";
		num_ids = 0;
		indices = NULL;
		}
	};
struct chunk_3ds_object {
	std::string name;
	unsigned long num_verts;
	unsigned long num_tverts;
	unsigned long num_faces;
	unsigned long num_matids;
	p3* vertices;
	p2* tvertices;
	signed long *faces;
	chunk_3ds_face_material *matids;
	Mat4x4 transform;
	chunk_3ds_object () {
		name = "";
		num_verts = 0;
		num_tverts = 0;
		num_faces = 0;
		num_matids = 0;
		vertices = NULL;
		tvertices = NULL;
		faces = NULL;
		matids = NULL;
		}
	void free () {
		name = "";
		if (vertices != NULL) {delete[] vertices;}
		if (tvertices != NULL) {delete[] tvertices;}
		if (faces != NULL) {delete[] faces;}
		if (matids != NULL) {
			if (num_matids > 0) {
				for (unsigned long i = 0; i < num_matids; i++) {
					matids[i].free();
					}
				}
			delete[] matids;
			}
		num_verts = 0;
		num_tverts = 0;
		num_faces = 0;
		num_matids = 0;
		vertices = NULL;
		tvertices = NULL;
		faces = NULL;
		matids = NULL;
		}
	};

class read_3ds_mesh {
private:
	bool doCounting;
	color c;
	unsigned short a;
	std::string s;
	unsigned long index_obj;
	unsigned long index_mat;
	unsigned long index_matid;
	unsigned long max_num_matids;
public:
	unsigned long version;
	unsigned long num_obj;
	unsigned long num_mat;
	chunk_3ds_object *objects;
	chunk_3ds_material *materials;
	read_3ds_mesh () {
		doCounting = true;
		version = 0;
		a = 0;
		s = "";
		num_obj = 0;
		num_mat = 0;
		max_num_matids = 0;
		index_obj = 0;
		index_mat = 0;
		index_matid = 0;
		objects = NULL;
		materials = NULL;
		}
	void free () {
		if (objects != NULL) {
			if (num_obj > 0) {
				for (unsigned long i = 0; i < num_obj; i++) {
					objects[i].free();
					}
				}
			delete[] objects;
			}
		if (materials != NULL) {delete[] materials;}
		version = 0;
		a = 0;
		s = "";
		num_obj = 0;
		num_mat = 0;
		max_num_matids = 0;
		index_obj = 0;
		index_mat = 0;
		index_matid = 0;
		objects = NULL;
		materials = NULL;
		}
	void readChunk (memory &file, unsigned long endChunk, unsigned short parent = 0) {
		chunk_3ds chunk;
		while (file.ftell() < endChunk) {
			chunk.read(file);
			switch (chunk.id) {
				case 0x0002: {	// M3D Version
					if (doCounting) {version = file.readlong();}
					break;
					}
				case 0x0011: {	// Material Colour (Gamma Corrected)
					break;
					}
				case 0x0012: {	// Material Colour
					if (!doCounting) {
						c = color(
							file.readbyte() / 255.0f,
							file.readbyte() / 255.0f,
							file.readbyte() / 255.0f
							);
						switch (parent) {
							case 0xA010: {	// Material ambient colour
								materials[index_mat].ambient = c;
								break;
								}
							case 0xA020: {	// Material diffuse colour
								materials[index_mat].diffuse = c;
								break;
								}
							case 0xA030: {	// Material specular colour
								materials[index_mat].specular = c;
								break;
								}
							default: {
								if (doCounting) {
									pmxlog::dbg() << "Unknown Colour Attr:\t" << bitIntAsHex(parent, 4) << std::endl;
									}
								}
							}
						}
					break;
					}
				case 0x0030: {	// Material Slot Amount (0 - 100)
					if (!doCounting) {
						a = file.readshort();
						switch (parent) {
							case 0xA040: {	// Material glossiness
								materials[index_mat].glossiness = a;
								break;
								}
							case 0xA050: {	// Material opacity (its backwards, 0 = solid, 100 = invisible)
								materials[index_mat].opacity = a;
								break;
								}
							default: {
								if (doCounting) {
									pmxlog::dbg() << "Unknown Amount Attr:\t" << bitIntAsHex(parent, 4) << std::endl;
									}
								}
							}
						}
					break;
					}
				case 0x3D3D: {	// Object
					readChunk(file, chunk.pos + chunk.size, chunk.id);
					break;
					}
				case 0x4000: {	// Geometry
					s = file.readstring(-1, 0, false, false);
					readChunk(file, chunk.pos + chunk.size, chunk.id);
					if (doCounting) {
						num_obj++;
						}
					else {
						index_matid = 0;
						objects[index_obj].name = s;
						index_obj++;
						}
					break;
					}
				case 0x4100: {	// TriMesh
					if (!doCounting) {readChunk(file, chunk.pos + chunk.size, chunk.id);}
					break;
					}
				case 0x4110: {	// TriMesh vertices
					if (!doCounting) {
						objects[index_obj].num_verts = file.readshort();
						if (objects[index_obj].num_verts > 0) {
							objects[index_obj].vertices = new p3[objects[index_obj].num_verts];
							for (unsigned short i = 0; i < objects[index_obj].num_verts; i++) {
								objects[index_obj].vertices[i] = p3(
									file.readfloat(),
									file.readfloat(),
									file.readfloat()
									);
								}
							}
						}
					break;
					}
				case 0x4120: {	// TriMesh faces
					if (!doCounting) {
						objects[index_obj].num_faces = file.readshort();
						if (objects[index_obj].num_faces > 0) {
							objects[index_obj].faces = new signed long[objects[index_obj].num_faces * 3];
							for (unsigned short i = 0; i < objects[index_obj].num_faces; i++) {
								objects[index_obj].faces[(i * 3) + 0] = file.readshort();
								objects[index_obj].faces[(i * 3) + 1] = file.readshort();
								objects[index_obj].faces[(i * 3) + 2] = file.readshort();
								file.seek(2, seekType::cur);
								}
							}
						readChunk(file, chunk.pos + chunk.size, chunk.id);
						}
					else {
						file.seek(file.readshort() * 8, seekType::cur);
						readChunk(file, chunk.pos + chunk.size, chunk.id);
						}
					break;
					}
				case 0x4130: {	// Mat IDs
					s = file.readstring(-1, 0, false, false);
					a = file.readshort();
					pmxlog::dbg() << "HEREE!!!!!!!!!!!!!!!" << std::endl;
					if (!doCounting) {
						objects[index_obj].num_matids++;
						objects[index_obj].matids[index_matid].name = s;
						objects[index_obj].matids[index_matid].num_ids = a;
						if (objects[index_obj].matids[index_matid].num_ids > 0) {
							objects[index_obj].matids[index_matid].indices = new signed long[objects[index_obj].matids[index_matid].num_ids];
							for (unsigned short i = 0; i < objects[index_obj].matids[index_matid].num_ids; i++) {
								objects[index_obj].matids[index_matid].indices[i] = file.readshort();
								}
							}
						index_matid++;
						}
					else {
						if (a > max_num_matids) {max_num_matids = a;}
						file.seek(a * 2, seekType::cur);
						}
					break;
					}
				case 0x4140: {	// TriMesh texture coordinates
					if (!doCounting) {
						objects[index_obj].num_tverts = file.readshort();
						if (objects[index_obj].num_tverts > 0) {
							objects[index_obj].tvertices = new p2[objects[index_obj].num_tverts];
							for (unsigned short i = 0; i < objects[index_obj].num_tverts; i++) {
								objects[index_obj].tvertices[i] = p2(file.readfloat(), file.readfloat());
								}
							}
						}
					break;
					}
				case 0x4150: {	// Smoothing Groups
					break;
					}
				case 0x4160: {	// Object transform
					if (!doCounting) {
						objects[index_obj].transform = Mat4x4(
							file.readfloat(), file.readfloat(), file.readfloat(), 0,
							file.readfloat(), file.readfloat(), file.readfloat(), 0,
							file.readfloat(), file.readfloat(), file.readfloat(), 0,
							file.readfloat(), file.readfloat(), file.readfloat(), 1
							);
						}
					break;
					}
				case 0x4D4D: {	// M3D File
					readChunk(file, chunk.pos + chunk.size, chunk.id);
					break;
					}
				case 0xA000: {	// Material Name
					if (!doCounting) {
						materials[index_mat].name = file.readstring(-1, 0, false, false);
						}
					break;
					}
				case 0xA010: {	// Material ambient colour
					if (!doCounting) {readChunk(file, chunk.pos + chunk.size, chunk.id);}
					break;
					}
				case 0xA020: {	// Material diffuse colour
					if (!doCounting) {readChunk(file, chunk.pos + chunk.size, chunk.id);}
					break;
					}
				case 0xA030: {	// Material specular colour
					if (!doCounting) {readChunk(file, chunk.pos + chunk.size, chunk.id);}
					break;
					}
				case 0xA040: {	// Material glossiness
					if (!doCounting) {readChunk(file, chunk.pos + chunk.size, chunk.id);}
					break;
					}
				case 0xA050: {	// Material opacity (its backwards, 0 = solid, 100 = invisible)
					if (!doCounting) {readChunk(file, chunk.pos + chunk.size, chunk.id);}
					break;
					}
				case 0xA052: {	// Material opacityFallOff
					if (!doCounting) {readChunk(file, chunk.pos + chunk.size, chunk.id);}
					break;
					}
				case 0xA200: {	// Material DiffuseMap
					if (!doCounting) {readChunk(file, chunk.pos + chunk.size, chunk.id);}
					break;
					}
				case 0xA220: {	// Material ReflectionMap
					if (!doCounting) {readChunk(file, chunk.pos + chunk.size, chunk.id);}
					break;
					}
				case 0xA300: {	// Map Filename
					if (!doCounting) {
						s = file.readstring(-1, 0, false, false);
						switch (parent) {
							case 0xA200: {
								materials[index_mat].diffuseMap.filename = s;
								break;
								}
							case 0xA220: {
								materials[index_mat].reflectionMap.filename = s;
								break;
								}
							default: {
								if (doCounting) {
									pmxlog::dbg() << "Unknown filepath Attr:\t" << bitIntAsHex(parent, 4) << std::endl;
									}
								}
							}
						}
					break;
					}
				case 0xAFFF: {	// Material
					if (!doCounting) {
						readChunk(file, chunk.pos + chunk.size, chunk.id);
						index_mat++;
						}
					else {
						num_mat++;
						}
					break;
					}
				default: {
					if (doCounting) {pmxlog::dbg() << "Unknown Chunk:\t" << bitIntAsHex(chunk.id, 4) << std::endl;}
					}
				}
			file.seek(chunk.pos + chunk.size, seekType::set);
			}
		file.seek(endChunk, seekType::set);
		}
	void read_3ds_file (memory &file) {
		unsigned short fileid;
		if (file.size() > 4) {
			fileid = file.readshort();
			if (fileid == 0x4D4D) {
				doCounting = true;
				file.seek(0, seekType::set);
				readChunk(file, file.size());
				if (num_obj > 0) {
					objects = new chunk_3ds_object[num_obj];
					if (max_num_matids > 0) {
						for (unsigned long o = 0; o < num_obj; o++) {
							objects[o].matids = new chunk_3ds_face_material[max_num_matids];
							}
						}
					}
				if (num_mat > 0) {
					materials = new chunk_3ds_material[num_mat];
					}
				doCounting = false;
				file.seek(0, seekType::set);
				readChunk(file, file.size());
				}
			}
		}
	};


#endif // M3DS_FILE_H
