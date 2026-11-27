#include "pmx_mesh.h"

void pmxmesh::setBoneEndPoints () {
	//signed long bflag = 0;
	signed long child = -1;
	signed long childCount = 0;
	p3 childPos;
	p3 parentVector;
	if (skeleton.count > 0) {
		for (unsigned long i = 0; i < skeleton.count; i++) {
			// Loop Through Each Bone, Find suitable End position


			//bflag = 0;
			child = -1;
			childCount = 0;
			childPos.x = childPos.y = childPos.z = 0.0;
			skeleton.data[i].flags.hasConnection = false;

			// Collection position of any children
			for (unsigned long ii = 0; ii < skeleton.count; ii++) {
				if (i != ii && skeleton.data[ii].parent == int(i)) {
					child = ii;
					childCount++;
					childPos.x += skeleton.data[ii].position.x;
					childPos.y += skeleton.data[ii].position.y;
					childPos.z += skeleton.data[ii].position.z;
					}
				}

			// Determine End of Bone
			if (childCount == 1) {
				// If only 1 Child, then just link by index
				skeleton.data[i].flags.hasConnection = true; // use child for bone length
				skeleton.data[i].boneDestIndex = child;
				}
			else {
				// Need to calculate position to sent end bone to
				skeleton.data[i].flags.hasConnection = false;
				if (childCount > 1) {
					// Calculate position based on average of its children's positions
					childPos.x /= childCount;
					childPos.y /= childCount;
					childPos.z /= childCount;

					// then make it relative to the bones position
					childPos.x -= skeleton.data[i].position.x;
					childPos.y -= skeleton.data[i].position.y;
					childPos.z -= skeleton.data[i].position.z;
					}
				else {
					// Default position in a given direction
					childPos.x = 0.0;
					childPos.y = 0.1;
					childPos.z = 0.0;

					// Calculate position based on parent
					if (skeleton.data[i].parent >= 0 && skeleton.data[i].parent < int(skeleton.count)) {
						childPos.x = skeleton.data[i].position.x - skeleton.data[skeleton.data[i].parent].position.x;
						childPos.y = skeleton.data[i].position.y - skeleton.data[skeleton.data[i].parent].position.y;
						childPos.z = skeleton.data[i].position.z - skeleton.data[skeleton.data[i].parent].position.z;
						}
					}
				// Save position
				skeleton.data[i].boneDestPos = childPos;
				}
			}
		}
	}
void pmxmesh::sortWeights (pmx_weight &arr) {
	signed long i = 1;
	signed long bi;
	float wi;
	i = 3;
	if (i > 0) {
		while (i > 0) {
			if (arr.weight[i] > arr.weight[i - 1]) {
				bi = arr.boneid[i];
				wi = arr.weight[i];
				arr.boneid[i] = arr.boneid[i - 1];
				arr.weight[i] = arr.weight[i - 1];
				arr.boneid[i - 1] = bi;
				arr.weight[i - 1] = wi;
				if (i < 3) {
					i += 1;
					}
				}
			else {
				i -= 1;
				}
			}
		}
	}
void pmxmesh::balanceWeights () {
	/*
	Ensure all weights add up to 1.0
	*/
	float total = 0.0;
	if (vertices.count > 0) {
		for (unsigned long i = 0; i < vertices.count; i++) {
			total = 0.0;
			sortWeights(vertices.weight[i]);
			for (unsigned long w = 0; w < 4; w++) {
				total += vertices.weight[i].weight[w];
				}
			vertices.weight[i].weight[0] += 1.0 - total;
			}
		}
	}

