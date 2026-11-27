#include "pmx_mesh.h"
#include <vector>

bool pmxmesh::importSgeMesh (std::string filename) {
	sge_file sge;
	memory file;
	if (file.openFile(filename)) {
		sge.readfile(file);

		{	// Set Header
			header.flags.enumencoding = UTF16;
			header.flags.vert_size = 4;
			header.flags.tex_size = 4;
			header.flags.mat_size = 4;
			header.flags.bone_size = 4;
			header.flags.morph_size = 4;
			header.flags.rbody_size = 4;
			}
		{	// Set Bones
			skeleton.count = 1;
			skeleton.data = new pmx_skeleton_data[1];
			skeleton.data[0].eng_name = "ROOT";
			skeleton.data[0].jpn_name = "ROOT";
			skeleton.data[0].parent = -1;
			skeleton.data[0].position.x = 0.0f;
			skeleton.data[0].position.y = 0.0f;
			skeleton.data[0].position.z = 0.0f;
			}
		{	// Set Vertices
			vertices.count = sge.vert_count;
			if (vertices.count > 0) {
				vertices.position = new p3[vertices.count];
				vertices.normal = new p3[vertices.count];
				vertices.texcorrd0 = new uv[vertices.count];
				vertices.weight = new pmx_weight[vertices.count];
				vertices.edgeScale = new float[vertices.count];
				for (unsigned long v = 0; v < vertices.count; v++) {
					vertices.position[v].x = sge.vertices[v].x;
					vertices.position[v].y = sge.vertices[v].y;
					vertices.position[v].z = sge.vertices[v].z;
					vertices.normal[v].x = sge.normals[v].x;
					vertices.normal[v].y = sge.normals[v].y;
					vertices.normal[v].z = sge.normals[v].z;
					vertices.texcorrd0[v].u = sge.tvertices[v].v;
					vertices.texcorrd0[v].v = sge.tvertices[v].u;
					vertices.weight[v].type = 0;
					vertices.weight[v].boneid[0] = 0;
					vertices.weight[v].weight[0] = 1.0;
					vertices.edgeScale[v] = 1.0f;
					}
				}
			}
		{	// Set Faces
			faces.count = sge.face_count;
			if (faces.count > 0) {
				faces.data = new unsigned long[faces.count];
				for (unsigned long i = 0; i < faces.count; i++) {
					faces.data[i] = sge.faces[i];
					}
				}
			}
		{	// Set Materials
			materials.count = sge.mat_count;
			if (materials.count > 0) {
				materials.data = new pmx_material_info[materials.count];
				for (unsigned long i = 0; i < materials.count; i++) {
					materials.data[i].eng_name = "Mesh " + bitIntAsString(i);
					materials.data[i].jpn_name = "Mesh " + bitIntAsString(i);
					materials.data[i].numFaces = sge.matCounts[i] * 3;
					}



				// Set String Table for Textures
				//texArray_count = materials.count * 2;
				//texArray = new std::string[texArray_count];
				//for (unsigned long t = 0; t < texArray_count; t++) {
				//	texArray[t] = "";
				//	}
				}
			}





		}
	return true;
	}
