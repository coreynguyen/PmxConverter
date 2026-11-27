#include "xnalara_mesh.h"



xps_render_groups::xps_render_groups () {
	count = 41;
	for (unsigned char i = 0; i < count; i++) {
		renderGroup[i].id = i + 1;
		renderGroup[i].shading = xps_render_group_shading::xps_syes;
		renderGroup[i].highlights = xps_render_group_highlights::xps_hyes;
		renderGroup[i].alpha = true;
		renderGroup[i].poseable = true;
		for (unsigned char t = 0; t < 7; t++) {
			renderGroup[i].texture[t] = xps_render_group_maps::xps_nomap;
			}
		switch (renderGroup[i].id) {
			case 1:
				renderGroup[i].alpha = false;
				renderGroup[i].count = 6;
				renderGroup[i].texture[0] = xps_render_group_maps::xps_diffuse;
				renderGroup[i].texture[1] = xps_render_group_maps::xps_light;
				renderGroup[i].texture[2] = xps_render_group_maps::xps_normal;
				renderGroup[i].texture[3] = xps_render_group_maps::xps_mask;
				renderGroup[i].texture[4] = xps_render_group_maps::xps_bump1;
				renderGroup[i].texture[5] = xps_render_group_maps::xps_bump2;
				break;
			case 2:
				renderGroup[i].alpha = false;
				renderGroup[i].bump1 = false;
				renderGroup[i].bump2 = false;
				renderGroup[i].count = 3;
				renderGroup[i].texture[0] = xps_render_group_maps::xps_diffuse;
				renderGroup[i].texture[1] = xps_render_group_maps::xps_light;
				renderGroup[i].texture[2] = xps_render_group_maps::xps_normal;
				break;
			case 3:
				renderGroup[i].alpha = false;
				renderGroup[i].highlights = xps_render_group_highlights::xps_hno;
				renderGroup[i].bump1 = false;
				renderGroup[i].bump2 = false;
				renderGroup[i].count = 2;
				renderGroup[i].texture[0] = xps_render_group_maps::xps_diffuse;
				renderGroup[i].texture[1] = xps_render_group_maps::xps_light;
				break;
			case 4:
				renderGroup[i].alpha = false;
				renderGroup[i].bump1 = false;
				renderGroup[i].bump2 = false;
				renderGroup[i].count = 2;
				renderGroup[i].texture[0] = xps_render_group_maps::xps_diffuse;
				renderGroup[i].texture[1] = xps_render_group_maps::xps_normal;
				break;
			case 5:
				renderGroup[i].alpha = false;
				renderGroup[i].highlights = xps_render_group_highlights::xps_hno;
				renderGroup[i].bump1 = false;
				renderGroup[i].bump2 = false;
				renderGroup[i].count = 1;
				renderGroup[i].texture[0] = xps_render_group_maps::xps_diffuse;
				break;
			case 6:
				renderGroup[i].bump1 = false;
				renderGroup[i].bump2 = false;
				renderGroup[i].count = 2;
				renderGroup[i].texture[0] = xps_render_group_maps::xps_diffuse;
				renderGroup[i].texture[1] = xps_render_group_maps::xps_normal;
				break;
			case 7:
				renderGroup[i].highlights = xps_render_group_highlights::xps_hno;
				renderGroup[i].bump1 = false;
				renderGroup[i].bump2 = false;
				renderGroup[i].count = 1;
				renderGroup[i].texture[0] = xps_render_group_maps::xps_diffuse;
				break;
			case 8:
				renderGroup[i].bump1 = false;
				renderGroup[i].bump2 = false;
				renderGroup[i].count = 3;
				renderGroup[i].texture[0] = xps_render_group_maps::xps_diffuse;
				renderGroup[i].texture[1] = xps_render_group_maps::xps_light;
				renderGroup[i].texture[2] = xps_render_group_maps::xps_normal;
				break;
			case 9:
				renderGroup[i].highlights = xps_render_group_highlights::xps_hno;
				renderGroup[i].bump1 = false;
				renderGroup[i].bump2 = false;
				renderGroup[i].count = 2;
				renderGroup[i].texture[0] = xps_render_group_maps::xps_diffuse;
				renderGroup[i].texture[1] = xps_render_group_maps::xps_light;
				break;
			case 10:
				renderGroup[i].shading = xps_render_group_shading::xps_sno;
				renderGroup[i].alpha = false;
				renderGroup[i].highlights = xps_render_group_highlights::xps_hno;
				renderGroup[i].bump1 = false;
				renderGroup[i].bump2 = false;
				renderGroup[i].count = 1;
				renderGroup[i].texture[0] = xps_render_group_maps::xps_diffuse;
				break;
			case 11:
				renderGroup[i].shading = xps_render_group_shading::xps_vertex;
				renderGroup[i].alpha = false;
				renderGroup[i].poseable = false;
				renderGroup[i].bump1 = false;
				renderGroup[i].bump2 = false;
				renderGroup[i].count = 2;
				renderGroup[i].texture[0] = xps_render_group_maps::xps_diffuse;
				renderGroup[i].texture[1] = xps_render_group_maps::xps_normal;
				break;
			case 12:
				renderGroup[i].shading = xps_render_group_shading::xps_vertex;
				renderGroup[i].poseable = false;
				renderGroup[i].bump1 = false;
				renderGroup[i].bump2 = false;
				renderGroup[i].count = 2;
				renderGroup[i].texture[0] = xps_render_group_maps::xps_diffuse;
				renderGroup[i].texture[1] = xps_render_group_maps::xps_normal;
				break;
			case 13:
				renderGroup[i].shading = xps_render_group_shading::xps_sno;
				renderGroup[i].alpha = false;
				renderGroup[i].poseable = false;
				renderGroup[i].highlights = xps_render_group_highlights::xps_hno;
				renderGroup[i].bump1 = false;
				renderGroup[i].bump2 = false;
				renderGroup[i].count = 1;
				renderGroup[i].texture[0] = xps_render_group_maps::xps_diffuse;
				break;
			case 14:
				renderGroup[i].shading = xps_render_group_shading::xps_sno;
				renderGroup[i].alpha = false;
				renderGroup[i].poseable = false;
				renderGroup[i].bump1 = false;
				renderGroup[i].bump2 = false;
				renderGroup[i].count = 2;
				renderGroup[i].texture[0] = xps_render_group_maps::xps_diffuse;
				renderGroup[i].texture[1] = xps_render_group_maps::xps_normal;
				break;
			case 15:
				renderGroup[i].shading = xps_render_group_shading::xps_sno;
				renderGroup[i].poseable = false;
				renderGroup[i].bump1 = false;
				renderGroup[i].bump2 = false;
				renderGroup[i].count = 2;
				renderGroup[i].texture[0] = xps_render_group_maps::xps_diffuse;
				renderGroup[i].texture[1] = xps_render_group_maps::xps_normal;
				break;
			case 16:
				renderGroup[i].alpha = false;
				renderGroup[i].poseable = false;
				renderGroup[i].highlights = xps_render_group_highlights::xps_hno;
				renderGroup[i].bump1 = false;
				renderGroup[i].bump2 = false;
				renderGroup[i].count = 1;
				renderGroup[i].texture[0] = xps_render_group_maps::xps_diffuse;
				break;
			case 17:
				renderGroup[i].alpha = false;
				renderGroup[i].poseable = false;
				renderGroup[i].highlights = xps_render_group_highlights::xps_hno;
				renderGroup[i].bump1 = false;
				renderGroup[i].bump2 = false;
				renderGroup[i].count = 2;
				renderGroup[i].texture[0] = xps_render_group_maps::xps_diffuse;
				renderGroup[i].texture[1] = xps_render_group_maps::xps_light;
				break;
			case 18:
				renderGroup[i].poseable = false;
				renderGroup[i].highlights = xps_render_group_highlights::xps_hno;
				renderGroup[i].bump1 = false;
				renderGroup[i].bump2 = false;
				renderGroup[i].count = 1;
				renderGroup[i].texture[0] = xps_render_group_maps::xps_diffuse;
				break;
			case 19:
				renderGroup[i].poseable = false;
				renderGroup[i].highlights = xps_render_group_highlights::xps_hno;
				renderGroup[i].bump1 = false;
				renderGroup[i].bump2 = false;
				renderGroup[i].count = 2;
				renderGroup[i].texture[0] = xps_render_group_maps::xps_diffuse;
				renderGroup[i].texture[1] = xps_render_group_maps::xps_light;
				break;
			case 20:
				renderGroup[i].count = 6;
				renderGroup[i].texture[0] = xps_render_group_maps::xps_diffuse;
				renderGroup[i].texture[1] = xps_render_group_maps::xps_light;
				renderGroup[i].texture[2] = xps_render_group_maps::xps_normal;
				renderGroup[i].texture[3] = xps_render_group_maps::xps_mask;
				renderGroup[i].texture[4] = xps_render_group_maps::xps_bump1;
				renderGroup[i].texture[5] = xps_render_group_maps::xps_bump2;
				break;
			case 21:
				renderGroup[i].shading = xps_render_group_shading::xps_sno;
				renderGroup[i].highlights = xps_render_group_highlights::xps_hno;
				renderGroup[i].bump1 = false;
				renderGroup[i].bump2 = false;
				renderGroup[i].count = 1;
				renderGroup[i].texture[0] = xps_render_group_maps::xps_diffuse;
				break;
			case 22:
				renderGroup[i].alpha = false;
				renderGroup[i].count = 7;
				renderGroup[i].texture[0] = xps_render_group_maps::xps_diffuse;
				renderGroup[i].texture[1] = xps_render_group_maps::xps_light;
				renderGroup[i].texture[2] = xps_render_group_maps::xps_normal;
				renderGroup[i].texture[3] = xps_render_group_maps::xps_mask;
				renderGroup[i].texture[4] = xps_render_group_maps::xps_bump1;
				renderGroup[i].texture[5] = xps_render_group_maps::xps_bump2;
				renderGroup[i].texture[6] = xps_render_group_maps::xps_specular;
				break;
			case 23:
				renderGroup[i].count = 7;
				renderGroup[i].texture[0] = xps_render_group_maps::xps_diffuse;
				renderGroup[i].texture[1] = xps_render_group_maps::xps_light;
				renderGroup[i].texture[2] = xps_render_group_maps::xps_normal;
				renderGroup[i].texture[3] = xps_render_group_maps::xps_mask;
				renderGroup[i].texture[4] = xps_render_group_maps::xps_bump1;
				renderGroup[i].texture[5] = xps_render_group_maps::xps_bump2;
				renderGroup[i].texture[6] = xps_render_group_maps::xps_specular;
				break;
			case 24:
				renderGroup[i].alpha = false;
				renderGroup[i].bump1 = false;
				renderGroup[i].bump2 = false;
				renderGroup[i].count = 4;
				renderGroup[i].texture[0] = xps_render_group_maps::xps_diffuse;
				renderGroup[i].texture[1] = xps_render_group_maps::xps_light;
				renderGroup[i].texture[2] = xps_render_group_maps::xps_normal;
				renderGroup[i].texture[3] = xps_render_group_maps::xps_specular;
				break;
			case 25:
				renderGroup[i].bump1 = false;
				renderGroup[i].bump2 = false;
				renderGroup[i].count = 4;
				renderGroup[i].texture[0] = xps_render_group_maps::xps_diffuse;
				renderGroup[i].texture[1] = xps_render_group_maps::xps_light;
				renderGroup[i].texture[2] = xps_render_group_maps::xps_normal;
				renderGroup[i].texture[3] = xps_render_group_maps::xps_specular;
				break;
			case 26:
				renderGroup[i].shading = xps_render_group_shading::xps_syes_n_sno;
				renderGroup[i].alpha = false;
				renderGroup[i].highlights = xps_render_group_highlights::xps_intensity;
				renderGroup[i].bump1 = false;
				renderGroup[i].bump2 = false;
				renderGroup[i].count = 4;
				renderGroup[i].texture[0] = xps_render_group_maps::xps_diffuse;
				renderGroup[i].texture[1] = xps_render_group_maps::xps_normal;
				renderGroup[i].texture[2] = xps_render_group_maps::xps_env;
				renderGroup[i].texture[3] = xps_render_group_maps::xps_mask;
				break;
			case 27:
				renderGroup[i].shading = xps_render_group_shading::xps_syes_n_sno;
				renderGroup[i].highlights = xps_render_group_highlights::xps_intensity;
				renderGroup[i].bump1 = false;
				renderGroup[i].bump2 = false;
				renderGroup[i].count = 4;
				renderGroup[i].texture[0] = xps_render_group_maps::xps_diffuse;
				renderGroup[i].texture[1] = xps_render_group_maps::xps_normal;
				renderGroup[i].texture[2] = xps_render_group_maps::xps_env;
				renderGroup[i].texture[3] = xps_render_group_maps::xps_mask;
				break;
			case 28:
				renderGroup[i].shading = xps_render_group_shading::xps_syes_n_sno;
				renderGroup[i].alpha = false;
				renderGroup[i].highlights = xps_render_group_highlights::xps_intensity;
				renderGroup[i].count = 6;
				renderGroup[i].texture[0] = xps_render_group_maps::xps_diffuse;
				renderGroup[i].texture[1] = xps_render_group_maps::xps_normal;
				renderGroup[i].texture[2] = xps_render_group_maps::xps_mask;
				renderGroup[i].texture[3] = xps_render_group_maps::xps_bump1;
				renderGroup[i].texture[4] = xps_render_group_maps::xps_bump2;
				renderGroup[i].texture[5] = xps_render_group_maps::xps_env;
				break;
			case 29:
				renderGroup[i].shading = xps_render_group_shading::xps_syes_n_sno;
				renderGroup[i].highlights = xps_render_group_highlights::xps_intensity;
				renderGroup[i].count = 6;
				renderGroup[i].texture[0] = xps_render_group_maps::xps_diffuse;
				renderGroup[i].texture[1] = xps_render_group_maps::xps_normal;
				renderGroup[i].texture[2] = xps_render_group_maps::xps_mask;
				renderGroup[i].texture[3] = xps_render_group_maps::xps_bump1;
				renderGroup[i].texture[4] = xps_render_group_maps::xps_bump2;
				renderGroup[i].texture[5] = xps_render_group_maps::xps_env;
				break;
			case 30:
				renderGroup[i].shading = xps_render_group_shading::xps_syes_n_sno;
				renderGroup[i].alpha = false;
				renderGroup[i].highlights = xps_render_group_highlights::xps_intensity;
				renderGroup[i].bump1 = false;
				renderGroup[i].bump2 = false;
				renderGroup[i].count = 3;
				renderGroup[i].texture[0] = xps_render_group_maps::xps_diffuse;
				renderGroup[i].texture[1] = xps_render_group_maps::xps_normal;
				renderGroup[i].texture[2] = xps_render_group_maps::xps_emission;
				break;
			case 31:
				renderGroup[i].shading = xps_render_group_shading::xps_syes_n_sno;
				renderGroup[i].highlights = xps_render_group_highlights::xps_intensity;
				renderGroup[i].bump1 = false;
				renderGroup[i].bump2 = false;
				renderGroup[i].count = 3;
				renderGroup[i].texture[0] = xps_render_group_maps::xps_diffuse;
				renderGroup[i].texture[1] = xps_render_group_maps::xps_normal;
				renderGroup[i].texture[2] = xps_render_group_maps::xps_emission;
				break;
			case 32:
				renderGroup[i].alpha = false;
				renderGroup[i].bump1 = false;
				renderGroup[i].bump2 = false;
				renderGroup[i].count = 1;
				renderGroup[i].texture[0] = xps_render_group_maps::xps_diffuse;
				break;
			case 33:
				renderGroup[i].bump1 = false;
				renderGroup[i].bump2 = false;
				renderGroup[i].count = 1;
				renderGroup[i].texture[0] = xps_render_group_maps::xps_diffuse;
				break;
			case 34:
				renderGroup[i].alpha = false;
				renderGroup[i].bump1 = false;
				renderGroup[i].bump2 = false;
				renderGroup[i].count = 3;
				renderGroup[i].texture[0] = xps_render_group_maps::xps_diffuse;
				renderGroup[i].texture[1] = xps_render_group_maps::xps_normal;
				renderGroup[i].texture[2] = xps_render_group_maps::xps_specular;
				break;
			case 35:
				renderGroup[i].bump1 = false;
				renderGroup[i].bump2 = false;
				renderGroup[i].count = 3;
				renderGroup[i].texture[0] = xps_render_group_maps::xps_diffuse;
				renderGroup[i].texture[1] = xps_render_group_maps::xps_normal;
				renderGroup[i].texture[2] = xps_render_group_maps::xps_specular;
				break;
			case 36:
				renderGroup[i].shading = xps_render_group_shading::xps_syes_n_sno;
				renderGroup[i].alpha = false;
				renderGroup[i].highlights = xps_render_group_highlights::xps_intensity;
				renderGroup[i].bump2 = false;
				renderGroup[i].count = 3;
				renderGroup[i].texture[0] = xps_render_group_maps::xps_diffuse;
				renderGroup[i].texture[1] = xps_render_group_maps::xps_normal;
				renderGroup[i].texture[2] = xps_render_group_maps::xps_emission;
				break;
			case 37:
				renderGroup[i].shading = xps_render_group_shading::xps_syes_n_sno;
				renderGroup[i].highlights = xps_render_group_highlights::xps_intensity;
				renderGroup[i].bump2 = false;
				renderGroup[i].count = 3;
				renderGroup[i].texture[0] = xps_render_group_maps::xps_diffuse;
				renderGroup[i].texture[1] = xps_render_group_maps::xps_normal;
				renderGroup[i].texture[2] = xps_render_group_maps::xps_emission;
				break;
			case 38:
				renderGroup[i].shading = xps_render_group_shading::xps_syes_n_sno;
				renderGroup[i].alpha = false;
				renderGroup[i].highlights = xps_render_group_highlights::xps_intensity;
				renderGroup[i].bump2 = false;
				renderGroup[i].count = 4;
				renderGroup[i].texture[0] = xps_render_group_maps::xps_diffuse;
				renderGroup[i].texture[1] = xps_render_group_maps::xps_normal;
				renderGroup[i].texture[2] = xps_render_group_maps::xps_specular;
				renderGroup[i].texture[3] = xps_render_group_maps::xps_emission;
				break;
			case 39:
				renderGroup[i].shading = xps_render_group_shading::xps_syes_n_sno;
				renderGroup[i].highlights = xps_render_group_highlights::xps_intensity;
				renderGroup[i].bump2 = false;
				renderGroup[i].count = 4;
				renderGroup[i].texture[0] = xps_render_group_maps::xps_diffuse;
				renderGroup[i].texture[1] = xps_render_group_maps::xps_normal;
				renderGroup[i].texture[2] = xps_render_group_maps::xps_specular;
				renderGroup[i].texture[3] = xps_render_group_maps::xps_emission;
				break;
			case 40:
				renderGroup[i].alpha = false;
				renderGroup[i].bump1 = false;
				renderGroup[i].bump2 = false;
				renderGroup[i].count = 3;
				renderGroup[i].texture[0] = xps_render_group_maps::xps_diffuse;
				renderGroup[i].texture[1] = xps_render_group_maps::xps_normal;
				renderGroup[i].texture[2] = xps_render_group_maps::xps_specular;
				break;
			case 41:
				renderGroup[i].bump1 = false;
				renderGroup[i].bump2 = false;
				renderGroup[i].count = 3;
				renderGroup[i].texture[0] = xps_render_group_maps::xps_diffuse;
				renderGroup[i].texture[1] = xps_render_group_maps::xps_normal;
				renderGroup[i].texture[2] = xps_render_group_maps::xps_specular;
				break;
			case 42:
				renderGroup[i].alpha = false;
				renderGroup[i].bump2 = false;
				renderGroup[i].count = 3;
				renderGroup[i].texture[0] = xps_render_group_maps::xps_diffuse;
				renderGroup[i].texture[1] = xps_render_group_maps::xps_normal;
				renderGroup[i].texture[2] = xps_render_group_maps::xps_specular;
				break;
			case 43:
				renderGroup[i].bump2 = false;
				renderGroup[i].count = 3;
				renderGroup[i].texture[0] = xps_render_group_maps::xps_diffuse;
				renderGroup[i].texture[1] = xps_render_group_maps::xps_normal;
				renderGroup[i].texture[2] = xps_render_group_maps::xps_specular;
				break;
			}
		}
	}