void pmxmesh::copy_textures (std::string dest) {
	std::string tmp;
	std::string dir;
	std::string missing = "";
	bool fileWasCopied;
	// check if we have names in the string table
	if (textures.count > 0) {
		// check if destination exists
		fixPathSlashes(dest);
		if (!doesFolderExist(dest)) {
			makeDir(dest);
			}

		// loop through each path in the string table
		for (unsigned long t = 0; t < textures.count; t++) {
			fileWasCopied = false;
			tmp = "";
			// check if file exists, if so copy
			if (doesFileExist(textures.data[t])) {
				// file found
				//pmxlog::dbg() << "absolute\n";
				tmp = textures.data[t];
				}
			else {
				// failed to local file, may be relative or local
				if (isPathRelative(textures.data[t])) {
					// convert relative to an absolute path
					//pmxlog::dbg() << "relative\n";
					tmp = getAbsolutePathFromRelative(pmx.getPath(), getFilenamePath(textures.data[t])) + filenameFromPath(textures.data[t]);
					}
				else {
					// convert local to absolute path
					//pmxlog::dbg() << "local\n";
					tmp = pmx.getPath() + textures.data[t];
					}
				}

			if (!tmp.empty()) {
				// check if path is in sub folders
				dir = dest + filenameFromPath(tmp);
				if (tmp.find(pmx.getPath()) != std::string::npos) {
					dir = getFilenamePath(tmp);
					dir = dest + dir.substr(pmx.getPath().length(), dir.length() - pmx.getPath().length());
					makeDir(dir);
					dir = dir + filenameFromPath(tmp);
					//pmxlog::dbg() << dir << std::endl;
					}
				//pmxlog::dbg() << "File: " << tmp << "\tTO\t" << dir << std::endl;
				fileWasCopied = copyFile(tmp, dir);
				}
			if (!fileWasCopied) {
				missing += textures.data[t] + "\n";
				}
			}
		}
	if (!missing.empty()) {
		const std::string log = pmx.getPath() + pmx.getFilename() + "_texcopy_err.log";
		plat::write_file(log, missing.data(), missing.size());
		pmxlog::warn() << "some textures failed to copy, see " << log << std::endl;
		}
	}
void pmxmesh::repair_paths (settings &user) {
	memory file;
	std::string str_table = "";
	std::string line;
	std::string tmp;
	std::string missing;

	unsigned long p = 0;
	stringArray paths;
	bool isFound = false;
	// Check if their are file paths in the PMX memory file
	if (textures.count > 0) {
		//pmxlog::dbg() << "check 1" << std::endl;
		// try to collect any search paths
		user.checkFileExistsIfNotWrite(user.pathSearchTableLocation, str_table, "paths.ini");
		//pmxlog::dbg() << "check 2" << std::endl;
		if (doesFileExist(str_table)) {
			if (file.openFile(str_table)) {
				while (file.ftell() < file.size()) {
					line = file.readline();
					//pmxlog::dbg() << "line " << line << std::endl;
					if (!line.empty()) {
						if (line.find(";") == std::string::npos && doesFolderExist(line)) {
							fixPathSlashes(line);
							paths.append(line);
							}
						}
					}
				//pmxlog::dbg() << "check 4" << std::endl;
				}
			}
		file.close();
		//pmxlog::dbg() << "check 5" << std::endl;
		// loop thru each file path
		for (unsigned long i = 0; i < textures.count; i++) {

			isFound = false;
			tmp = textures.data[i];
			// check if file path is relative

			if (tmp.find(":") == 1) {
				// file is absolute and we dont want it
				tmp = filenameFromPath(tmp);
				}

			if (isPathRelative(tmp)) {
				// convert path to absolute
				tmp = getAbsolutePathFromRelative(pmx.getPath(), getFilenamePath(tmp)) + filenameFromPath(tmp);
				}
			else {
				// check if there is a drive letter
				if (tmp.find(":") != 1) {
					tmp = pmx.getPath() + tmp;
					}
				else {
					// path was probably absolute to begin with
					// destroy it
					//textures.data[i] = filenameFromPath(textures.data[i]);
					}
				}
			// check if path exists
			if (!doesFileExist(tmp)) {
				// strip off any path
				tmp = filenameFromPath(textures.data[i]);
				if (paths.count() > 0) {
					// probe each path
					p = 0;
					while (p < paths.count()) {
						// search for path to file

						const std::string hit = plat::find_file_recursive(tmp, paths.strArray[p]);
						if (!hit.empty()) {
							p+=paths.count();
							tmp = hit;
							}
						p++;
						}
					}
				if (!doesFileExist(tmp)) {
					missing += textures.data[i] + "\n";
					}
				else {
					// at this point if the file was found it is now an absolute path
					// now convert it back into a relative path
					tmp = getRelativePathFromAbsolute(pmx.getPath(), getFilenamePath(tmp)) + filenameFromPath(tmp);
					if (!tmp.empty()) {
						//textures.data[i] = tmp;
						isFound = true;
						}
					}
				}
			else {
				tmp = getRelativePathFromAbsolute(pmx.getPath(), getFilenamePath(tmp)) + filenameFromPath(tmp);
				if (!tmp.empty()) {

					isFound = true;
					}
				}

			if (isFound) {
				// i fucked up somewhere, just do a find and replace to fix it for now
				tmp = Replace(tmp, "\\\\", "\\");

				// assigned new path to array
				textures.data[i] = tmp;

				// check if there is a duplicate
				p = 0;
				while (p < textures.count) {
					if (p != i && textures.data[p] == tmp) {
						// there is a duplicate, needs to be removed,
						// to damn lazy for that...
						// just orphan the mother fucker
						for (unsigned long m = 0; m < materials.count; m++) {
							if (materials.data[m].diffusemap_index == int(i)) {
								materials.data[m].diffusemap_index = p;
								}
							if (materials.data[m].spheremap_index == int(i)) {
								materials.data[m].spheremap_index = p;
								}
							if (materials.data[m].toonmap_index == int(i)) {
								materials.data[m].toonmap_index = p;
								}
							}
						textures.data[i] = "<ORHAN TEXTURE " + (bitIntAsString(i)) + ">";
						}
					p++;
					}
				}


			}
		}
	if (!missing.empty()) {
		const std::string log = pmx.getPath() + pmx.getFilename() + "_texfind_err.log";
		plat::write_file(log, missing.data(), missing.size());
		pmxlog::warn() << "some textures were not located, see " << log << std::endl;
		}
	}
