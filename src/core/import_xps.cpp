#include "pmx_mesh.h"

bool pmxmesh::importXnalaraAscii (std::string filename, bool hide_hidden_meshes) {
	/*
	There are a few things that the PMX format is
	picky about

	-MMD only takes UTF16 regardless that UTF8 is in the pmx spec
	-Texture array needs to be clean, no nulls, no duplicates
	-All weights must have valid in-range bone ids, else MMD crashes
	-Two Frames are Required at all times, Root and Exp

	On the xnalara side of things I've found that
	the z component is flipped and possibly that the
	scale from xnalara to mmd is x10 (not verified)

	Anyway as per this function it just reads the ascii file
	and pipes it into the pmx struct

	This ended up being a total pain in the ass since
	On the pmx write side there are no checks to verify
	that data is valid or comatible .
	Also there like no error checking, so really I'm
	not any more ahead then I was before I added this new
	Function lol :'(
	-Corey

	*/
	// Create a Memory File
	memory ascii;

	// Load File into Memory
	ascii.openFile(filename);

	// Do a Pre-Pass to get file counts
	unsigned long bone_count = 0;
	unsigned long mesh_count = 0;
	unsigned long uv_count = 0;
	unsigned long max_uv_count = 0;
	unsigned long max_vert_count = 0;
	unsigned long max_face_count = 0;
	unsigned long max_tex_count = 0;
	std::string* texArray = NULL;
	unsigned long texArrayCount = 0;
	//unsigned long texArrayIndex = 0;
	signed long searchIndex = -1;


	std::string line;
	while (ascii.ftell() < ascii.size()) {
		line = ascii.readline();
		if (line.find(" # bones") != std::string::npos) {
			bone_count = bitStringAsInt(line.substr(0, line.find("#") - 1));
			}
		if (line.find(" # meshes") != std::string::npos) {
			mesh_count = bitStringAsInt(line.substr(0, line.find("#") - 1));
			}
		if (line.find(" # vertices") != std::string::npos) {
			max_vert_count += bitStringAsInt(line.substr(0, line.find("#") - 1));
			}
		if (line.find(" # textures") != std::string::npos) {
			max_tex_count += bitStringAsInt(line.substr(0, line.find("#") - 1));
			}
		if (line.find(" # faces") != std::string::npos) {
			max_face_count += bitStringAsInt(line.substr(0, line.find("#") - 1));
			}
		if (line.find(" # uv layers") != std::string::npos) {
			uv_count = bitStringAsInt(line.substr(0, line.find("#") - 1));
			if (uv_count > max_uv_count) {
				max_uv_count = uv_count;
				}
			}
		}

	pmxlog::dbg() << "bone_count:\t" << bone_count << std::endl;
	pmxlog::dbg() << "mesh_count:\t" << mesh_count << std::endl;
	pmxlog::dbg() << "max_vert_count:\t" << max_vert_count << std::endl;
	pmxlog::dbg() << "max_tex_count:\t" << max_tex_count << std::endl;
	pmxlog::dbg() << "max_face_count:\t" << max_face_count << std::endl;
	pmxlog::dbg() << "uv_count:\t" << uv_count << std::endl;

	// Configure pmx file to write to
	header.flags.enumencoding = UTF16;
	header.flags.vert_size = 4;
	header.flags.tex_size = 4;
	header.flags.mat_size = 4;
	header.flags.bone_size = 4;
	header.flags.morph_size = 4;
	header.flags.rbody_size = 4;
	if (max_vert_count > 0) {
		vertices.count = max_vert_count;
		vertices.position = new p3[max_vert_count];
		vertices.normal = new p3[max_vert_count];
		vertices.texcorrd0 = new uv[max_vert_count];
		vertices.weight = new pmx_weight[max_vert_count];
		vertices.edgeScale = new float[max_vert_count];
		if (max_uv_count > 1) {
			header.flags.uv_count = max_uv_count - 1;
			vertices.uv_count = header.flags.uv_count;
			vertices.texcorrd1 = new p4*[header.flags.uv_count];
			for (unsigned long u = 0; u < header.flags.uv_count; u++) {
				vertices.texcorrd1[u] = new p4[max_vert_count];
				}
			}
		}
	if (max_face_count > 0) {
		faces.count = max_face_count * 3;
		faces.data = new unsigned long[faces.count];
		}
	if (max_tex_count > 0) {
		texArray = new std::string[max_tex_count];
		for (unsigned long t = 0; t < max_tex_count; t++) {
			texArray[t] = "";
			}
		}
	if (mesh_count > 0) {
		materials.count = mesh_count;
		materials.data = new pmx_material_info[mesh_count];
		}
	if (bone_count > 0) {
		skeleton.count = bone_count;
		skeleton.data = new pmx_skeleton_data[bone_count];
		}

	// Read Ascii File into Pmx File
	std::string matName;
	//bool hideMat = false;
	unsigned long tex_index = 0;
	unsigned long msh_index = 0;
	unsigned long vtx_index = 0;
	unsigned long ply_index = 0;
	unsigned long face_offset = 0;

	double mscale = 10.0;

	ascii.seek(0, set);
	texArrayCount = 0;
	line = ascii.readline();
	if (line.find(" # bones") != std::string::npos) {
		line = ascii.readline();
		for (unsigned long d = 0; d < bone_count; d++) {
			skeleton.data[d].eng_name = trim(line);
			skeleton.data[d].jpn_name = skeleton.data[d].eng_name;

			if (ucase(skeleton.data[d].eng_name).find("UNUSED") != std::string::npos) {
				skeleton.data[d].flags.isVisible = false;
				}
			if (ucase(skeleton.data[d].eng_name).find("ROOT GROUND") != std::string::npos) {
				skeleton.data[d].flags.isVisible = false;
				}

			line = ascii.readline();
			if (line.find(" # parent index") != std::string::npos) {
				skeleton.data[d].parent = bitStringAsInt(line.substr(0, line.find("#") - 1));
				}
			else {
				skeleton.data[d].parent = bitStringAsInt(line);
				}
			line = ascii.readline();
			skeleton.data[d].position.x = bitStringAsFloat(line.substr(0, line.find(" "))) * mscale;
			line = line.substr(line.find(" ") + 1);
			skeleton.data[d].position.y = bitStringAsFloat(line.substr(0, line.find(" "))) * mscale;
			line = line.substr(line.find(" ") + 1);
			skeleton.data[d].position.z = bitStringAsFloat(line) * -mscale;
			line = ascii.readline();
			}
		}
	if (line.find(" # meshes") != std::string::npos) {
		line =ascii.readline();
		for (unsigned long d = 0; d < mesh_count; d++) {
			//pmxlog::dbg() << "Mesh " << (d + 1) << std::endl;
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
			materials.data[d].power = 10.0;
			materials.data[d].edgeColour.r = 0.0;
			materials.data[d].edgeColour.g = 0.0;
			materials.data[d].edgeColour.b = 0.0;
			materials.data[d].edgeColour.a = 1.0;
			materials.data[d].edgeThickness = 1.0;

			// read mesh name
			matName = trim(line);
			pmxlog::dbg() << matName << std::endl;
			materials.data[d].eng_name = matName;
			materials.data[d].jpn_name = materials.data[d].eng_name;


			// Check if there is possibly shader data in mesh name, probably there is
			if (matName.find("_") != std::string::npos) {
				// Remove that crap form the name
				matName = removeRenderGroupFromMatName(matName);

				// Store comment to material
				if (materials.data[d].eng_name.find(matName) != std::string::npos) {
					materials.data[d].comment += "\r\nRenderGroup:\t";
					materials.data[d].comment += materials.data[d].eng_name.substr(0, materials.data[d].eng_name.find(matName) - 1);

					if (materials.data[d].eng_name.find(matName) + matName.size() < materials.data[d].eng_name.size()) {
						materials.data[d].comment += "\r\nParameters:\t";
						materials.data[d].comment += Replace(materials.data[d].eng_name.substr(materials.data[d].eng_name.find(matName) + matName.size() + 1), "_", ", ");
						}
					}


				if (hide_hidden_meshes) {
					if (matName.substr(0, 1) == "+" || matName.substr(0, 1) == "-") {
						materials.data[d].diffuse.a = 0.0;
						matName = matName.substr(1);
						}
					}

				materials.data[d].eng_name = matName;
				materials.data[d].jpn_name = materials.data[d].eng_name;

				matName = lcase(matName);

				if (hide_hidden_meshes) {
					if (matName == "thorglowbelt" || matName == "handgunhandleft" || matName == "handgunhandright" || matName == "handgunholsterleft" || matName == "handgunholsterright" || matName == "thorgauntletleft" || matName == "thorgauntletright" || matName == "thorbelt1" || matName == "thorbelt2" || matName == "thorglowgauntletleft" || matName == "thorglowgauntletright") {
						materials.data[d].diffuse.a = 0.0;
						}
					}
				}

			materials.data[d].spheremap_type = invalid;
			materials.data[d].toonmap_type = shared;
			materials.data[d].toonmap_index = 0;
			materials.data[d].diffusemap_index = -1;
			materials.data[d].spheremap_index = -1;

			//pmxlog::dbg() << (msh_index + 1) << "\t" << materials.data[d].eng_name << std::endl;
			line = ascii.readline();
			uv_count = 0;
			max_vert_count = 0;
			if (line.find(" # uv layers") != std::string::npos) {
				uv_count = bitStringAsInt(line.substr(0, line.find("#") - 1));
				line = ascii.readline();
				}
			if (line.find(" # textures") != std::string::npos) {
				max_tex_count = bitStringAsInt(line.substr(0, line.find("#") - 1));
				line = ascii.readline();
				for (unsigned long u = 0; u < max_tex_count; u++) {
					line = trim(line);
					if (line.find(":") != std::string::npos) {
						line = filenameFromPath(line);
						}
					if (u <= 2 && trim(line) != "") {
						// need to check if string is in the array
						searchIndex = -1;
						for (unsigned long t = 0; t < texArrayCount; t++) {
							if (texArray[t] == line) {
								searchIndex = t;
								break;
								}
							}
						if (searchIndex < 0) {
							texArray[texArrayCount] = line;
							searchIndex = texArrayCount;
							texArrayCount++;
							}
						if (u == 0) {
							materials.data[d].diffusemap_index = searchIndex;
							}
						else if (u == 1) {
							materials.data[d].spheremap_index = searchIndex;
							}
						}
					line = ascii.readline();
					if (line.find("# uv layer index") != std::string::npos) {
						line = ascii.readline();
						}
					tex_index++;
					}
				}
			if (line.find(" # vertices") != std::string::npos) {
				pmxlog::dbg() << "reading Verts.." << std::endl;
				max_vert_count = bitStringAsInt(line.substr(0, line.find("#") - 1));
				line = ascii.readline();
				for (unsigned long v = 0; v < max_vert_count; v++) {
					vertices.position[vtx_index].x = bitStringAsFloat(line.substr(0, line.find(" "))) * mscale;
					line = line.substr(line.find(" ") + 1);
					vertices.position[vtx_index].y = bitStringAsFloat(line.substr(0, line.find(" "))) * mscale;
					line = line.substr(line.find(" ") + 1);
					vertices.position[vtx_index].z = bitStringAsFloat(line) * -mscale;

					line = ascii.readline();
					vertices.normal[vtx_index].x = bitStringAsFloat(line.substr(0, line.find(" ")));
					line = line.substr(line.find(" ") + 1);
					vertices.normal[vtx_index].y = bitStringAsFloat(line.substr(0, line.find(" ")));
					line = line.substr(line.find(" ") + 1);
					vertices.normal[vtx_index].z = bitStringAsFloat(line) * -1.0;
					line = ascii.readline(); // colours
					line = ascii.readline(); // UV

					if (uv_count > 0) {
						vertices.texcorrd0[vtx_index].u = bitStringAsFloat(line.substr(0, line.find(" ")));
						line = line.substr(line.find(" ") + 1);
						vertices.texcorrd0[vtx_index].v = bitStringAsFloat(line);
						line = ascii.readline(); // boneid
						for (unsigned long u = 1; u < uv_count; u++) {
							vertices.texcorrd1[u - 1][vtx_index].x = bitStringAsFloat(line.substr(0, line.find(" ")));
							line = line.substr(line.find(" ") + 1);
							vertices.texcorrd1[u - 1][vtx_index].y = bitStringAsFloat(line);
							line = ascii.readline();
							}
						}
					vertices.weight[vtx_index].type = 2;
					vertices.weight[vtx_index].boneid[0] = bitStringAsInt(line.substr(0, line.find(" ")));
					line = line.substr(line.find(" ") + 1);
					vertices.weight[vtx_index].boneid[1] = bitStringAsInt(line.substr(0, line.find(" ")));
					line = line.substr(line.find(" ") + 1);
					vertices.weight[vtx_index].boneid[2] = bitStringAsInt(line.substr(0, line.find(" ")));
					line = line.substr(line.find(" ") + 1);
					vertices.weight[vtx_index].boneid[3] = bitStringAsInt(line);

					line = ascii.readline(); // weight
					vertices.weight[vtx_index].weight[0] = bitStringAsFloat(line.substr(0, line.find(" ")));
					line = line.substr(line.find(" ") + 1);
					vertices.weight[vtx_index].weight[1] = bitStringAsFloat(line.substr(0, line.find(" ")));
					line = line.substr(line.find(" ") + 1);
					vertices.weight[vtx_index].weight[2] = bitStringAsFloat(line.substr(0, line.find(" ")));
					line = line.substr(line.find(" ") + 1);
					vertices.weight[vtx_index].weight[3] = bitStringAsFloat(line);
					line = ascii.readline();

					vertices.edgeScale[vtx_index] = 1.0;

					vtx_index++;
					}

				}
			if (line.find(" # faces") != std::string::npos) {
				pmxlog::dbg() << "reading Faces.." << std::endl;
				//pmxlog::dbg() << line << std::endl;
				if (line.find("#") != std::string::npos) {
					materials.data[d].numFaces = bitStringAsInt(line.substr(0, line.find("#") - 1)) * 3;
					}
				//else {
				//	pmxlog::dbg() << "Error:\t" << trim(line) << std::endl;

				//	}
				line = ascii.readline();
				for (unsigned long f = 0; f < materials.data[d].numFaces / 3; f++) {
					faces.data[ply_index + 0] = face_offset + bitStringAsInt(line.substr(0, line.find(" ")));
					line = line.substr(line.find(" ") + 1);
					faces.data[ply_index + 1] = face_offset + bitStringAsInt(line.substr(0, line.find(" ")));
					line = line.substr(line.find(" ") + 1);
					faces.data[ply_index + 2] = face_offset + bitStringAsInt(trim(line));
					line = ascii.readline();
					ply_index+=3;
					}
				face_offset+=max_vert_count;
				}
			msh_index++;
			}
		}


	// generate bone ends since xnalara lacks them
	setBoneEndPoints();

	// Ensure all weights add up to 1.0
	balanceWeights();

	// commit texArray to memory file
	if (texArrayCount > 0) {
		textures.count = texArrayCount;
		textures.data = new std::string[textures.count];
		for (unsigned long t = 0; t < textures.count; t++) {
			textures.data[t] = texArray[t];
			//pmxlog::dbg() << "Tex: " << textures.data[t] << std::endl;
			}
		}

	// free ascii file from memory
	if (texArray != NULL) {
		delete[] texArray;
		texArrayCount = 0;
		}
	ascii.close();
	return true;
	}