std::string removeRenderGroupFromMatName (std::string matName) {
	size_t index = std::string::npos;
	index = matName.find("_");
	if (index != std::string::npos) {
		matName = matName.substr(index + 1, matName.length() - 1);
		index = matName.find("_");
		if (index != std::string::npos) {
			matName = matName.substr(0, index);
			}
		}
	//pmxlog::dbg() << "NEWNAME:\t(" << matName << ")" << std::endl;
	return matName;
	}



xpsmesh::xpsmesh () {
	boneCount = 0;
	meshCount = 0;
	compNetworkName = "";
	compUserName = "";
	fullFilename = "";
	}
void xpsmesh::free() {
	if (boneCount > 0) {
		delete[] bones;
		boneCount = 0;
		}
	if (meshCount > 0) {
		for (unsigned int i = 0; i < meshCount; i++) {
			if (meshes[i].textureCount > 0) {
				delete[] meshes[i].textures;
				}
			if (meshes[i].vertexCount > 0) {
				for (unsigned int ii = 0; ii < meshes[i].vertexCount; ii++) {
					if (meshes[i].uvLayerCount > 0) {
						delete[] meshes[i].vertices[ii].texture;
						}
					//delete[] meshes[i].vertices[ii].boneid;
					//delete[] meshes[i].vertices[ii].weight;
					}
				delete[] meshes[i].vertices;
				}
			if (meshes[i].faceCount > 0) {
				delete[] meshes[i].faces;
				meshes[i].faceCount = 0;
				}
			}
		delete[] meshes;
		meshCount = 0;
		}
	}