void pmxmesh::free () {
	vertices.free();
	faces.free();
	textures.free();
	materials.free();
	skeleton.free();
	morphs.free();
	frames.free();
	rigidBodies.free();
	joints.free();
	pmx.close();
	}
void pmxmesh::cullInvalidFaces () {
	// Drop degenerate triangles, keeping each material's face range in step
	// (the old version shrank the index list but left materials[].numFaces
	// alone, so every material after the first culled face was shifted).
	if (faces.count < 3 || !faces.data) return;
	unsigned long out = 0, mat = 0, matEnd = materials.count ? materials.data[0].numFaces : faces.count;
	unsigned long kept = 0;
	for (unsigned long i = 0; i + 2 < faces.count; i += 3) {
		while (materials.count && mat < materials.count && i >= matEnd) {
			materials.data[mat].numFaces = kept; kept = 0;
			if (++mat < materials.count) matEnd += materials.data[mat].numFaces;
			}
		const unsigned long a = faces.data[i], b = faces.data[i + 1], c = faces.data[i + 2];
		if (a == b || b == c || c == a) continue;
		faces.data[out++] = a; faces.data[out++] = b; faces.data[out++] = c;
		kept += 3;
		}
	while (materials.count && mat < materials.count) {
		materials.data[mat].numFaces = kept; kept = 0;
		mat++;
		}
	if (out != faces.count) pmxlog::dbg() << "culled " << (faces.count - out) / 3 << " degenerate triangles" << std::endl;
	faces.count = out;
	}