bool pmxmesh::import3dsMesh (std::string filename) {
	memory m3dfile;
	read_3ds_mesh m3d;
	if (!m3dfile.openFile(filename)) {return false;}
	m3d.read_3ds_file(m3dfile);
/*
	float mscale = 0.254f;
	unsigned long num_verts = 0;
	unsigned long num_faces = 0;
	unsigned long num_mats = 0;
	std::string* texArray = NULL;
	unsigned long texArray_count = 0;
	unsigned long vert_offset = 0;
	signed long mat_id = -1;
	signed long tex_id = -1;
	unsigned long m;
	Mat4x4 tfm;
	p3 face_norm;

	if (m3d.num_obj > 0) {
		for (unsigned long o = 0; o < m3d.num_obj; o++) {
			num_verts += m3d.objects[o].num_verts;
			num_faces += m3d.objects[o].num_faces;
			if (m3d.objects[o].num_matids > 0) {
				for (unsigned long m = 0; m < m3d.objects[o].num_matids; m++) {
					num_mats += m3d.objects[o].matids[m].num_ids;
					}
				} else {num_mats++;}
			}
		}

	pmxlog::dbg() << "num_objs:\t" << m3d.num_obj << std::endl;
	pmxlog::dbg() << "num_verts:\t" << num_verts << std::endl;
	pmxlog::dbg() << "num_faces:\t" << num_faces << std::endl;
	pmxlog::dbg() << "num_mats:\t" << num_mats << std::endl;
	// Configure pmx file to write to

	// Set Header
	header.flags.enumencoding = UTF16;
	header.flags.vert_size = 4;
	header.flags.tex_size = 4;
	header.flags.mat_size = 4;
	header.flags.bone_size = 4;
	header.flags.morph_size = 4;
	header.flags.rbody_size = 4;

	// Set Bones
	skeleton.count = 1;
	skeleton.data = new pmx_skeleton_data[1];
	skeleton.data[0].eng_name = "ROOT";
	skeleton.data[0].jpn_name = "ROOT";
	skeleton.data[0].parent = -1;
	skeleton.data[0].position.x = 0.0f;
	skeleton.data[0].position.y = 0.0f;
	skeleton.data[0].position.z = 0.0f;

	// Set Vertices
	vertices.count = num_verts;
	if (vertices.count > 0) {
		vertices.position = new p3[vertices.count];
		vertices.normal = new p3[vertices.count];
		vertices.texcorrd0 = new uv[vertices.count];
		vertices.weight = new pmx_weight[vertices.count];
		vertices.edgeScale = new float[vertices.count];
		for (unsigned long v = 0; v < vertices.count; v++) {
			vertices.position[v].x = 0.0f;
			vertices.position[v].y = 0.0f;
			vertices.position[v].z = 0.0f;
			vertices.normal[v].x = 1.0f;
			vertices.normal[v].y = 0.0f;
			vertices.normal[v].z = 0.0f;
			vertices.texcorrd0[v].u = 0.0f;
			vertices.texcorrd0[v].v = 0.0f;
			vertices.weight[v].type = 0;
			vertices.weight[v].boneid[0] = 0;
			vertices.weight[v].weight[0] = 1.0;
			vertices.edgeScale[v] = 1.0f;
			}
		}

	// Set Faces
	pmxlog::dbg() << "FaceCount:\t" << num_faces << std::endl;
	faces.count = num_faces * 3;
	if (faces.count > 0) {
		faces.data = new unsigned long[faces.count];
		for (unsigned long i = 0; i < faces.count; i++) {
			faces.data[i] = i;
			}
		}

	// Set Materials
	materials.count = num_mats;
	if (materials.count > 0) {
		materials.data = new pmx_material_info[materials.count];
		// Set String Table for Textures
		texArray_count = materials.count * 2;
		texArray = new std::string[texArray_count];
		for (unsigned long t = 0; t < texArray_count; t++) {
			texArray[t] = "";
			}
		}

	// copy data from 3ds struct to pmx struct
	num_verts = 0;
	num_faces = 0;
	num_mats = 0;
	texArray_count = 0;
	if (m3d.num_obj > 0) {
		for (unsigned long o = 0; o < m3d.num_obj; o++) {
			if (m3d.objects[o].num_matids > 0) {
				for (unsigned long m = 0; m < m3d.objects[o].num_matids; m++) {
					materials.data[num_mats].eng_name = m3d.objects[o].matids[m].name;
					materials.data[num_mats].jpn_name = m3d.objects[o].matids[m].name;
					materials.data[num_mats].numFaces = m3d.objects[o].matids[m].num_ids * 3;
					materials.data[num_mats].diffusemap_index = -1;
					materials.data[num_mats].spheremap_index = -1;
					pmxlog::dbg() << "MatFaces:\t" << materials.data[num_mats].numFaces << std::endl;
					mat_id = -1;

					if (m3d.num_mat > 0) {
						for (unsigned long i = 0; i < m3d.num_mat; i++) {
							if (m3d.objects[o].matids[m].name == m3d.materials[i].name) {
								mat_id = i;
								break;
								}
							}
						}
					pmxlog::dbg() << "mat_id:\t" << mat_id << std::endl;

					if (mat_id > -1) {
						materials.data[num_mats].ambient = m3d.materials[mat_id].ambient;
						materials.data[num_mats].diffuse = m3d.materials[mat_id].diffuse;
						materials.data[num_mats].specular = m3d.materials[mat_id].specular;

						pmxlog::dbg() << "diffuse:\t" << m3d.materials[mat_id].diffuseMap.filename << std::endl;

						if (m3d.materials[mat_id].diffuseMap.filename != "") {
							tex_id = -1;
							if (texArray_count > 0) {
								for (unsigned long i = 0; i < texArray_count; i++) {
									if (texArray[i] == m3d.materials[mat_id].diffuseMap.filename) {
										tex_id = i;
										break;
										}
									}
								}
							if (tex_id > -1) {
								materials.data[num_mats].diffusemap_index = tex_id;
								}
							else {
								tex_id = texArray_count;
								texArray[tex_id] = m3d.materials[mat_id].diffuseMap.filename;
								materials.data[num_mats].diffusemap_index = tex_id;
								texArray_count++;
								}
							}
						pmxlog::dbg() << "tex_id:\t" << tex_id << std::endl;
						}

					for (unsigned long i = 0; i < m3d.objects[o].matids[m].num_ids; i++) {
						faces.data[num_faces + 0] = m3d.objects[o].faces[(m3d.objects[o].matids[m].indices[i] * 3) + 0] + vert_offset;
						faces.data[num_faces + 2] = m3d.objects[o].faces[(m3d.objects[o].matids[m].indices[i] * 3) + 1] + vert_offset;
						faces.data[num_faces + 1] = m3d.objects[o].faces[(m3d.objects[o].matids[m].indices[i] * 3) + 2] + vert_offset;
						num_faces+=3;
						}

					num_mats++;
					}
				}
			else {
				materials.data[num_mats].eng_name = "Mat " + bitIntAsString(o + 1);
				materials.data[num_mats].jpn_name = materials.data[num_mats].eng_name;
				materials.data[num_mats].numFaces = m3d.objects[o].num_faces * 3;
				materials.data[num_mats].diffusemap_index = -1;
				materials.data[num_mats].spheremap_index = -1;
				for (unsigned long i = 0; i < m3d.objects[o].num_faces; i++) {
					faces.data[num_faces + 0] = m3d.objects[o].faces[(i * 3) + 0] + vert_offset;
					faces.data[num_faces + 2] = m3d.objects[o].faces[(i * 3) + 1] + vert_offset;
					faces.data[num_faces + 1] = m3d.objects[o].faces[(i * 3) + 2] + vert_offset;
					num_faces+=3;
					}
				num_mats++;
				}
			if (m3d.objects[o].num_verts > 0) {
				for (unsigned long v = 0; v < m3d.objects[o].num_verts; v++) {
					//tfm.identity();
					//tfm.values[12] = m3d.objects[o].vertices[v].x;
					//tfm.values[13] = m3d.objects[o].vertices[v].y;
					//tfm.values[14] = m3d.objects[o].vertices[v].z;
					//tfm = tfm.multiply(m3d.objects[o].transform);
					vertices.position[num_verts].x = m3d.objects[o].vertices[v].z * mscale;
					vertices.position[num_verts].y = m3d.objects[o].vertices[v].x * mscale;
					vertices.position[num_verts].z = m3d.objects[o].vertices[v].y * mscale;
					if (v < m3d.objects[o].num_tverts) {
						vertices.texcorrd0[num_verts].u = m3d.objects[o].tvertices[v].x;
						vertices.texcorrd0[num_verts].v = m3d.objects[o].tvertices[v].y;
						}
					num_verts++;
					}
				}
			vert_offset = num_verts;
			}
		}
	pmxlog::dbg() << "texArray_count:\t" << texArray_count << std::endl;
	if (texArray_count > 0) {
		textures.count = texArray_count;
		textures.data = new std::string[textures.count];
		for (unsigned long t = 0; t < textures.count; t++) {
			textures.data[t] = texArray[t];
			}
		}
	if (texArray != NULL) {
		delete[] texArray;
		}

	// generate normals
	// Note: need to implement smoothing group to algo but
	// this would require me to break all faces and re-opt them
	if (vertices.count > 2) {
		for (unsigned long i = 0; i < vertices.count / 3; i++) {
			face_norm.x = 0.0f; face_norm.y = 0.0f; face_norm.z = 0.0f;
			for (unsigned long n = 0; n < 3; n++) {
				m = n + 1;
				if (m > 2) {m = 0;}
				face_norm.x += (((vertices.position[(3 * i) + n].z) - (vertices.position[(3 * i) + m].z)) * ((vertices.position[(3 * i) + m].y) + (vertices.position[(3 * i) + n].y)));
				face_norm.y += (((vertices.position[(3 * i) + n].x) - (vertices.position[(3 * i) + m].x)) * ((vertices.position[(3 * i) + m].z) + (vertices.position[(3 * i) + n].z)));
				face_norm.z += (((vertices.position[(3 * i) + n].y) - (vertices.position[(3 * i) + m].y)) * ((vertices.position[(3 * i) + m].x) + (vertices.position[(3 * i) + n].x)));
				}
			face_norm.normalize();
			vertices.normal[(i * 3) + 0] = face_norm;
			vertices.normal[(i * 3) + 1] = face_norm;
			vertices.normal[(i * 3) + 2] = face_norm;
			}
		}
	*/
	m3d.free();
	m3dfile.close();
	return true;
	}