void xpsmesh::guessBoneInsertion (memory &xpsfile) {
	bool isFound = false;
	unsigned long p = xpsfile.ftell();
	unsigned long l;
	unsigned long m;
	unsigned long b;
	unsigned long fsize = xpsfile.size();
	unsigned int i;
	while (xpsfile.ftell() < fsize && isFound == false) {
		m = xpsfile.readbyte();
		if (m > 0) {
			l = xpsfile.ftell();
			if (m >= 128) {
				m = (m % 128) + ((xpsfile.readbyte()) * 128);
				}
			isFound = true;
			for (i = 0; i < m; i++) {
				b = xpsfile.readbyte();
				if (b == 0xFF || b == 0x00) {
					isFound = false;
					break;
					}
				}
			xpsfile.seek(l, seekType::set);
			}
		}

	if (isFound) {
		xpsfile.seek(l - 5, seekType::set);
		}
	else {
		xpsfile.seek(p, seekType::set);
		}
	}
void xpsmesh::skipTheCrap (memory &xpsfile) {
	unsigned long optInfo = 0;
	unsigned long optcount = 0;
	unsigned long optType = 0;
	unsigned long items = 0;
	//unsigned long waste = 0;
	unsigned long valuesRead = 0;

	xpsfile.seek(4, seekType::cur); //unsigned long hash = xpsfile.readlong(); // doesn't look like a hash?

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
				for (unsigned int i = 0; i < optcount; i++) {
					xpsfile.seek(4, seekType::cur); //waste = xpsfile.readlong();
					}
				}
			valuesRead += optcount * 2;
			}
		else if (optType == 2) {
			if (optcount > 0) {
				for (unsigned int i = 0; i < (optcount * 2); i++) {
					xpsfile.seek(4, seekType::cur); //waste = xpsfile.readlong();
					}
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
				xpsfile.seek(4, seekType::cur); //waste = xpsfile.readlong();
				}
			}

		}
	}