void pmxmesh::weldVertices (float thres) {
	p3 *vert = NULL;
	uv *tvert = NULL;
	p3 *norm = NULL;
	weight4 *weight = NULL;
	double *sum = NULL;
	double *srt = NULL;
	signed long *nface = NULL;
	signed long face_index = -1;
	unsigned long weight_count = 0;
	unsigned long total_count = 0;
	if (vertices.count > 0 && faces.count > 0) {
		vert = new p3[vertices.count];
		tvert = new uv[vertices.count];
		norm = new p3[vertices.count];
		weight = new weight4[vertices.count];
		sum = new double[vertices.count];
		srt = new double[vertices.count];
		nface = new signed long[faces.count];
		for (unsigned long i = 0; i < vertices.count; i++) {
			vert[i] = vertices.position[i];
			tvert[i] = vertices.texcorrd0[i];
			norm[i] = vertices.normal[i];
			weight[i].w1 = 1.0;
			weight[i].w2 = 0.0;
			weight[i].w3 = 0.0;
			weight[i].w4 = 0.0;
			weight[i].b1 = 0;
			weight[i].b2 = -1;
			weight[i].b3 = -1;
			weight[i].b4 = -1;
			switch (vertices.weight[i].type) {
				case 0: {
					weight[i].w1 = vertices.weight[i].weight[0];
					weight[i].b1 = vertices.weight[i].boneid[0];
					break;
					}
				case 1: {
					weight[i].w1 = vertices.weight[i].weight[0];
					weight[i].w2 = vertices.weight[i].weight[1];
					weight[i].b1 = vertices.weight[i].boneid[0];
					weight[i].b2 = vertices.weight[i].boneid[1];
					break;
					}
				case 2: {
					weight[i].w1 = vertices.weight[i].weight[0];
					weight[i].w2 = vertices.weight[i].weight[1];
					weight[i].w3 = vertices.weight[i].weight[2];
					weight[i].w4 = vertices.weight[i].weight[3];
					weight[i].b1 = vertices.weight[i].boneid[0];
					weight[i].b2 = vertices.weight[i].boneid[1];
					weight[i].b3 = vertices.weight[i].boneid[2];
					weight[i].b4 = vertices.weight[i].boneid[3];
					break;
					}
				case 3: {
					weight[i].w1 = vertices.weight[i].weight[0];
					weight[i].w2 = vertices.weight[i].weight[1];
					weight[i].w3 = vertices.weight[i].weight[2];
					weight[i].w4 = vertices.weight[i].weight[3];
					weight[i].b1 = vertices.weight[i].boneid[0];
					weight[i].b2 = vertices.weight[i].boneid[1];
					weight[i].b3 = vertices.weight[i].boneid[2];
					weight[i].b4 = vertices.weight[i].boneid[3];
					break;
					}
				}
			sum[i] = ((vert[i].x * 1.1f) + (tvert[i].u * 2.2f) + (norm[i].x * 3.3)) / 4.4f;
			sum[i] += ((vert[i].y * 1.1f) + (tvert[i].v * 2.2f) + (norm[i].y * 3.3)) / 4.5f;
			sum[i] += ((vert[i].z * 1.1f) + (norm[i].z * 3.3f)) / 6.6f;
			sum[i] -= ((float)weight[i].b1 + weight[i].w1) * 7.7f;
			sum[i] -= ((float)weight[i].b2 + weight[i].w2) * 7.8f;
			sum[i] -= ((float)weight[i].b3 + weight[i].w3) * 7.9f;
			sum[i] -= ((float)weight[i].b4 + weight[i].w4) * 8.0f;
			}
		for (unsigned long i = 0; i < faces.count; i++) {
			nface[i] = faces.data[i];
			}
		for (unsigned long i = 0; i < faces.count; i++) {
			face_index = -1;
			if (total_count > 0) {
				for (unsigned long ii = 0; ii < total_count; ii++) {
					if (sum[nface[i]] == srt[ii]) {
						face_index = ii;
						break;
						}
					}
				}
			if (face_index < 0) {
				vertices.position[total_count] = vert[nface[i]];
				vertices.texcorrd0[total_count] = tvert[nface[i]];
				vertices.normal[total_count] = norm[nface[i]];
				weight_count = 0;
				for (unsigned long w = 0; w < 4; w++) {
					switch (w) {
						case 0:
							vertices.weight[total_count].weight[w] = weight[nface[i]].w1;
							vertices.weight[total_count].boneid[w] = weight[nface[i]].b1;
							break;
						case 1:
							vertices.weight[total_count].weight[w] = weight[nface[i]].w2;
							vertices.weight[total_count].boneid[w] = weight[nface[i]].b2;
							break;
						case 2:
							vertices.weight[total_count].weight[w] = weight[nface[i]].w3;
							vertices.weight[total_count].boneid[w] = weight[nface[i]].b3;
							break;
						case 3:
							vertices.weight[total_count].weight[w] = weight[nface[i]].w4;
							vertices.weight[total_count].boneid[w] = weight[nface[i]].b4;
							break;
						}
					if (vertices.weight[total_count].weight[w] > 0.0) {
						weight_count++;
						}
					}
				switch (weight_count) {
					case 0:
						vertices.weight[total_count].type = 0;
						break;
					case 1:
						vertices.weight[total_count].type = 0;
						break;
					case 2:
						vertices.weight[total_count].type = 1;
						break;
					case 3:
						vertices.weight[total_count].type = 2;
						break;
					case 4:
						vertices.weight[total_count].type = 2;
						break;
					}

				srt[total_count] = sum[nface[i]];
				faces.data[i] = total_count;
				total_count++;
				}
			else {
				faces.data[i] = face_index;
				}
			}
		vertices.count = total_count;
		total_count = 0;
		}
	if (vert != NULL) {delete[] vert;}
	if (tvert != NULL) {delete[] tvert;}
	if (norm != NULL) {delete[] norm;}
	if (weight != NULL) {delete[] weight;}
	if (sum != NULL) {delete[] sum;}
	if (srt != NULL) {delete[] srt;}
	if (nface != NULL) {delete[] nface;}
	cullInvalidFaces();
	}