bool pmxmesh::importWaveFrontObj (std::string filename) {
	/*
	// Initialize Loader
	objl::Loader Loader;

	// Load .obj File
	bool loadout = Loader.LoadFile(filename.c_str());

	// Check to see if it loaded

	// If so continue
	if (loadout) {
		// Create/Open e1Out.txt
		std::ofstream file("e1Out.txt");

		// Go through each loaded mesh and out its contents
		for (int i = 0; i < int(Loader.LoadedMeshes.size()); i++) {
			// Copy one of the loaded meshes to be our current mesh
			objl::Mesh curMesh = Loader.LoadedMeshes[i];

			// Print Mesh Name
			file << "Mesh " << i << ": " << curMesh.MeshName << "\n";

			// Print Vertices
			file << "Vertices:\n";

			// Go through each vertex and print its number,
			//  position, normal, and texture coordinate
			for (unsigned int j = 0; j < curMesh.Vertices.size(); j++) {
				file << "V" << j << ": " <<
					"P(" << curMesh.Vertices[j].Position.X << ", " << curMesh.Vertices[j].Position.Y << ", " << curMesh.Vertices[j].Position.Z << ") " <<
					"N(" << curMesh.Vertices[j].Normal.X << ", " << curMesh.Vertices[j].Normal.Y << ", " << curMesh.Vertices[j].Normal.Z << ") " <<
					"TC(" << curMesh.Vertices[j].TextureCoordinate.X << ", " << curMesh.Vertices[j].TextureCoordinate.Y << ")\n";
				}

			// Print Indices
			file << "Indices:\n";

			// Go through every 3rd index and print the
			//	triangle that these indices represent
			for (unsigned int j = 0; j < curMesh.Indices.size(); j += 3)
			{
				file << "T" << j / 3 << ": " << curMesh.Indices[j] << ", " << curMesh.Indices[j + 1] << ", " << curMesh.Indices[j + 2] << "\n";
			}

			// Print Material
			file << "Material: " << curMesh.MeshMaterial.name << "\n";
			file << "Ambient Color: " << curMesh.MeshMaterial.Ka.X << ", " << curMesh.MeshMaterial.Ka.Y << ", " << curMesh.MeshMaterial.Ka.Z << "\n";
			file << "Diffuse Color: " << curMesh.MeshMaterial.Kd.X << ", " << curMesh.MeshMaterial.Kd.Y << ", " << curMesh.MeshMaterial.Kd.Z << "\n";
			file << "Specular Color: " << curMesh.MeshMaterial.Ks.X << ", " << curMesh.MeshMaterial.Ks.Y << ", " << curMesh.MeshMaterial.Ks.Z << "\n";
			file << "Specular Exponent: " << curMesh.MeshMaterial.Ns << "\n";
			file << "Optical Density: " << curMesh.MeshMaterial.Ni << "\n";
			file << "Dissolve: " << curMesh.MeshMaterial.d << "\n";
			file << "Illumination: " << curMesh.MeshMaterial.illum << "\n";
			file << "Ambient Texture Map: " << curMesh.MeshMaterial.map_Ka << "\n";
			file << "Diffuse Texture Map: " << curMesh.MeshMaterial.map_Kd << "\n";
			file << "Specular Texture Map: " << curMesh.MeshMaterial.map_Ks << "\n";
			file << "Alpha Texture Map: " << curMesh.MeshMaterial.map_d << "\n";
			file << "Bump Map: " << curMesh.MeshMaterial.map_bump << "\n";

			// Leave a space to separate from the next mesh
			file << "\n";
		}

		// Close File
		file.close();
		}
	// If not output an error
	else {
		// Create/Open e1Out.txt
		std::ofstream file("e1Out.txt");

		// Output Error
		file << "Failed to Load File. May have failed to find it or it was not an .obj file.\n";

		// Close File
		file.close();
		}

	// Exit the program
	*/
	return 0;

	}