bool xpsmesh::readAsciiFile (std::string filename) {
	std::string line;
	std::ifstream infile(filename);
	p4 weight;
	p3 face;
	int mode = -1;
	unsigned long idx = 0;
	while (std::getline(infile, line)) {
		if (line.size() > 0) {
			if (line.find(" # bones") != std::string::npos) {
				boneCount = bitStringAsInt(line.substr(0, line.find(" ")));
				if (boneCount > 0) {
					bones = new xnalara_bone[boneCount];
					}
				idx = 0;
				mode = 1;
				continue;
				}
			if (line.find(" # meshes") != std::string::npos) {
				meshCount = bitStringAsInt(line.substr(0, line.find(" ")));
				if (meshCount > 0) {
					meshes = new xnalara_mesh[meshCount];
					}
				idx = 0;
				mode = 2;
				continue;
				}
			switch (mode) {
				case 1 : {
					bones[idx].name = line;
					std::getline(infile, line);
					bones[idx].parent = bitStringAsInt(line);
					std::getline(infile, line);
					bones[idx].position = bitStringAsP3(line);
					}
					break;
				case 2 : {
					meshes[idx].name = line;
					std::getline(infile, line);
					meshes[idx].uvLayerCount = bitStringAsInt(line.substr(0, line.find(" ")));
					std::getline(infile, line);
					meshes[idx].textureCount = bitStringAsInt(line.substr(0, line.find(" ")));
					if (meshes[idx].textureCount > 0) {
						meshes[idx].textures = new xnalara_texture[meshes[idx].textureCount];
						for (unsigned int ii = 0; ii < meshes[idx].textureCount; ii++) {
							std::getline(infile, line);
							meshes[idx].textures[ii].filename = line;
							std::getline(infile, line);
							meshes[idx].textures[ii].layerIndex = bitStringAsInt(line.substr(0, line.find(" ")));
							}
						}
					std::getline(infile, line);
					meshes[idx].vertexCount = bitStringAsInt(line.substr(0, line.find(" ")));
					if (meshes[idx].vertexCount > 0) {
						meshes[idx].vertices = new xnalara_vertex[meshes[idx].vertexCount];
						for (unsigned int ii = 0; ii < meshes[idx].vertexCount; ii++) {
							std::getline(infile, line);
							meshes[idx].vertices[ii].position = bitStringAsP3(line);
							std::getline(infile, line);
							meshes[idx].vertices[ii].normal = bitStringAsP3(line);
							std::getline(infile, line);
							meshes[idx].vertices[ii].colour = bitStringAsColor(line);
							if (meshes[idx].uvLayerCount > 0) {
								meshes[idx].vertices[ii].texture = new p2[meshes[idx].uvLayerCount];
								for (unsigned int iii = 0; iii < meshes[idx].uvLayerCount; iii++) {
									std::getline(infile, line);
									//pmxlog::dbg() << line.substr(0, line.find(" ")) << "\t" << line.substr(line.find(" ") + 1) << std::endl;

									meshes[idx].vertices[ii].texture[iii].x = bitStringAsFloat(line.substr(0, line.find(" ")));
									meshes[idx].vertices[ii].texture[iii].y = bitStringAsFloat(line.substr(line.find(" ") + 1));
									}
								}
							if (boneCount > 0) {
								std::getline(infile, line);
								weight = bitStringAsP4(line);
								meshes[idx].vertices[ii].boneid[0] = weight.x;
								meshes[idx].vertices[ii].boneid[1] = weight.y;
								meshes[idx].vertices[ii].boneid[2] = weight.z;
								meshes[idx].vertices[ii].boneid[3] = weight.w;
								std::getline(infile, line);
								weight = bitStringAsP4(line);
								meshes[idx].vertices[ii].weight[0] = weight.x;
								meshes[idx].vertices[ii].weight[1] = weight.y;
								meshes[idx].vertices[ii].weight[2] = weight.z;
								meshes[idx].vertices[ii].weight[3] = weight.w;
								}
							}
						}
					std::getline(infile, line);
					meshes[idx].faceCount = bitStringAsInt(line.substr(0, line.find(" "))) * 3;
					if (meshes[idx].faceCount > 0) {
						meshes[idx].faces = new unsigned long[meshes[idx].faceCount];
						for (unsigned int ii = 0; ii < (meshes[idx].faceCount / 3); ii++) {
							std::getline(infile, line);
							face = bitStringAsP3(line);
							meshes[idx].faces[(ii * 3) + 0] = face.x;
							meshes[idx].faces[(ii * 3) + 1] = face.y;
							meshes[idx].faces[(ii * 3) + 2] = face.z;
							}
						}
					}
					break;
				}
			idx++;
			}
		}
	return true;
	}