void pmxmesh::optimizeFile (settings &user) {
/*	Data That can be minimized
	1.)	Switch from UTF16 to UTF8
	2.)	Delete Unused Bones
	3.)	Weld Vertices while preserving unique Vertex Components
	4.)	Round Off Vertex Weights, remove weak influences
	5.) Use Smallest Integer for respected Data Sets
	*/

	// 1.) Switch UTF16 to UTF8
	header.flags.enumencoding = strEncoding::UTF8;

	// 2.) Delete unused bones
	if (user.remove_unused_bones) {
		removeUnusedBones();
		}

	// 3.) Weld Vertices !! EXPERIMENTAL !!
	if (user.weld_vertices) {weldVertices();}

	// 4.) Reduce vertex weights: handled by packWeights() in writePMXfile.
	//     (the old code here quantised every weight to 0.1 and its switch
	//     fell through so every vertex was treated as 4 influences)
	}

void pmxmesh::constructIKs () { // function must precede the bone rename function
	/*
	consideration was given to this feature,
	at first I thought i could 'guess' where a
	limb was and just apply and IK regardless
	of the name of the bones...

	however it became apparent that users were
	looking for a direct XPS to PMX conversion
	and for the model to dance to any motion
	file they loaded

	that meant that correct bone names were a
	key problem, naming bones to japanese names
	compliant with the motion files

	That being considered, there is no purpose
	for 'Limb Detection' if specific bone names
	are present, we just add the required IK there

	*/
	signed long leg_L_index = -1;
	signed long knee_L_index = -1;
	signed long ankle_L_index = -1;
	signed long toe_L_index = -1;
	signed long leg_R_index = -1;
	signed long knee_R_index = -1;
	signed long ankle_R_index = -1;
	signed long toe_R_index = -1;
	signed long leg_L_IK_index = -1;
	signed long leg_R_IK_index = -1;
	signed long toe_L_IK_index = -1;
	signed long toe_R_IK_index = -1;
	bool toe_L_update = false;
	bool toe_R_update = false;
	bool leg_L_IK_update = false;
	bool leg_R_IK_update = false;
	bool toe_L_IK_update = false;
	bool toe_R_IK_update = false;
	unsigned char bones_to_add = 0;

	// Gather required bones indices
	for (unsigned long i = 0; i < skeleton.count; i++) {
		if (skeleton.data[i].jpn_name == mmd_bn.legL) {
			leg_L_index = i;
			}
		else if (skeleton.data[i].jpn_name == mmd_bn.kneeL) {
			knee_L_index = i;
			}
		else if (skeleton.data[i].jpn_name == mmd_bn.ankleL) {
			ankle_L_index = i;
			}
		else if (skeleton.data[i].jpn_name == mmd_bn.toeL) {
			toe_L_index = i;
			}
		else if (skeleton.data[i].jpn_name == mmd_bn.legR) {
			leg_R_index = i;
			}
		else if (skeleton.data[i].jpn_name == mmd_bn.kneeR) {
			knee_R_index = i;
			}
		else if (skeleton.data[i].jpn_name == mmd_bn.ankleR) {
			ankle_R_index = i;
			}
		else if (skeleton.data[i].jpn_name == mmd_bn.toeR) {
			toe_R_index = i;
			}


		else if (skeleton.data[i].jpn_name == mmd_bn.legIKL) {
			leg_L_IK_index = i;
			}
		else if (skeleton.data[i].jpn_name == mmd_bn.legIKR) {
			leg_R_IK_index = i;
			}
		else if (skeleton.data[i].jpn_name == mmd_bn.toeIKL) {
			toe_L_IK_index = i;
			}
		else if (skeleton.data[i].jpn_name == mmd_bn.toeIKR) {
			toe_R_IK_index = i;
			}
		}

	// check if we need to add toe bones or not
	if (toe_L_index == -1 && ankle_L_index != -1) {
		toe_L_index = skeleton.count + bones_to_add;
		toe_L_update = true;
		bones_to_add++;
		}
	if (toe_R_index == -1 && ankle_R_index != -1) {
		toe_R_index = skeleton.count + bones_to_add;
		toe_R_update = true;
		bones_to_add++;
		}
	if (leg_L_IK_index == -1) {
		leg_L_IK_index = skeleton.count + bones_to_add;
		leg_L_IK_update = true;
		bones_to_add++;
		}
	if (leg_R_IK_index == -1) {
		leg_R_IK_index = skeleton.count + bones_to_add;
		leg_R_IK_update = true;
		bones_to_add++;
		}
	if (toe_L_IK_index == -1) {
		toe_L_IK_index = skeleton.count + bones_to_add;
		toe_L_IK_update = true;
		bones_to_add++;
		}
	if (toe_R_IK_index == -1) {
		toe_R_IK_index = skeleton.count + bones_to_add;
		toe_R_IK_update = true;
		bones_to_add++;
		}

	// if adding new bones, resize skeleton array
	if (bones_to_add > 0) {
		skeleton.resize(skeleton.count + bones_to_add);
		}

	// Configure any created bones
	if (toe_R_update && ankle_R_index != -1) {
		skeleton.data[toe_R_index].jpn_name = mmd_bn.toeR;
		skeleton.data[toe_R_index].eng_name = "R toe";
		skeleton.data[toe_R_index].parent = ankle_R_index;
		skeleton.data[toe_R_index].position = skeleton.data[ankle_R_index].position;
		skeleton.data[toe_R_index].position.y -= 1.0;
		skeleton.data[toe_R_index].position.z -= 2.5;
		skeleton.data[toe_R_index].flags.hasConnection = false;
		skeleton.data[toe_R_index].boneDestPos.z += 0.25;
		skeleton.data[toe_R_index].flags.hasConnection = false;
		skeleton.data[toe_R_index].flags.isRotatable = true;
		skeleton.data[toe_R_index].flags.isMovable = false;
		skeleton.data[toe_R_index].flags.isIK = false;
		skeleton.data[toe_R_index].flags.isVisible = true;
		skeleton.data[toe_R_index].flags.isEnabled = true;
		}
	if (toe_L_update && ankle_L_index != -1) {
		skeleton.data[toe_L_index].jpn_name = mmd_bn.toeL;
		skeleton.data[toe_L_index].eng_name = "L toe";
		skeleton.data[toe_L_index].parent = ankle_L_index;
		skeleton.data[toe_L_index].position = skeleton.data[ankle_L_index].position;
		skeleton.data[toe_L_index].position.y -= 1.0;
		skeleton.data[toe_L_index].position.z -= 2.5;
		skeleton.data[toe_L_index].boneDestPos.z += 0.25;
		skeleton.data[toe_L_index].flags.hasConnection = false;
		skeleton.data[toe_L_index].flags.isRotatable = true;
		skeleton.data[toe_L_index].flags.isMovable = false;
		skeleton.data[toe_L_index].flags.isIK = false;
		skeleton.data[toe_L_index].flags.isVisible = true;
		skeleton.data[toe_L_index].flags.isEnabled = true;
		}
	if (leg_L_IK_update && ankle_L_index != -1) {
		skeleton.data[leg_L_IK_index].jpn_name = mmd_bn.legIKL;
		skeleton.data[leg_L_IK_index].eng_name = "leg IK_L";
		skeleton.data[leg_L_IK_index].position = skeleton.data[ankle_L_index].position;
		skeleton.data[leg_L_IK_index].boneDestPos.z += 1.0f;
		skeleton.data[leg_L_IK_index].parent = -1;
		skeleton.data[leg_L_IK_index].layer = 1;
		skeleton.data[leg_L_IK_index].flags.hasConnection = false;
		skeleton.data[leg_L_IK_index].flags.isRotatable = true;
		skeleton.data[leg_L_IK_index].flags.isMovable = true;
		skeleton.data[leg_L_IK_index].flags.isIK = true;
		skeleton.data[leg_L_IK_index].flags.isVisible = true;
		skeleton.data[leg_L_IK_index].flags.isEnabled = true;
		if (leg_L_index != -1 && knee_L_index != -1) {
			skeleton.data[leg_L_IK_index].ik_target = ankle_L_index;
			skeleton.data[leg_L_IK_index].ik_loop = 40;
			skeleton.data[leg_L_IK_index].ik_angle_unit = 2.0f;
			skeleton.data[leg_L_IK_index].ik_bone_count = 2;
			if (skeleton.data[leg_L_IK_index].ik_bone != NULL) {delete[] skeleton.data[leg_L_IK_index].ik_bone;}
			skeleton.data[leg_L_IK_index].ik_bone = new pmx_skeleton_ik[skeleton.data[leg_L_IK_index].ik_bone_count];
			skeleton.data[leg_L_IK_index].ik_bone[0].index = knee_L_index;
			skeleton.data[leg_L_IK_index].ik_bone[0].ik_enable_limits = 1;
			skeleton.data[leg_L_IK_index].ik_bone[0].ik_lower_limit.x = -3.14159f;
			skeleton.data[leg_L_IK_index].ik_bone[0].ik_upper_limit.x = -0.0872665f;
			skeleton.data[leg_L_IK_index].ik_bone[1].index = leg_L_index;
			skeleton.data[leg_L_IK_index].ik_bone[1].ik_enable_limits = 0;
			}
		}
	if (leg_R_IK_update && ankle_R_index != -1) {
		skeleton.data[leg_R_IK_index].jpn_name = mmd_bn.legIKR;
		skeleton.data[leg_R_IK_index].eng_name = "leg IK_R";
		skeleton.data[leg_R_IK_index].position = skeleton.data[ankle_R_index].position;
		skeleton.data[leg_R_IK_index].boneDestPos.z += 1.0f;
		skeleton.data[leg_R_IK_index].parent = -1;
		skeleton.data[leg_R_IK_index].layer = 1;
		skeleton.data[leg_R_IK_index].flags.hasConnection = false;
		skeleton.data[leg_R_IK_index].flags.isRotatable = true;
		skeleton.data[leg_R_IK_index].flags.isMovable = true;
		skeleton.data[leg_R_IK_index].flags.isIK = true;
		skeleton.data[leg_R_IK_index].flags.isVisible = true;
		skeleton.data[leg_R_IK_index].flags.isEnabled = true;
		if (leg_R_index != -1 && knee_R_index != -1) {
			skeleton.data[leg_R_IK_index].ik_target = ankle_R_index;
			skeleton.data[leg_R_IK_index].ik_loop = 40;
			skeleton.data[leg_R_IK_index].ik_angle_unit = 2.0;
			skeleton.data[leg_R_IK_index].ik_bone_count = 2;
			if (skeleton.data[leg_R_IK_index].ik_bone != NULL) {delete[] skeleton.data[leg_R_IK_index].ik_bone;}
			skeleton.data[leg_R_IK_index].ik_bone = new pmx_skeleton_ik[skeleton.data[leg_R_IK_index].ik_bone_count];
			skeleton.data[leg_R_IK_index].ik_bone[0].index = knee_R_index;
			skeleton.data[leg_R_IK_index].ik_bone[0].ik_enable_limits = 1;
			skeleton.data[leg_R_IK_index].ik_bone[0].ik_lower_limit.x = -3.14159f;
			skeleton.data[leg_R_IK_index].ik_bone[0].ik_upper_limit.x = -0.0872665f;
			skeleton.data[leg_R_IK_index].ik_bone[1].index = leg_R_index;
			skeleton.data[leg_R_IK_index].ik_bone[1].ik_enable_limits = 0;
			}
		}
	if (toe_L_IK_update && toe_L_index != -1 && toe_L_IK_index != -1) {
		skeleton.data[toe_L_IK_index].jpn_name = mmd_bn.toeIKL;
		skeleton.data[toe_L_IK_index].eng_name = "toe IK_L";
		skeleton.data[toe_L_IK_index].position = skeleton.data[toe_L_index].position;
		skeleton.data[toe_L_IK_index].boneDestPos.y -= 1;
		skeleton.data[toe_L_IK_index].parent = leg_L_IK_index;
		skeleton.data[toe_L_IK_index].layer = 1;
		skeleton.data[toe_L_IK_index].flags.hasConnection = false;
		skeleton.data[toe_L_IK_index].flags.isRotatable = true;
		skeleton.data[toe_L_IK_index].flags.isMovable = true;
		skeleton.data[toe_L_IK_index].flags.isIK = true;
		skeleton.data[toe_L_IK_index].flags.isVisible = true;
		skeleton.data[toe_L_IK_index].flags.isEnabled = true;
		if (ankle_L_index != -1) {
			skeleton.data[toe_L_IK_index].ik_target = toe_L_index;
			skeleton.data[toe_L_IK_index].ik_loop = 3;
			skeleton.data[toe_L_IK_index].ik_angle_unit = 4.0f;
			skeleton.data[toe_L_IK_index].ik_bone_count = 1;
			if (skeleton.data[toe_L_IK_index].ik_bone != NULL) {delete[] skeleton.data[toe_L_IK_index].ik_bone;}
			skeleton.data[toe_L_IK_index].ik_bone = new pmx_skeleton_ik[skeleton.data[toe_L_IK_index].ik_bone_count];
			skeleton.data[toe_L_IK_index].ik_bone[0].index = ankle_L_index;
			skeleton.data[toe_L_IK_index].ik_bone[0].ik_enable_limits = 0;
			}
		}
	if (toe_R_IK_update && toe_R_index != -1 && toe_R_IK_index != -1) {
		skeleton.data[toe_R_IK_index].jpn_name = mmd_bn.toeIKR;
		skeleton.data[toe_R_IK_index].eng_name = "toe IK_R";
		skeleton.data[toe_R_IK_index].position = skeleton.data[toe_R_index].position;
		skeleton.data[toe_R_IK_index].boneDestPos.y -= 1;
		skeleton.data[toe_R_IK_index].parent = leg_R_IK_index;
		skeleton.data[toe_R_IK_index].layer = 1;
		skeleton.data[toe_R_IK_index].flags.hasConnection = false;
		skeleton.data[toe_R_IK_index].flags.isRotatable = true;
		skeleton.data[toe_R_IK_index].flags.isMovable = true;
		skeleton.data[toe_R_IK_index].flags.isIK = true;
		skeleton.data[toe_R_IK_index].flags.isVisible = true;
		skeleton.data[toe_R_IK_index].flags.isEnabled = true;
		if (ankle_R_index != -1) {
			skeleton.data[toe_R_IK_index].ik_target = toe_R_index;
			skeleton.data[toe_R_IK_index].ik_loop = 3;
			skeleton.data[toe_R_IK_index].ik_angle_unit = 4.0f;
			skeleton.data[toe_R_IK_index].ik_bone_count = 1;
			if (skeleton.data[toe_R_IK_index].ik_bone != NULL) {delete[] skeleton.data[toe_R_IK_index].ik_bone;}
			skeleton.data[toe_R_IK_index].ik_bone = new pmx_skeleton_ik[skeleton.data[toe_R_IK_index].ik_bone_count];
			skeleton.data[toe_R_IK_index].ik_bone[0].index = ankle_R_index;
			skeleton.data[toe_R_IK_index].ik_bone[0].ik_enable_limits = 0;
			}
		}

	// for some reason any bones inbetween need to be set with a deform of 1?
	if (leg_L_index != -1 && leg_R_index != -1 && ankle_L_index != -1 && ankle_R_index != -1) {
		signed long* childs = NULL;
		unsigned long child_count = 0;

		childs = new signed long[skeleton.count];
		skeleton.getChildren(leg_L_index, childs, child_count);
		skeleton.getChildren(leg_R_index, childs, child_count);

		for (unsigned long i = 0; i < child_count; i++) {
			if (childs[i] > -1 && childs[i] != knee_L_index && childs[i] != ankle_L_index && childs[i] != toe_L_index && childs[i] != knee_R_index && childs[i] != ankle_R_index && childs[i] != toe_R_index) {
				skeleton.data[childs[i]].layer = 1;
				}
			}
		if (childs != NULL) {delete[] childs;}
		}
	}
