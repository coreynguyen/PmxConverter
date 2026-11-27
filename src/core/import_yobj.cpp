#include "pmx_mesh.h"

bool pmxmesh::importYokesModel (fmtYOBJ &yobj, double mscale) {

	// generate mesh names
	std::string* mesh_names = NULL;
	if (yobj.obj_name_count > 0 && yobj.mat_count > 0) {
		mesh_names = new std::string[yobj.mat_count];
		unsigned int x = 0;
		for (unsigned int i = 0; i < yobj.obj_name_count; i++) {
			for (unsigned int iii = 0; iii < yobj.objNames[i].unkA3; iii++) {
				mesh_names[x] = yobj.objNames[i].n + "_" + padString(bitIntAsString(iii), 3, "0", 1);
				x++;
				}
			}
		}

	// Configure pmx file to write to
	header.flags.enumencoding = UTF16;
	header.flags.vert_size = 4;
	header.flags.tex_size = 4;
	header.flags.mat_size = 4;
	header.flags.bone_size = 4;
	header.flags.morph_size = 4;
	header.flags.rbody_size = 4;

	// set pmx bones
	skeleton.count = yobj.skel_count;
	if (skeleton.count > 0) {
		Mat4x4 tfm;
		Mat4x4 par;







		// dimension pmx bone array
		int parent;
		skeleton.data = new pmx_skeleton_data[skeleton.count];
		for (unsigned int i = 0; i < skeleton.count; i++) {

			// Set PMX Bone Name
			skeleton.data[i].eng_name = skeleton.data[i].jpn_name = yobj.skel[i].bone_name;
			//pmxlog::dbg() << "bone[" << i << "]:\t" << skeleton.data[i].eng_name << std::endl;

			// Hide PMX Bones
//			if (ucase(skeleton.data[i].eng_name).find("UNUSED") != std::string::npos) {
//				skeleton.data[i].flags.isVisible = false;
//				}

			// Set PMX Position
			tfm.identity();
			tfm.eulerAsMatrix(
				yobj.skel[i].bone_rotation[0],
				yobj.skel[i].bone_rotation[1],
				yobj.skel[i].bone_rotation[2]
				);
			tfm.values[12] = skeleton.data[i].position.x = yobj.skel[i].bone_position[0];
			tfm.values[13] = skeleton.data[i].position.y = yobj.skel[i].bone_position[1];
			tfm.values[14] = skeleton.data[i].position.z = yobj.skel[i].bone_position[2];

			// Set PMX Bone Parent
			parent = skeleton.data[i].parent = yobj.skel[i].bone_parent;

			while (parent > -1) {

				par.identity();
				par.eulerAsMatrix(
					yobj.skel[parent].bone_rotation[0],
					yobj.skel[parent].bone_rotation[1],
					yobj.skel[parent].bone_rotation[2]
					);
				par.values[12] = yobj.skel[parent].bone_position[0];
				par.values[13] = yobj.skel[parent].bone_position[1];
				par.values[14] = yobj.skel[parent].bone_position[2];

				tfm = tfm.multiply(par);

				skeleton.data[i].position.x = tfm.values[12];
				skeleton.data[i].position.y = tfm.values[13];
				skeleton.data[i].position.z = tfm.values[14];

				parent = skeleton.data[parent].parent;
				}



			skeleton.data[i].position.x = skeleton.data[i].position.x * mscale;
			skeleton.data[i].position.y = skeleton.data[i].position.y * -mscale;
			skeleton.data[i].position.z = skeleton.data[i].position.z * mscale;

			/*
			the positions are absolute but they are shifted weird...

			skeleton.data[i].flags.isEnabled = true;
			skeleton.data[i].flags.hasConnection = false;

			skeleton.data[i].boneDestPos.x = yobj.skel[i].bone_end[0] * mscale;
			skeleton.data[i].boneDestPos.y = yobj.skel[i].bone_end[1] * -mscale;
			skeleton.data[i].boneDestPos.z = yobj.skel[i].bone_end[2] * * mscale;
			*/


			}




		}


	// concatenate vertex counts
	uint32_t max_vert_count = 0;
	for (unsigned int i = 0; i < yobj.mat_count; i++) {
		max_vert_count += yobj.objs[i].vertex_count;
		}

	// dimension pmx vertex buffer
	if (max_vert_count > 0) {
		vertices.count = max_vert_count;
		vertices.position = new p3[max_vert_count];
		vertices.normal = new p3[max_vert_count];
		vertices.texcorrd0 = new uv[max_vert_count];
		vertices.weight = new pmx_weight[max_vert_count];
		vertices.edgeScale = new float[max_vert_count];
		vertices.uv_count = header.flags.uv_count = 1;
		vertices.texcorrd1 = new p4*[header.flags.uv_count];
		for (unsigned int u = 0; u < header.flags.uv_count; u++) {
			vertices.texcorrd1[u] = new p4[max_vert_count];
			}
		}

	// concatenate face counts
	uint32_t max_face_count = 0;
	for (unsigned int i = 0; i < yobj.mat_count; i++) {
		for (unsigned int ii = 0; ii < yobj.objs[i].element_count; ii++) {
			max_face_count += yobj.objs[i].mesh[ii].faces_count;
			}
		}

	// dimension face buffer
	if (max_face_count > 0) {
		//pmxlog::dbg() << "max_face_count:\t" << max_face_count << std::endl;
		faces.count = max_face_count;
		faces.data = new unsigned long[faces.count];
		}


	// dimension texture name buffer


	textures.count = yobj.tex_name_count;
	if (textures.count > 0) {
		//pmxlog::dbg() << "max_tex_count " << max_tex_count << std::endl;
		textures.data = new std::string[textures.count];
		for (unsigned int t = 0; t < textures.count; t++) {
			textures.data[t] = yobj.texNames[t] + ".dds";
			//pmxlog::dbg() << textures.data[t] << std::endl;
			}
		}

	// dimension material buffer
	materials.count = yobj.mat_count;
	if (materials.count > 0) {

		materials.data = new pmx_material_info[materials.count];

		// set each pmx material
		//uint32_t d = 0; // material data index
		uint32_t v = 0; // vertex index
		uint32_t f = 0; // face index
		//int32_t td = -1; // texture diffuse index;
		//int32_t ts = -1; // texture sphere index;
		uint32_t face_off = 0;
		uint32_t num_faces = 0;
		for (unsigned int o = 0; o < yobj.mat_count; o++) { // loop thru material


			// Set Material Name
			if (mesh_names != NULL) {
				materials.data[o].eng_name = materials.data[o].jpn_name = mesh_names[o];
				}
			else {
				materials.data[o].eng_name = materials.data[o].jpn_name = "mesh_" + bitIntAsString(o);
				}
			materials.data[o].comment = "Shader: " + yobj.objs[o].name + "\r\n";


			// Setup Material Defaults
			materials.data[o].ambient.r = 0.5;
			materials.data[o].ambient.g = 0.5;
			materials.data[o].ambient.b = 0.5;
			materials.data[o].diffuse.r = 1.0;
			materials.data[o].diffuse.g = 1.0;
			materials.data[o].diffuse.b = 1.0;
			materials.data[o].diffuse.a = 1.0;
			materials.data[o].specular.r = 0.5;
			materials.data[o].specular.g = 0.5;
			materials.data[o].specular.b = 0.5;
			materials.data[o].power = 10.0;
			materials.data[o].edgeColour.r = 0.0;
			materials.data[o].edgeColour.g = 0.0;
			materials.data[o].edgeColour.b = 0.0;
			materials.data[o].edgeColour.a = 1.0;
			materials.data[o].edgeThickness = 1.0;
			materials.data[o].spheremap_type = invalid;
			materials.data[o].toonmap_type = shared;
			materials.data[o].toonmap_index = 4;
			materials.data[o].diffusemap_index = -1;
			materials.data[o].spheremap_index = -1;

			// Set Textures Maps
			materials.data[o].diffusemap_index = -1;
			materials.data[o].spheremap_index = -1;


			for (unsigned int t = 0; t < yobj.objs[o].texture_count; t++) {
				if (yobj.objs[o].mat_param[t].name == "texDiffuse") {
					materials.data[o].diffusemap_index = yobj.objs[o].mat_param[t].index;
					}
				else if (yobj.objs[o].mat_param[t].name == "texSphRefction") {
					materials.data[o].spheremap_index = yobj.objs[o].mat_param[t].index;
					materials.data[o].spheremap_type = addition;
					}
				else if (yobj.objs[o].mat_param[t].name == "g_iSpecularPow") {
					materials.data[o].power = yobj.objs[o].mat_param[t].value[0];
					}
				else if (yobj.objs[o].mat_param[t].name == "g_f4MatAmbCol") {
					materials.data[o].ambient.r = yobj.objs[o].mat_param[t].value[0];
					materials.data[o].ambient.g = yobj.objs[o].mat_param[t].value[1];
					materials.data[o].ambient.b = yobj.objs[o].mat_param[t].value[2];
					}
				else if (yobj.objs[o].mat_param[t].name == "g_f4MatDifCol") {
					materials.data[o].diffuse.r = yobj.objs[o].mat_param[t].value[0];
					materials.data[o].diffuse.g = yobj.objs[o].mat_param[t].value[1];
					materials.data[o].diffuse.b = yobj.objs[o].mat_param[t].value[2];
					}
				else if (yobj.objs[o].mat_param[t].name == "SpecularCol") {
					materials.data[o].specular.r = yobj.objs[o].mat_param[t].value[0];
					materials.data[o].specular.g = yobj.objs[o].mat_param[t].value[1];
					materials.data[o].specular.b = yobj.objs[o].mat_param[t].value[2];
					}
				}

			// Copy Vertices to PMX Buffer
			for (unsigned int i = 0; i < yobj.objs[o].vertex_count; i++) {

				// edge thickness
				vertices.edgeScale[v] = 1.0;

				// Positions
				vertices.position[v].x = yobj.objs[o].vertices[i].position[0] * mscale;
				vertices.position[v].y = yobj.objs[o].vertices[i].position[1] * -mscale;
				vertices.position[v].z = yobj.objs[o].vertices[i].position[2] * mscale;

				// Normals
				vertices.normal[v].x = yobj.objs[o].vertices[i].normal[0];
				vertices.normal[v].y = -yobj.objs[o].vertices[i].normal[1];
				vertices.normal[v].z = yobj.objs[o].vertices[i].normal[2];

				// tex coordinate
				vertices.texcorrd0[v].u = 0.0;
				vertices.texcorrd0[v].v = 0.0;
				if (yobj.objs[o].tvert_count == yobj.objs[o].vertex_count) {
					vertices.texcorrd0[v].u = yobj.objs[o].tvertices[i].texcoord[0];
					vertices.texcorrd0[v].v = yobj.objs[o].tvertices[i].texcoord[1];
					}

				// weights

				// num of weights used on vertex
				switch (yobj.objs[o].num_bone_weights) {
					case 0: {vertices.weight[v].type = 0; break;}
					case 1: {vertices.weight[v].type = 0; break;}
					case 2: {vertices.weight[v].type = 1; break;}
					case 3: {vertices.weight[v].type = 2; break;}
					default: {vertices.weight[v].type = 2;}
					}

				// default weights
				vertices.weight[v].boneid[0] = -1;
				vertices.weight[v].boneid[1] = -1;
				vertices.weight[v].boneid[2] = -1;
				vertices.weight[v].boneid[3] = -1;
				vertices.weight[v].weight[0] = 1.0f;
				vertices.weight[v].weight[1] = 0.0f;
				vertices.weight[v].weight[2] = 0.0f;
				vertices.weight[v].weight[3] = 0.0f;


				// copy weights from yokes mesh
				for (unsigned int w = 0; w < yobj.objs[o].num_bone_weights; w++) {

					// get bone map id
					vertices.weight[v].boneid[w] = yobj.objs[o].boneids[(i * yobj.objs[o].num_bone_weights) + w] >> 24;




					// check that bone id is valid
					if (vertices.weight[v].boneid[w] > -1) {

						// get bone id from map
//						if (v == 13022) {
//
//							pmxlog::dbg() << v << std::endl;
//							pmxlog::dbg() << "\t" << vertices.weight[v].boneid[w] << std::endl;
//							pmxlog::dbg() << "\t" << yobj.objs[o].bone_map[vertices.weight[v].boneid[w]] << std::endl;
//							}
						vertices.weight[v].boneid[w] = yobj.objs[o].bone_map[vertices.weight[v].boneid[w]] - 1;

						// get weight value
						vertices.weight[v].weight[w] = yobj.objs[o].weights[(i * yobj.objs[o].num_bone_weights) + w];

						// check weight is not 0
						if (vertices.weight[v].weight[w] < 0.000001f) {
							vertices.weight[v].boneid[w] = -1;
							}
						}
					}

				// increment to the next pmx vertex
				v++;
				}






			materials.data[o].numFaces = 0;
			for (unsigned int m = 0; m < yobj.objs[o].element_count; m++) { // loop thru each material element
				materials.data[o].numFaces += yobj.objs[o].mesh[m].faces_count;
				num_faces = yobj.objs[o].mesh[m].faces_count / 3;
				for (unsigned int i = 0; i < num_faces; i++) {
					faces.data[f + 0] = yobj.objs[o].mesh[m].faces[(i * 3)] + face_off;
					faces.data[f + 1] = yobj.objs[o].mesh[m].faces[(i * 3) + 1] + face_off;
					faces.data[f + 2] = yobj.objs[o].mesh[m].faces[(i * 3) + 2] + face_off;
					f+=3;
					}

				}

			face_off += yobj.objs[o].vertex_count;
			}

		}

	// generate bone ends since xnalara lacks them
	setBoneEndPoints();

	// Ensure all weights add up to 1.0
	//balanceWeights();

	if (mesh_names != NULL) {
		delete[] mesh_names;
		mesh_names = NULL;
		}
	return true;
	}