bool xpsmesh::readfile (std::string filename) {
	bool isXNAaraL = false;
	if (doesFileExist(filename) == false) {return false;}
	memory xpsfile;
	xpsfile.openFile(filename);
	magic_number = xpsfile.readlong();
	boneCount = 0;
	std::string line;
	if (xpsfile.size() >= 8) {
		xpsfile.seek(0, seekType::set);
		line = xpsfile.readstring(8, 0, false);
		xpsfile.seek(4, seekType::set);
		}
	if (line.find("#") != std::string::npos) {
		xpsfile.close();
		return (readAsciiFile(filename));
		}
	else if (magic_number == 323232) {
		isXNAaraL = true;
		ver_major = xpsfile.readshort();
		ver_minor = xpsfile.readshort();
		XNAaraL = xpsfile.readstring(xpsfile.readbyte(), 0, isXNAaraL);
		settingsLen = xpsfile.readlong();
		compNetworkName = xpsfile.readstring(xpsfile.readbyte(), 0, isXNAaraL);
		compUserName = xpsfile.readstring(xpsfile.readbyte(), 0, isXNAaraL);
		fullFilename = xpsfile.readstring(xpsfile.readbyte(), 0, isXNAaraL);
		if (ver_major <= 1 && ver_minor <= 12) {
			xpsfile.seek(settingsLen * 4, cur);
			}
		else {
			skipTheCrap(xpsfile);
			//guessBoneInsertion(xpsfile);
			pmxlog::dbg() << "Bone Position: " << xpsfile.ftell() << std::endl;
			//xpsfile.seek(xpsfile.guessBoneInsertion(), set); // alt method, scans top of file but is obvy slower
			}
		boneCount = xpsfile.readlong();
		}
	else {
		boneCount = magic_number;
		}
	if (boneCount > 0) {
		bones = new xnalara_bone[boneCount];
		for (unsigned int i = 0; i < boneCount; i++) {
			bones[i].name = xpsfile.readstring(xpsfile.readbyte(), 0, isXNAaraL);
			bones[i].parent = xpsfile.readshort();
			if (bones[i].parent >= 0xFFFF) {
				bones[i].parent = -1;
				}
			bones[i].position.x = xpsfile.readfloat();
			bones[i].position.y = xpsfile.readfloat();
			bones[i].position.z = xpsfile.readfloat();
			}
		}
	meshCount = xpsfile.readlong();
	if (meshCount > 0) {
		meshes = new xnalara_mesh[meshCount];
		for (unsigned int i = 0; i < meshCount; i++) {
			meshes[i].name = xpsfile.readstring(xpsfile.readbyte(), 0, isXNAaraL);
			meshes[i].uvLayerCount = xpsfile.readlong();
			meshes[i].textureCount = xpsfile.readlong();
			if (meshes[i].textureCount > 0) {
				meshes[i].textures = new xnalara_texture[meshes[i].textureCount];
				for (unsigned int ii = 0; ii < meshes[i].textureCount; ii++) {
					meshes[i].textures[ii].filename = xpsfile.readstring(xpsfile.readbyte(), 0, isXNAaraL);
					meshes[i].textures[ii].layerIndex = xpsfile.readlong();
					}
				}
			meshes[i].vertexCount = xpsfile.readlong();
			if (meshes[i].vertexCount > 0) {
				meshes[i].vertices = new xnalara_vertex[meshes[i].vertexCount];
				for (unsigned int ii = 0; ii < meshes[i].vertexCount; ii++) {
					meshes[i].vertices[ii].position.x = xpsfile.readfloat();
					meshes[i].vertices[ii].position.y = xpsfile.readfloat();
					meshes[i].vertices[ii].position.z = xpsfile.readfloat();
					meshes[i].vertices[ii].normal.x = xpsfile.readfloat();
					meshes[i].vertices[ii].normal.y = xpsfile.readfloat();
					meshes[i].vertices[ii].normal.z = xpsfile.readfloat();
					meshes[i].vertices[ii].colour.r = ((float)xpsfile.readbyte()) / 255.0;
					meshes[i].vertices[ii].colour.b = ((float)xpsfile.readbyte()) / 255.0;
					meshes[i].vertices[ii].colour.g = ((float)xpsfile.readbyte()) / 255.0;
					meshes[i].vertices[ii].colour.a = ((float)xpsfile.readbyte()) / 255.0;
					if (isXNAaraL == false) {xpsfile.seek(0x10, seekType::cur);}
					if (meshes[i].uvLayerCount > 0) {
						meshes[i].vertices[ii].texture = new p2[meshes[i].uvLayerCount];
						for (unsigned int iii = 0; iii < meshes[i].uvLayerCount; iii++) {
							meshes[i].vertices[ii].texture[iii].x = xpsfile.readfloat();
							meshes[i].vertices[ii].texture[iii].y = xpsfile.readfloat();
							}
						}
					if (boneCount > 0) {
						for (unsigned int iii = 0; iii < 4; iii++) {
							meshes[i].vertices[ii].boneid[iii] = xpsfile.readshort();
							}
						for (unsigned int iii = 0; iii < 4; iii++) {
							meshes[i].vertices[ii].weight[iii] = xpsfile.readfloat();
							}
						}
					}
				}
			meshes[i].faceCount = xpsfile.readlong() * 3;
			if (meshes[i].faceCount > 0) {
				meshes[i].faces = new unsigned long[meshes[i].faceCount];
				for (unsigned int ii = 0; ii < meshes[i].faceCount; ii++) {
					meshes[i].faces[ii] = xpsfile.readlong();
					}
				}
			}
		}
	return true;
	}
unsigned long xpsmesh::numBones () {return boneCount;}
unsigned long xpsmesh::numMeshes () {return meshCount;}