bool pmxmesh::importXnalaraMesh (std::string filename, bool hide_hidden_meshes) {
	double mscale = 10.0;

	// Configure pmx file to write to
	header.flags.enumencoding = UTF16;
	header.flags.vert_size = 4;
	header.flags.tex_size = 4;
	header.flags.mat_size = 4;
	header.flags.bone_size = 4;
	header.flags.morph_size = 4;
	header.flags.rbody_size = 4;

	// assume the file is a normal xnalara binary
	bool isXNAaraL = false;

	// create a memory file to store the file to
	memory xpsfile;

	// load file into memory
	xpsfile.openFile(filename);

	// try to identify file has correct header
	unsigned long bone_count = 0;
	unsigned long magic_number = xpsfile.readlong();
	unsigned long mesh_count = 0;
	unsigned long meshpos = 0;
	unsigned long vertpos = 0;
	unsigned long max_tex_count = 0;
	unsigned long max_uv_count = 0;
	unsigned long max_vert_count = 0;
	unsigned long max_face_count = 0;
	unsigned long vertexCount = 0;
	unsigned long faceCount = 0;
	unsigned long textureCount;
	unsigned long uv_count = 0;
	std::string* texArray = NULL;
	unsigned long texArrayCount = 0;
	//unsigned long texArrayIndex = 0;
	signed long searchIndex = -1;
	bool hasTangents = false;
	bool didTangentTest = false;
	bool hasWeightCounter = false;
	bool didWeightCounterTest = false;
	unsigned long WeightCount = 0;
	float weight_test = 0.0;
	std::string line;
	std::string renderGroupParams = "";

	if (xpsfile.size() >= 8) {
		xpsfile.seek(0, seekType::set);
		line = xpsfile.readstring(8, 0, false);
		xpsfile.seek(4, seekType::set);
		}


	if (line.find("#") != std::string::npos) {
		// header may be the ascii version, load into ascii loader
		xpsfile.close();
		return (importXnalaraAscii(filename));
		}
	else if (magic_number == 323232) {
		// header is binary variant by XNAaraL
		isXNAaraL = true;

		// Try to read XNAaraL's Posing Studio header
		unsigned short ver_major = xpsfile.readshort();
		unsigned short ver_minor = xpsfile.readshort();
		std::string XNAaraL = xpsfile.readstring(xpsfile.readbyte(), 0, isXNAaraL);
		unsigned long settingsLen = xpsfile.readlong();
		std::string compNetworkName = xpsfile.readstring(xpsfile.readbyte(), 0, isXNAaraL);
		std::string compUserName = xpsfile.readstring(xpsfile.readbyte(), 0, isXNAaraL);
		std::string fullFilename = xpsfile.readstring(xpsfile.readbyte(), 0, isXNAaraL);


		pmxlog::dbg() << XNAaraL << " is Watching You" << std::endl;
		pmxlog::dbg() << "Your Computers Name:\t" << compNetworkName << std::endl;
		pmxlog::dbg() << "Your User Name:\t" << compUserName << std::endl;
		pmxlog::dbg() << "Your Files:\t" << fullFilename << std::endl;

		// Disables Inline Tests, instead use johns versions to determine states
		didTangentTest = true;
		didWeightCounterTest = true;
		// adopt john's method to determine tangents by testing the version number
		if (ver_major <= 2 && ver_minor <= 12) {
			hasTangents = true;

			}
		// adopt john's method to determine variable weights by testing the version number
		if (ver_major >= 3) {
			hasWeightCounter = true;

			}
		if (ver_major <= 1 && ver_minor <= 12) {	//if (ver_major <= 1 && ver_minor <= 12) {
			xpsfile.seek(settingsLen * 4, cur);
			}
		else {
			unsigned long optInfo = 0;
			unsigned long optcount = 0;
			unsigned long optType = 0;
			unsigned long items = 0;
			//unsigned long waste = 0;
			unsigned long valuesRead = 0;
			xpsfile.seek(4, cur);
			valuesRead += 1 * 4;
			items = xpsfile.readlong();
			valuesRead += 1 * 4;
			for (unsigned int i = 0; i < items; i++) {
				optType = xpsfile.readlong();
				valuesRead += 1 * 4;
				optcount = xpsfile.readlong();
				valuesRead += 1 * 4;
				optInfo = xpsfile.readlong();
				valuesRead += 1 * 4;

				if (optType == 0xFF) {
					if (optcount > 0) {
						xpsfile.seek(4 * optcount, cur);
						//for (unsigned int i = 0; i < optcount; i++) {
						//	waste = xpsfile.readlong();
						//	}
						}
					valuesRead += optcount * 2;
					}
				else if (optType == 2) {
					if (optcount > 0) {
						xpsfile.seek(4 * 2 * optcount, cur);
						//for (unsigned int i = 0; i < (optcount * 2); i++) {
						//	waste = xpsfile.readlong();
						//	}
						}
					valuesRead += optcount * 2 * 4;
					}
				else if (optType == 1) {
					std::string poseBytes = "";
					if (optcount > 0) {
						for (unsigned int i = 0; i < optInfo; i++) {
							poseBytes += xpsfile.readstring(-1, 0x0A);
							}
						}
					unsigned long poseLenght = roundToMultiple(optcount, 4);
					unsigned long emptyBytes = poseLenght - optcount;
					xpsfile.seek(emptyBytes, cur);
					//poseString = bin_ops.decodeBytes(poseBytes);
					//bonesPose = read_ascii_xps.poseData(poseString);
					unsigned long readCount = roundToMultiple(optcount, 4);
					valuesRead += readCount;
					}
				else {
					unsigned long loopStart = floordiv(valuesRead, 4);
					unsigned long loopFinish = settingsLen;
					for (unsigned int i = loopStart; i < loopFinish; i++) {
						xpsfile.seek(4, cur);//waste = xpsfile.readlong();
						}
					}
				}
			}

		// Set Correct Bone Count
		bone_count = xpsfile.readlong();
		}
	else {
		bone_count = magic_number;
		}
	pmxlog::dbg() << "bone_count:\t" << bone_count << std::endl;
	// If there is a valid bone count, file is assumed to be correct
	if (bone_count < 323232) {
		// Read bones into pmx memory file
		pmxlog::dbg() << "BoneCount:\t" << bone_count << std::endl;
		if (bone_count > 0) {
			skeleton.count = bone_count;
			skeleton.data = new pmx_skeleton_data[bone_count];

			for (unsigned int i = 0; i < bone_count; i++) {
				skeleton.data[i].eng_name = xpsfile.readstring(xpsfile.readbyte(), 0, isXNAaraL);
				//pmxlog::dbg() << "bone[" << i << "]:\t" << skeleton.data[i].eng_name << std::endl;
				skeleton.data[i].jpn_name = skeleton.data[i].eng_name;
				if (ucase(skeleton.data[i].eng_name).find("UNUSED") != std::string::npos) {
					skeleton.data[i].flags.isVisible = false;
					}
				if (ucase(skeleton.data[i].eng_name).find("ROOT GROUND") != std::string::npos) {
					skeleton.data[i].flags.isVisible = false;
					}
				skeleton.data[i].parent = xpsfile.readshort();
				if (skeleton.data[i].parent >= 0xFFFF) {
					skeleton.data[i].parent = -1;
					}
				skeleton.data[i].position.x = xpsfile.readfloat() * mscale;
				skeleton.data[i].position.y = xpsfile.readfloat() * mscale;
				skeleton.data[i].position.z = xpsfile.readfloat() * -mscale;
				}
			}
		else {
			skeleton.count = 1;
			skeleton.data = new pmx_skeleton_data[1];
			skeleton.data[0].eng_name = "ROOT GROUND";
			skeleton.data[0].jpn_name = "ROOT GROUND";
			}
		mesh_count = xpsfile.readlong();




if (mesh_count > 0) {
    meshpos = xpsfile.ftell();

    for (unsigned int i = 0; i < mesh_count; i++) {

        xpsfile.readstring(xpsfile.readbyte());

        uv_count = xpsfile.readlong();
        textureCount = xpsfile.readlong();
        max_tex_count += textureCount;

        if (uv_count > max_uv_count) { max_uv_count = uv_count; }

        if (textureCount > 0) {
            for (unsigned int ii = 0; ii < textureCount; ii++) {
                xpsfile.readstring(xpsfile.readbyte());
                xpsfile.seek(4, cur);
            }
        }

        vertexCount = xpsfile.readlong();
        max_vert_count += vertexCount;

        if (vertexCount > 0) {
            if (!didWeightCounterTest) {
                hasWeightCounter = true;
                vertpos = xpsfile.ftell();

                // Skip to the weight block probe area
                xpsfile.seek((28 + (8 * uv_count)), seekType::cur);

                WeightCount = xpsfile.readshort();
                if (WeightCount <= (int)bone_count && WeightCount > 0) {
                    for (unsigned int v = 0; v < (unsigned)WeightCount; v++) {
                        if (xpsfile.readshort() >= (short)bone_count) {
                            hasWeightCounter = false;
                            break;
                        }
                    }
                    if (hasWeightCounter) {
                        weight_test = 0.0f;
                        for (unsigned int v = 0; v < (unsigned)WeightCount; v++) {
                            weight_test += xpsfile.readfloat();
                        }
                        if (weight_test > 1.1f || weight_test < 0.0f) {
                            hasWeightCounter = false;
                        }
                    }
                } else {
                    hasWeightCounter = false;
                }
                didWeightCounterTest = true;
                xpsfile.seek(vertpos, seekType::set);
            }

            if (!didTangentTest) {
                vertpos = xpsfile.ftell();
                xpsfile.seek((28 + (8 * uv_count)), seekType::cur);

                WeightCount = 4;
                if (hasWeightCounter) {
                    WeightCount = xpsfile.readshort();
                }

                for (unsigned int v = 0; v < (unsigned)WeightCount; v++) {
                    if (xpsfile.readshort() >= (short)bone_count) {
                        hasTangents = true;
                    }
                }

                if (!hasTangents) {
                    weight_test = 0.0f;
                    for (unsigned int v = 0; v < 4; v++) {
                        weight_test += xpsfile.readfloat();
                    }
                    if (weight_test > 1.1f || weight_test < 0.0f) {
                        hasTangents = true;
                    }
                }

                xpsfile.seek(vertpos, seekType::set);
                didTangentTest = true;
            }

            if (hasWeightCounter) {
                for (unsigned int v = 0; v < (unsigned)vertexCount; v++) {
                    xpsfile.seek(28, seekType::cur);               // pos(12) + norm(12) + tangflag(4)
                    xpsfile.seek(uv_count * 8, seekType::cur);      // base UVs
                    xpsfile.seek(xpsfile.readshort() * 6, seekType::cur); // weight block size (ids+weights)
                    if (hasTangents) { xpsfile.seek(uv_count * 16, seekType::cur); } // extra tangents per UV set
                }
            } else {
                if (hasTangents) {
                    xpsfile.seek(vertexCount * (52 + (uv_count * 24)), seekType::cur);
                } else {
                    xpsfile.seek(vertexCount * (52 + (uv_count * 8)), seekType::cur);
                }
            }
        }

        faceCount = xpsfile.readlong() * 3;
        max_face_count += faceCount;
        if (faceCount > 0) {
            xpsfile.seek(faceCount * 4, seekType::cur);
        }
    }

    if (max_vert_count > 0) {
        vertices.count   = max_vert_count;
        vertices.position  = new p3[max_vert_count];
        vertices.normal    = new p3[max_vert_count];
        vertices.texcorrd0 = new uv[max_vert_count];
        vertices.weight    = new pmx_weight[max_vert_count];
        vertices.edgeScale = new float[max_vert_count];

        for (unsigned long i = 0; i < max_vert_count; ++i) {
            vertices.position[i]  = p3{0.0f, 0.0f, 0.0f};
            vertices.normal[i]    = p3{0.0f, 0.0f, 1.0f};
            vertices.texcorrd0[i] = uv{0.0f, 0.0f};
            vertices.edgeScale[i] = 1.0f;
            { pmx_weight z; z.type = 0; for (int k = 0; k < 4; k++) { z.boneid[k] = 0; z.weight[k] = 0.0f; } for (int k = 0; k < 9; k++) z.quat[k] = 0.0f; vertices.weight[i] = z; }
        }

        if (max_uv_count > 1) {
            header.flags.uv_count = max_uv_count - 1;
            vertices.uv_count = header.flags.uv_count;
            vertices.texcorrd1 = new p4*[header.flags.uv_count];
            for (unsigned long u = 0; u < header.flags.uv_count; u++) {
                vertices.texcorrd1[u] = new p4[max_vert_count];
                for (unsigned long i = 0; i < max_vert_count; ++i) {
                    vertices.texcorrd1[u][i] = p4{0.0f, 0.0f, 0.0f, 0.0f};
                }
            }
        }
    }

    if (max_face_count > 0) {
        faces.count = max_face_count;
        faces.data  = new unsigned long[faces.count];
    }

    if (max_tex_count > 0) {
        texArray = new std::string[max_tex_count];
        for (unsigned long t = 0; t < max_tex_count; t++) {
            texArray[t] = "";
        }
    }

    if (mesh_count > 0) {
        materials.count = mesh_count;
        materials.data  = new pmx_material_info[mesh_count];
    }

    xpsfile.seek(meshpos, seekType::set);
    std::string matName;
    std::string texName;

    unsigned long tex_index = 0;
    unsigned long msh_index = 0;
    unsigned long vtx_index = 0;
    unsigned long ply_index = 0;
    unsigned long face_offset = 0;

    for (unsigned long d = 0; d < mesh_count; d++) {

        materials.data[d].comment = "";
        materials.data[d].ambient.r = 0.5f;
        materials.data[d].ambient.g = 0.5f;
        materials.data[d].ambient.b = 0.5f;
        materials.data[d].diffuse.r = 1.0f;
        materials.data[d].diffuse.g = 1.0f;
        materials.data[d].diffuse.b = 1.0f;
        materials.data[d].diffuse.a = 1.0f;
        materials.data[d].specular.r = 0.5f;
        materials.data[d].specular.g = 0.5f;
        materials.data[d].specular.b = 0.5f;
        materials.data[d].power = 10.0f;
        materials.data[d].edgeColour.r = 0.0f;
        materials.data[d].edgeColour.g = 0.0f;
        materials.data[d].edgeColour.b = 0.0f;
        materials.data[d].edgeColour.a = 1.0f;
        materials.data[d].edgeThickness = 1.0f;
        materials.data[d].spheremap_type = invalid;
        materials.data[d].toonmap_type = shared;
        materials.data[d].toonmap_index = 0;
        materials.data[d].diffusemap_index = -1;
        materials.data[d].spheremap_index = -1;

        matName = xpsfile.readstring(xpsfile.readbyte(), 0, isXNAaraL);
        materials.data[d].eng_name = matName;
        materials.data[d].jpn_name = matName;

        if (matName.find("_") != std::string::npos) {

            matName = removeRenderGroupFromMatName(matName);

            materials.data[d].comment += "\r\nRenderGroup:\t";
            materials.data[d].comment += materials.data[d].eng_name.substr(0, materials.data[d].eng_name.find(matName) - 1);
            renderGroupParams = materials.data[d].eng_name.substr(materials.data[d].eng_name.find(matName) + matName.length());
            if (renderGroupParams.length() > 0 && renderGroupParams.find("_") != std::string::npos) {
                materials.data[d].comment += "\r\nParameters:\t";
                materials.data[d].comment += Replace(materials.data[d].eng_name.substr(materials.data[d].eng_name.find(matName) + matName.size() + 1), "_", ", ");
            }

            if (hide_hidden_meshes && matName.length() > 0) {
                if (matName.substr(0, 1) == "+" || matName.substr(0, 1) == "-") {
                    materials.data[d].diffuse.a = 0.0f;
                    matName = matName.substr(1);
                }
            }

            materials.data[d].eng_name = matName;
            materials.data[d].jpn_name = matName;

            matName = lcase(matName);

            if (hide_hidden_meshes) {
                if (matName == "thorglowbelt" || matName == "handgunhandleft" || matName == "handgunhandright" || matName == "handgunholsterleft" || matName == "handgunholsterright" || matName == "thorgauntletleft" || matName == "thorgauntletright" || matName == "thorbelt1" || matName == "thorbelt2" || matName == "thorglowgauntletleft" || matName == "thorglowgauntletright") {
                    materials.data[d].diffuse.a = 0.0f;
                }
            }
        }

        uv_count = xpsfile.readlong();
        textureCount = xpsfile.readlong();

        if (textureCount > 0) {
            for (unsigned long u = 0; u < textureCount; u++) {
                texName = filenameFromPath(xpsfile.readstring(xpsfile.readbyte(), 0, isXNAaraL));
                xpsfile.seek(4, cur);

                if (u <= 2) {
                    searchIndex = -1;
                    for (unsigned long t = 0; t < texArrayCount; t++) {
                        if (texArray[t] == texName) {
                            searchIndex = (long)t;
                            break;
                        }
                    }
                    if (searchIndex < 0) {
                        texArray[texArrayCount] = texName;
                        searchIndex = (long)texArrayCount;
                        texArrayCount++;
                    }
                    if (u == 0) {
                        materials.data[d].diffusemap_index = searchIndex;
                    } else if (u == 1) {
                        materials.data[d].spheremap_index = searchIndex;
                    }
                }
                tex_index++;
            }
        }

        vertexCount = xpsfile.readlong();

        if (vertexCount > 0) {
            for (unsigned long v = 0; v < vertexCount; v++) {

                vertices.position[vtx_index].x = xpsfile.readfloat() * mscale;
                vertices.position[vtx_index].y = xpsfile.readfloat() * mscale;
                vertices.position[vtx_index].z = xpsfile.readfloat() * -mscale;

                vertices.normal[vtx_index].x = xpsfile.readfloat();
                vertices.normal[vtx_index].y = xpsfile.readfloat();
                vertices.normal[vtx_index].z = xpsfile.readfloat() * -1.0f;

                xpsfile.seek(4, cur); // skip unknown/flags

                if (uv_count > 0) {
                    vertices.texcorrd0[vtx_index].u = xpsfile.readfloat();
                    vertices.texcorrd0[vtx_index].v = xpsfile.readfloat();

                    if (uv_count > 1) {
                        for (unsigned long u = 0; u < uv_count - 1; u++) {
                            vertices.texcorrd1[u][vtx_index].x = xpsfile.readfloat();
                            vertices.texcorrd1[u][vtx_index].y = xpsfile.readfloat();
                            // z/w were zeroed earlier
                        }
                    }
                }

                // -------- Weights (robust parse + normalization) ----------
                WeightCount = 4;
                if (hasWeightCounter) { WeightCount = xpsfile.readshort(); }
                if (WeightCount < 1)   { WeightCount = 1; }

                if (hasTangents) { xpsfile.seek(16 * uv_count, cur); }

                // Type mapping (keep your previous '2' for 4 influences)
                // 1->BDEF1, 2->BDEF2/SDEF, 4->BDEF4/QDEF (common mapping; adjust if needed)
                vertices.weight[vtx_index].type =
                    (WeightCount <= 1) ? 0 : ((WeightCount <= 2) ? 1 : 2);

                // Read exactly WeightCount bone IDs then weights; store up to 4
                const float TINY = 1e-6f;

                for (int k = 0; k < 4; ++k) {
                    vertices.weight[vtx_index].boneid[k] = 0;
                    vertices.weight[vtx_index].weight[k] = 0.0f;
                }

                // Bone IDs
                for (int k = 0; k < WeightCount; ++k) {
                    short bid = xpsfile.readshort();
                    if (k < 4) {
                        if (bid < 0 || (unsigned)bid >= bone_count) bid = 0;
                        vertices.weight[vtx_index].boneid[k] = (unsigned short)bid;
                    }
                }

                // Weights
                float sum = 0.0f;
                for (int k = 0; k < WeightCount; ++k) {
                    float w = xpsfile.readfloat();
                    if (k < 4) {
                        if (!std::isfinite(w) || w < 0.0f) w = 0.0f;
                        if (w > 1.0f) w = 1.0f;
                        if (std::fabs(w) < TINY) w = 0.0f;
                        vertices.weight[vtx_index].weight[k] = w;
                        sum += w;
                    }
                }

                // Normalize / fix degenerate
                if (!(sum > TINY)) {
                    // give full weight to first valid slot
                    vertices.weight[vtx_index].weight[0] = 1.0f;
                    vertices.weight[vtx_index].weight[1] = 0.0f;
                    vertices.weight[vtx_index].weight[2] = 0.0f;
                    vertices.weight[vtx_index].weight[3] = 0.0f;
                } else {
                    for (int k = 0; k < 4; ++k) {
                        vertices.weight[vtx_index].weight[k] /= sum;
                    }
                    // Push residual to dominant component to get exact 1.0
                    int max_i = 0;
                    for (int k = 1; k < 4; ++k) {
                        if (vertices.weight[vtx_index].weight[k] > vertices.weight[vtx_index].weight[max_i]) max_i = k;
                    }
                    float sum2 = vertices.weight[vtx_index].weight[0] + vertices.weight[vtx_index].weight[1]
                               + vertices.weight[vtx_index].weight[2] + vertices.weight[vtx_index].weight[3];
                    if (std::isfinite(sum2) && std::fabs(sum2 - 1.0f) > 1e-6f) {
                        vertices.weight[vtx_index].weight[max_i] += (1.0f - sum2);
                    }
                }

                vertices.edgeScale[vtx_index] = 1.0f;
                vtx_index++;
                // ----------------------------------------------------------
            }
        }

        materials.data[d].numFaces = xpsfile.readlong() * 3;

        if (materials.data[d].numFaces > 0) {
            for (unsigned long f = 0; f < materials.data[d].numFaces / 3; f++) {
                faces.data[ply_index + 0] = face_offset + xpsfile.readlong();
                faces.data[ply_index + 1] = face_offset + xpsfile.readlong();
                faces.data[ply_index + 2] = face_offset + xpsfile.readlong();
                ply_index += 3;
            }
            face_offset += vertexCount;
        }
        msh_index++;
    }
}




		}

	// generate bone ends since xnalara lacks them
	setBoneEndPoints();

	// Ensure all weights add up to 1.0
	balanceWeights();

	// commit texArray to memory file
	if (texArrayCount > 0) {
		textures.count = texArrayCount;
		textures.data = new std::string[textures.count];
		for (unsigned long t = 0; t < textures.count; t++) {
			textures.data[t] = texArray[t];
			//pmxlog::dbg() << "0Tex: " << textures.data[t] << std::endl;
			}
		}

	// free ascii file from memory
	if (texArray != NULL) {
		delete[] texArray;
		texArrayCount = 0;
		}
	xpsfile.close();


	return true;
	}
