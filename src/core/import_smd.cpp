#include "pmx_mesh.h"

bool pmxmesh::importSourceModelData (std::string filename) {
	memory smd;
	smd.openFile(filename);


	std::string line = "";
	std::string currMat = "";
	std::string lastMat = "";
	signed long index = -1;
	double mscale = 0.254;
	int datatype = 0;
	unsigned long triPos = 0;
	signed long node_index = 0;
	signed long skeleton_index = 0;
	signed long materials_index = 0;
	signed long faces_index = 0;
	signed long vertices_index = 0;
	//signed long time = -1;
	unsigned long weightCount = 0;
	Mat4x4* tmpArr = NULL;
	stringArray matCollection;
	skeleton.count = 0;
	materials.count = 0;
	faces.count = 0;
	vertices.count = 0;

	float vers = 0;
	// pre-read to collect counts
	pmxlog::dbg() << "SMD ...Reading File" << std::endl;
	while (smd.ftell() < smd.size()) {
		line = smd.readline();
		if (line.find("version 1") == 0) {vers = 1;}
		else if (vers == 1 && line.find("nodes") == 0) {datatype = 1;}
		else if (vers == 1 && line.find("triangles") == 0) {datatype = 3;}
		else if (vers == 1 && line.find("end") == 0) {datatype = 0;}
		else {
			if (vers == 1 && line.size() > 0) {
				switch (datatype) {
					case 1 :
						skeleton.count++;
						break;
					case 3 :
						if (triPos % 4 == 0) {
							faces.count++;
							vertices.count+=3;
							matCollection.appendIfUnique(line);
							//if (line != lastMat) {
							//	materials.count++;
							//	lastMat = line;
							//	}
							}
						triPos++;
						break;
					}
				}
			}
		}
	if (vers == 1 && vertices.count > 0) {
		// init array based on counts
		if (matCollection.count() > 0) {
			materials.count = matCollection.count();
			matCollection.free();
			}
		pmxlog::dbg() << "SMD Skeleton:\t" << skeleton.count << std::endl;
		pmxlog::dbg() << "SMD Materials:\t" << materials.count << std::endl;
		pmxlog::dbg() << "SMD Polygons:\t" << faces.count << std::endl;
		pmxlog::dbg() << "SMD Vertices:\t" << vertices.count << std::endl;
		if (skeleton.count > 0) {
			skeleton.data = new pmx_skeleton_data[skeleton.count];
			tmpArr = new Mat4x4[skeleton.count];
			}
		if (materials.count > 0) {
			materials.data = new pmx_material_info[materials.count];
			textures.count = materials.count;
			textures.data = new std::string[textures.count];
			}
		if (faces.count > 0) {
			faces.count *= 3;
			faces.data = new unsigned long[faces.count];
			}
		if (vertices.count > 0) {
			vertices.count = vertices.count;
			vertices.position = new p3[vertices.count];
			vertices.normal = new p3[vertices.count];
			vertices.texcorrd0 = new uv[vertices.count];
			vertices.weight = new pmx_weight[vertices.count];
			vertices.edgeScale = new float[vertices.count];
			}
		smd.seek(0, seekType::set);
		smd.readline();
		datatype = 0;
		triPos = 0;
		vertices_index = 0;
		node_index = 0;
		skeleton_index = 0;
		materials_index = 0;
		faces_index = 0;
		lastMat = "";

		while (smd.ftell() < smd.size()) {
			line = smd.readline();
			//pmxlog::dbg() << "Type:\t" << datatype << std::endl;
			if (line.find("nodes") == 0) {datatype = 1;}
			else if (line.find("skeleton") == 0) {datatype = 2;}
			else if (line.find("triangles") == 0) {datatype = 3;}
			else if (line.find("end") == 0) {datatype = 0;}
			else {
				if (line.size() > 0) {
					switch (datatype) {
						case 1 : {
							line = trim(line);
							node_index = -1;
							if (line.find(" ") != std::string::npos) {
								node_index = int(bitStringAsInt(line.substr(0, line.find(" "))));
								}
							//pmxlog::dbg() << node_index << std::endl;
							if (node_index > -1 && node_index < (signed long)skeleton.count) {
								index = line.find("\"");
								if (index >= 0 && (size_t)index != line.find_last_of("\"")) {
									//pmxlog::dbg() << "(" << line.substr(index + 1, line.find_last_of("\"") - index - 1) << ")" << std::endl;
									skeleton.data[node_index].jpn_name = line.substr(index + 1, line.find_last_of("\"") - index - 1);
									skeleton.data[node_index].eng_name = skeleton.data[node_index].jpn_name;
									//pmxlog::dbg() << "(" << line.substr(line.find_last_of(" ") + 1, -1) << ")" << std::endl;
									skeleton.data[node_index].parent = bitStringAsInt(line.substr(line.find_last_of(" ") + 1, -1));
									}
								}
							break;
							}
						case 2 : {
							if (skeleton_index > 0) {
								line = trim(line);
								try {
									index = bitStringAsInt(line.substr(0, line.find(" ")));
									}
								catch (int i) {
									index = -1;
									}
								if (index > -1 && index < (signed long)skeleton.count) {
									line = trim(line.substr(line.find(" ")));
									skeleton.data[index].position.x = bitStringAsFloat(line.substr(0, line.find(" ")));
									line = trim(line.substr(line.find(" ")));
									skeleton.data[index].position.y = bitStringAsFloat(line.substr(0, line.find(" ")));
									line = trim(line.substr(line.find(" ")));
									skeleton.data[index].position.z = bitStringAsFloat(line.substr(0, line.find(" ")));

									// there are rotations here which i may need to read just to unfold the bones
									line = trim(line.substr(line.find(" ")));
									tmpArr[index].values[12] = bitStringAsFloat(line.substr(0, line.find(" ")));
									line = trim(line.substr(line.find(" ")));
									tmpArr[index].values[13] = bitStringAsFloat(line.substr(0, line.find(" ")));
									line = trim(line.substr(line.find(" ")));
									tmpArr[index].values[14] = bitStringAsFloat(line.substr(0, line.find(" ")));

									tmpArr[index].eulerAsMatrix(tmpArr[index].values[12], tmpArr[index].values[13], tmpArr[index].values[14]);
									tmpArr[index].values[12] = skeleton.data[index].position.x;
									tmpArr[index].values[13] = skeleton.data[index].position.y;
									tmpArr[index].values[14] = skeleton.data[index].position.z;
									}
								}
							else {
								if (line.find("time ") != std::string::npos) {
									//pmxlog::dbg() << "Time:\t" << bitStringAsInt(line.substr(line.find_last_of(" ") + 1, -1)) << std::endl;
									}
								}
							skeleton_index++;
							break;
							}
						case 3 : {
							if (triPos % 4 == 0) {

								//materials.data[materials_index].numFaces+=3;
								matCollection.appendIfUnique(line);
								materials_index = matCollection.findItem(line);

								if (materials_index > -1) {
									currMat = trim(line);
									materials.data[materials_index].eng_name = currMat;
									materials.data[materials_index].jpn_name = currMat;
									if (currMat.find(".") != std::string::npos) {
										if (currMat.size() > 4 && currMat.size() - currMat.find(".") == 4) {
											materials.data[materials_index].eng_name = currMat.substr(0, currMat.size() - 4);
											materials.data[materials_index].jpn_name = materials.data[materials_index].eng_name;
											}
										else {currMat += ".tga";}
										}
									else {
										currMat += ".tga";
										}
									textures.data[materials_index] = currMat;
									materials.data[materials_index].comment = "";
									materials.data[materials_index].ambient.r = 0.5;
									materials.data[materials_index].ambient.g = 0.5;
									materials.data[materials_index].ambient.b = 0.5;
									materials.data[materials_index].diffuse.r = 1.0;
									materials.data[materials_index].diffuse.g = 1.0;
									materials.data[materials_index].diffuse.b = 1.0;
									materials.data[materials_index].diffuse.a = 1.0;
									materials.data[materials_index].specular.r = 0.0;
									materials.data[materials_index].specular.g = 1.0;
									materials.data[materials_index].specular.b = 1.0;
									materials.data[materials_index].power = 0.6;
									materials.data[materials_index].edgeColour.r = 0.0;
									materials.data[materials_index].edgeColour.g = 0.0;
									materials.data[materials_index].edgeColour.b = 0.0;
									materials.data[materials_index].edgeColour.a = 1.0;
									materials.data[materials_index].edgeThickness = 1.0;
									materials.data[materials_index].spheremap_type = invalid;
									materials.data[materials_index].toonmap_type = shared;
									materials.data[materials_index].toonmap_index = 0;
									materials.data[materials_index].diffusemap_index = materials_index;
									materials.data[materials_index].spheremap_index = -1;
									materials.data[materials_index].numFaces+=3;
									}
								faces.data[(faces_index * 3) + 0] = (faces_index * 3) + 0;
								faces.data[(faces_index * 3) + 1] = (faces_index * 3) + 2;
								faces.data[(faces_index * 3) + 2] = (faces_index * 3) + 1;
								//materials.data[materials_index].numFaces++;
								faces_index++;
								}
							else {
								line = trim(line);
								if (line.find(" ") != std::string::npos) {
									//materials.data[materials_index].numFaces++;
									//pmxlog::dbg() << line.substr(0, line.find(" ")) << std::endl;
									//pmxlog::dbg() << (vertices_index + 1) << "\t" << vertices.count << std::endl;
									vertices.weight[vertices_index].type = 0;
									vertices.weight[vertices_index].boneid[0] = bitStringAsInt(line.substr(0, line.find(" ")));
									vertices.weight[vertices_index].weight[0] = 1.0;

									line = trim(line.substr(line.find(" ")));
									vertices.position[vertices_index].x = bitStringAsFloat(line.substr(0, line.find(" "))) * mscale;

									line = trim(line.substr(line.find(" ")));
									vertices.position[vertices_index].z = bitStringAsFloat(line.substr(0, line.find(" "))) * mscale;

									line = trim(line.substr(line.find(" ")));
									vertices.position[vertices_index].y = bitStringAsFloat(line.substr(0, line.find(" "))) * mscale;

									line = trim(line.substr(line.find(" ")));
									vertices.normal[vertices_index].x = bitStringAsFloat(line.substr(0, line.find(" ")));

									line = trim(line.substr(line.find(" ")));
									vertices.normal[vertices_index].z = bitStringAsFloat(line.substr(0, line.find(" ")));

									line = trim(line.substr(line.find(" ")));
									vertices.normal[vertices_index].y = bitStringAsFloat(line.substr(0, line.find(" ")));

									line = trim(line.substr(line.find(" ")));
									vertices.texcorrd0[vertices_index].u = bitStringAsFloat(line.substr(0, line.find(" ")));

									line = trim(line.substr(line.find(" ")));
									vertices.texcorrd0[vertices_index].v = 1 + (bitStringAsFloat(line.substr(0, line.find(" "))) * -1);

									if (line.find(" ") != std::string::npos && line.size() > 2) {
										line = trim(line.substr(line.find(" ")));

										weightCount = bitStringAsInt(line.substr(0, line.find(" ")));
										if (weightCount == 1) {
											vertices.weight[vertices_index].type = 0;
											}
										else if (weightCount == 2) {
											vertices.weight[vertices_index].type = 1;
											}
										else {
											vertices.weight[vertices_index].type = 2;
											}
										for (unsigned long w = 0; w < weightCount; w++) {
											line = trim(line.substr(line.find(" ")));
											vertices.weight[vertices_index].boneid[w] = bitStringAsInt(line.substr(0, line.find(" ")));
											line = trim(line.substr(line.find(" ")));
											vertices.weight[vertices_index].weight[w] = bitStringAsFloat(line.substr(0, line.find(" ")));
											}
										}
									vertices_index++;
									}
								}
							triPos++;
							break;
							}
						}
					}
				}
			}


		if (skeleton.count > 0) {
			signed long par;

			Mat4x4 tfm;
			for (unsigned long i = 0; i < skeleton.count; i++) {
				par = skeleton.data[i].parent;
				tfm.identity();
				tfm = tmpArr[i];
				//tfm.print();
				while (par > -1) {
					tfm = tfm.multiply(tmpArr[par]);
					par = skeleton.data[par].parent;
					}
				skeleton.data[i].position.x = tfm.values[12] * mscale;
				skeleton.data[i].position.y = tfm.values[14] * mscale;
				skeleton.data[i].position.z = tfm.values[13] * mscale;
				}

			}

		// generate bone ends since xnalara lacks them
		setBoneEndPoints();

		// Ensure all weights add up to 1.0
		balanceWeights();

		if (matCollection.count() > 0) {
			materials.count = matCollection.count();
			matCollection.free();
			}
		}


	if (tmpArr != NULL) {
		delete[] tmpArr;
		tmpArr = NULL;
		}
	smd.close();
	return true;
	}