bool pmxmesh::importWaveFrontMesh (std::string filename, bool flipUV) {
	// Create a Memory File
	memory obj;
	pmxlog::dbg() << "importWaveFrontMesh" << std::endl;
	// Load File into Memory
	obj.openFile(filename);

	// Do a Pre-Pass to get file counts
	//unsigned long mesh_count = 0;
	unsigned long max_vert_count = 0;
	unsigned long max_norm_count = 0;
	unsigned long max_uv_count = 0;
	unsigned long max_face_count = 0;
	//unsigned long max_tex_count = 0;
	unsigned long group_count = 0;
	unsigned long object_count = 0;
	unsigned long material1_count = 0;
	unsigned long material2_count = 0;
	unsigned long material3_count = 0;
	unsigned long max_obj_count = 0;
	//unsigned long aa = 0;


	std::string group_name;
	std::string material_name;
	std::string* texArray = NULL;
	p3* vertArray = NULL;
	uv* tvertArray = NULL;
	p3* normArray = NULL;
	stringArray lineTmp;

	std::string line;
	while (obj.ftell() < obj.size()) {
		line = lcase(trim(obj.readstring(-1, 0x0A)));
		if (line.find("# ") != 0) {
			if (line.find("v ") == 0) {max_vert_count++;}
			if (line.find("vn ") == 0) {max_norm_count++;}
			if (line.find("vt ") == 0) {max_uv_count++;}
			if (line.find("f ") == 0) {
				max_face_count++;
				lineTmp.filterString(line, "\t\r\n ");
				if (lineTmp.count() > 4) {max_face_count+= lineTmp.count() - 4;} // Quad Face
				}
			if (line.find("o ") == 0) {object_count++;}
			if (line.find("g ") == 0) {group_count++;}
			if (line.find("usemtl ") == 0) {material1_count++;}
			if (line.find("newmtl ") == 0) {material2_count++;}
			if (line.find("usemap ") == 0) {material3_count++;}
			}
		}
	if (group_count == 0) {group_count++;}
	if (object_count > max_obj_count) {max_obj_count = object_count;}
	if (group_count > max_obj_count) {max_obj_count = group_count;}
	if (material1_count > max_obj_count) {max_obj_count = material1_count;}
	if (material2_count > max_obj_count) {max_obj_count = material2_count;}
	if (material3_count > max_obj_count) {max_obj_count = material3_count;}
	if (max_obj_count == 0) {max_obj_count = 1;}
	if (max_vert_count > 0) {vertArray = new p3[max_vert_count];}
	if (max_norm_count > 0) {normArray = new p3[max_norm_count];}
	if (max_uv_count > 0) {tvertArray = new uv[max_uv_count];}

	// Configure pmx file to write to
	header.flags.enumencoding = UTF16;
	header.flags.vert_size = 4;
	header.flags.tex_size = 4;
	header.flags.mat_size = 4;
	header.flags.bone_size = 4;
	header.flags.morph_size = 4;
	header.flags.rbody_size = 4;

	if (max_face_count > 0) {
		vertices.count = max_face_count * 3;
		vertices.position = new p3[max_face_count * 3];
		vertices.normal = new p3[max_face_count * 3];
		vertices.texcorrd0 = new uv[max_face_count * 3];
		vertices.weight = new pmx_weight[max_face_count * 3];
		vertices.edgeScale = new float[max_face_count * 3];
		for (unsigned long n = 0; n < vertices.count; n++) {
			vertices.normal[n].x = 1.0;
			vertices.normal[n].y = 1.0;
			vertices.normal[n].z = 1.0;
			vertices.edgeScale[n] = 1.0;
			vertices.weight[n].type = 0;
			vertices.weight[n].boneid[0] = 0;
			vertices.weight[n].weight[0] = 1.0;
			vertices.texcorrd0[n].u = 0.0f;
			vertices.texcorrd0[n].v = 0.0f;
			}
		faces.count = max_face_count * 3;
		faces.data = new unsigned long[faces.count];
		//for (unsigned long f = 0; f < max_face_count; f++) {
		//	faces.data[(3 * f) + 0] = (3 * f) + 2;
		//	faces.data[(3 * f) + 1] = (3 * f) + 1;
		//	faces.data[(3 * f) + 2] = (3 * f) + 0;
		//	}
		for (unsigned long f = 0; f < faces.count; f++) {
			faces.data[f] = f;
			}
		materials.count = max_obj_count;
		materials.data = new pmx_material_info[max_obj_count];
		texArray = new std::string[max_obj_count];
		for (unsigned long d = 0; d < max_obj_count; d++) {
			texArray[d] = "";
			materials.data[d].comment = "";
			materials.data[d].ambient.r = 0.5;
			materials.data[d].ambient.g = 0.5;
			materials.data[d].ambient.b = 0.5;
			materials.data[d].diffuse.r = 1.0;
			materials.data[d].diffuse.g = 1.0;
			materials.data[d].diffuse.b = 1.0;
			materials.data[d].diffuse.a = 1.0;
			materials.data[d].specular.r = 1.0;
			materials.data[d].specular.g = 1.0;
			materials.data[d].specular.b = 1.0;
			materials.data[d].power = 0.6;
			materials.data[d].edgeColour.r = 0.0;
			materials.data[d].edgeColour.g = 0.0;
			materials.data[d].edgeColour.b = 0.0;
			materials.data[d].edgeColour.a = 1.0;
			materials.data[d].edgeThickness = 1.0;
			materials.data[d].eng_name = "Mat " + bitIntAsString(d);
			materials.data[d].jpn_name = materials.data[d].eng_name;
			}
		skeleton.count = 1;
		skeleton.data = new pmx_skeleton_data[1];
		skeleton.data[0].eng_name = "RootBone";
		skeleton.data[0].jpn_name = "RootBone";
		}


	// Read ObjFile into Pmx File
	//unsigned long tex_index = 0;
	unsigned long msh_index = 0;
	unsigned long vtx_index = 0;
	//unsigned long vtx_index_rel = 0;
	unsigned long nrm_index = 0;
	unsigned long uvw_index = 0;
	//unsigned long face_offset = 0;
	unsigned long texArrayCount = 0;
	unsigned long m = 0;
	signed long face_index = 0;
	signed long mat_index = 0;
	unsigned long *matid = NULL;
	unsigned long matidCount = 0;
	//int face_type = 0;
	const unsigned long capV = max_vert_count, capN = max_norm_count, capT = max_uv_count;
	const unsigned long capOut = vertices.count;
	max_vert_count = 0;
	stringArray faceSplit;
	std::string matLibPath = "";

	double mscale = 10.0;

	obj.seek(0, set);
	while (obj.ftell() < obj.size()) {
		line = lcase(trim(obj.readstring(-1, 0x0A)));
		if (line.find("# ") != 0) {
			if (line.find("v ") == 0) {
				lineTmp.filterString(line, "\t\n\r ");
				if (lineTmp.count() > 3 && vtx_index < capV) {
					vertArray[vtx_index].x = bitStringAsFloat(lineTmp.strArray[1]) * mscale;
					vertArray[vtx_index].y = bitStringAsFloat(lineTmp.strArray[2]) * mscale;
					vertArray[vtx_index].z = bitStringAsFloat(lineTmp.strArray[3]) * mscale;
					}
				lineTmp.free();
				vtx_index++;
				//vtx_index_rel++;
				}
			if (line.find("vt ") == 0) {
				lineTmp.filterString(line, "\t\n\r ");
				if (lineTmp.count() > 2 && uvw_index < capT) {
					tvertArray[uvw_index].u = bitStringAsFloat(lineTmp.strArray[1]);
					tvertArray[uvw_index].v = bitStringAsFloat(lineTmp.strArray[2]);
					if (flipUV) {tvertArray[uvw_index].v = 1 - tvertArray[uvw_index].v;}
					}
				lineTmp.free();
				uvw_index++;
				}
			if (line.find("vn ") == 0) {
				lineTmp.filterString(line.substr(3), "\t\n\r ");
				if (lineTmp.count() >= 3 && nrm_index < capN) {
					normArray[nrm_index].x = bitStringAsFloat(lineTmp.strArray[0]);
					normArray[nrm_index].y = bitStringAsFloat(lineTmp.strArray[1]);
					normArray[nrm_index].z = bitStringAsFloat(lineTmp.strArray[2]);
					nrm_index++;
					}
				lineTmp.free();

				}
			if (line.find("f ") == 0) {
				lineTmp.filterString(line.substr(2), "\t\n\r ");
				if (lineTmp.count() >= 3) {
					// Each corner is "v", "v/t", "v//n" or "v/t/n"; negative
					// indices are relative to the end of *their own* list.
					// (The old parser collapsed "v//n" into "v/n", resolved vt/vn
					// negatives against the vertex count, had no bounds checks
					// and mis-triangulated polygons with 5+ corners.)
					struct corner { p3 p; uv t; p3 n; bool hasN; };
					auto resolve = [&](const std::string &tok, unsigned long count, unsigned long cap) -> signed long {
						if (tok.empty()) return -1;
						signed long ix = bitStringAsInt(tok);
						ix = ix < 0 ? (signed long)count + ix : ix - 1;
						if (ix < 0 || (unsigned long)ix >= count || (unsigned long)ix >= cap) {
							throw pmx_read_error("OBJ face references missing element '" + tok + "'");
							}
						return ix;
						};
					auto parse = [&](const std::string &c) -> corner {
						corner r; r.t = uv(0.0f, 0.0f); r.n = p3(1.0f, 1.0f, 1.0f); r.hasN = false;
						std::string part[3]; int k = 0;
						for (char ch : c) { if (ch == '/') { if (k < 2) k++; } else part[k] += ch; }
						const signed long vi = resolve(part[0], vtx_index, capV);
						if (vi < 0) throw pmx_read_error("OBJ face corner without vertex index");
						r.p = vertArray[vi];
						const signed long ti = resolve(part[1], uvw_index, capT);
						if (ti >= 0) r.t = tvertArray[ti];
						const signed long ni = resolve(part[2], nrm_index, capN);
						if (ni >= 0) { r.n = normArray[ni]; r.hasN = true; }
						return r;
						};
					auto emit = [&](const corner &c) {
						if (max_vert_count >= capOut) throw pmx_read_error("OBJ face count changed between passes");
						vertices.position[max_vert_count] = c.p;
						vertices.texcorrd0[max_vert_count] = c.t;
						vertices.normal[max_vert_count] = c.n;
						max_vert_count++;
						};
					std::vector<corner> cs;
					for (unsigned long f = 0; f < lineTmp.count(); f++) cs.push_back(parse(lineTmp.strArray[f]));
					emit(cs[0]); emit(cs[1]); emit(cs[2]);
					for (size_t f = 3; f < cs.size(); f++) {	// fan from corner 0, same winding as (0,1,2)
						emit(cs[f]); emit(cs[0]); emit(cs[f - 1]);
						}
					materials.data[msh_index].numFaces += 3 * (unsigned long)(cs.size() - 2);
					}
				}
			//if (line.find("o ") == 0) {object_count++;}
			if (line.find("g ") == 0) {
				if (materials.data[msh_index].numFaces > 0) {
					msh_index++;
					}
				line = trim(line.substr(2));
				if (line.length() > 0) {
					materials.data[msh_index].eng_name = line;
					materials.data[msh_index].jpn_name = materials.data[msh_index].eng_name;
					}
				//vtx_index_rel = 0;
				}
			if (line.find("usemtl ") == 0) {
				line = trim(line.substr(7));
				if (line.length() > 0) {
					materials.data[msh_index].eng_name = line;
					materials.data[msh_index].jpn_name = materials.data[msh_index].eng_name;
					}
				}
			if (matLibPath.length() == 0 && line.find("mtllib ") == 0) {
				line = trim(line.substr(7));
				if (!doesFileExist(line)) {
					line = getFilenamePath(filename) + filenameFromPath(line);
					}
				if (!doesFileExist(line)) {
					line = getFilenamePath(filename) + getFilenameFile(filename) + ".mtl";
					}
				if (doesFileExist(line)) {
					matLibPath = line;
					pmxlog::dbg() << "mtllib:\t" << matLibPath << std::endl;
					}
				}
			//if (line.find("usemap ") == 0) {material3_count++;}
			}
		}

	if (matLibPath != "") {
		obj.close();
		obj.openFile(matLibPath);
		msh_index = 0;
		while (obj.ftell() < obj.size()) {
			line = lcase(trim(obj.readstring(-1, 0x0A)));

			if (line.find("newmtl ") == 0) {
				line = trim(line.substr(7));
				if (matid != NULL) {
					delete[] matid;
					matidCount = 0;
					}
				//pmxlog::dbg() << "newmtl:\t" << line << std::endl;
				for (unsigned long d = 0; d < max_obj_count; d++) {
					if (materials.data[d].eng_name.find(line) != std::string::npos) {
						matidCount++;
						}
					}
				if (matidCount > 0) {
					matid = new unsigned long[matidCount];
					matidCount = 0;
					for (unsigned long d = 0; d < max_obj_count; d++) {
						if (materials.data[d].eng_name.find(line) != std::string::npos) {
							matid[matidCount] = d;
							matidCount++;
							}
						}
					}
				}
			if (line.find("map_kd ") == 0) {
				if (matidCount > 0) {

					line = filenameFromPath(trim(line.substr(7)));
					mat_index = -1;
					if (texArrayCount > 0) {
						for (unsigned long t = 0; t < texArrayCount; t++) {
							if (line == texArray[t]) {
								mat_index = t;
								}
							}
						}
					if (mat_index < 0) {
						texArray[texArrayCount] = line;
						mat_index = texArrayCount;
						texArrayCount++;
						}

					for (unsigned long m = 0; m < matidCount; m++) {
						materials.data[matid[m]].diffusemap_index = mat_index;
						}
					}
				}
			if (line.find("ka ") == 0) {
				line = trim(line.substr(3));
				lineTmp.filterString(line, "\t\n\r ");
				if (lineTmp.count() >= 3) {
					for (unsigned long m = 0; m < matidCount; m++) {
						materials.data[matid[m]].ambient.r = bitStringAsFloat(lineTmp.strArray[0]);
						materials.data[matid[m]].ambient.g = bitStringAsFloat(lineTmp.strArray[1]);
						materials.data[matid[m]].ambient.b = bitStringAsFloat(lineTmp.strArray[2]);
						}
					}
				lineTmp.free();
				}
			if (line.find("kd ") == 0) {
				line = trim(line.substr(3));
				lineTmp.filterString(line, "\t\n\r ");
				if (lineTmp.count() >= 3) {
					for (unsigned long m = 0; m < matidCount; m++) {
						materials.data[matid[m]].diffuse.r = bitStringAsFloat(lineTmp.strArray[0]);
						materials.data[matid[m]].diffuse.g = bitStringAsFloat(lineTmp.strArray[1]);
						materials.data[matid[m]].diffuse.b = bitStringAsFloat(lineTmp.strArray[2]);
						}
					}
				lineTmp.free();
				}
			if (line.find("ks ") == 0) {
				line = trim(line.substr(3));
				lineTmp.filterString(line, "\t\n\r ");
				if (lineTmp.count() >= 3) {
					for (unsigned long m = 0; m < matidCount; m++) {
						materials.data[matid[m]].specular.r = bitStringAsFloat(lineTmp.strArray[0]);
						materials.data[matid[m]].specular.g = bitStringAsFloat(lineTmp.strArray[1]);
						materials.data[matid[m]].specular.b = bitStringAsFloat(lineTmp.strArray[2]);
						}
					}
				lineTmp.free();
				}
			}
		obj.close();
		}

	if (vertices.count > 0) {
		p3 face_norm(0, 0, 0);
		for (unsigned long i = 0; i < vertices.count / 3; i++) {
			face_norm.x = 0.0f; face_norm.y = 0.0f; face_norm.z = 0.0f;
			for (unsigned long n = 0; n < 3; n++) {
				m = n + 1;
				if (m > 2) {m = 0;}
				face_norm.x += (((vertices.position[(3 * i) + n].z) - (vertices.position[(3 * i) + m].z)) * ((vertices.position[(3 * i) + m].y) + (vertices.position[(3 * i) + n].y)));
				face_norm.y += (((vertices.position[(3 * i) + n].x) - (vertices.position[(3 * i) + m].x)) * ((vertices.position[(3 * i) + m].z) + (vertices.position[(3 * i) + n].z)));
				face_norm.z += (((vertices.position[(3 * i) + n].y) - (vertices.position[(3 * i) + m].y)) * ((vertices.position[(3 * i) + m].x) + (vertices.position[(3 * i) + n].x)));
				}
			face_norm.normalize();
			if (vertices.normal[(i * 3) + 0].x == 1.0 && vertices.normal[(i * 3) + 0].y == 1.0 && vertices.normal[(i * 3) + 0].z == 1.0) {
				vertices.normal[(i * 3) + 0] = face_norm;
				}
			if (vertices.normal[(i * 3) + 1].x == 1.0 && vertices.normal[(i * 3) + 1].y == 1.0 && vertices.normal[(i * 3) + 1].z == 1.0) {
				vertices.normal[(i * 3) + 1] = face_norm;
				}
			if (vertices.normal[(i * 3) + 2].x == 1.0 && vertices.normal[(i * 3) + 2].y == 1.0 && vertices.normal[(i * 3) + 2].z == 1.0) {
				vertices.normal[(i * 3) + 2] = face_norm;
				}
			}
		}

	// commit texArray to memory file
	if (texArrayCount > 0) {
		textures.count = texArrayCount;
		textures.data = new std::string[textures.count];
		for (unsigned long t = 0; t < textures.count; t++) {
			textures.data[t] = texArray[t];
			//pmxlog::dbg() << "Tex: " << textures.data[t] << std::endl;
			}
		}

	//weldVertices();

	// free ascii file from memory
	if (vertArray != NULL) {
		delete[] vertArray;
		}
	if (tvertArray != NULL) {
		delete[] tvertArray;
		}
	if (normArray != NULL) {
		delete[] normArray;
		}
	if (texArray != NULL) {
		delete[] texArray;
		texArrayCount = 0;
		}
	if (matid != NULL) {
		delete[] matid;
		matidCount = 0;
		}
	lineTmp.free();
	faceSplit.free();
	obj.close();
	return true;
	}
