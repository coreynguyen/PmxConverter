#include "pmx_mesh.h"

#include <algorithm>
#include <cmath>

bool pmxmesh::readPMXfile (std::string filename) {
	if (!pmx.openFile(filename)) {
		return false;
		}
	if (!header.readHeader(pmx)) {
		pmxlog::fail("not a PMX 2.0/2.1 file");
		return false;
		}
	vertices.readVertices(pmx, header);
	faces.readFaces(pmx, header);
	textures.readTextures(pmx, header);
	materials.readMaterials(pmx, header);
	skeleton.readSkeleton(pmx, header);
	morphs.readMorphs(pmx, header);
	frames.readFrames(pmx, header);
	rigidBodies.readRBodies(pmx, header);
	joints.readJoints(pmx, header);
	return true;
	}

// Collapse each vertex to the smallest deform type that represents it
// exactly: merges duplicate bones, drops zero / invalid influences,
// normalises, then BDEF1 / BDEF2 / BDEF4. SDEF and QDEF are left alone.
// dropBelow > 0 additionally discards influences under that weight
// ("Reduce Vertex Weights"); the old version quantised every weight to
// 0.1 steps, which visibly broke skinning.
void pmxmesh::packWeights (float dropBelow) {
	const signed long nb = (signed long)skeleton.count;
	for (unsigned long v = 0; v < vertices.count; v++) {
		pmx_weight &w = vertices.weight[v];
		if (w.type == 3 || w.type == 4) continue;
		int n = (w.type == 0) ? 1 : (w.type == 1) ? 2 : 4;
		float wt[4]; signed long bi[4]; int k = 0;
		if (w.type == 0) { w.weight[0] = 1.0f; }
		if (w.type == 1) { w.weight[1] = 1.0f - w.weight[0]; }
		for (int i = 0; i < n; i++) {
			const signed long b = w.boneid[i];
			const float f = w.weight[i];
			if (b < 0 || b >= nb || !(f > 0.0f) || std::isnan(f)) continue;
			int j = 0;
			while (j < k && bi[j] != b) j++;
			if (j < k) { wt[j] += f; continue; }
			bi[k] = b; wt[k] = f; k++;
			}
		// strongest first
		for (int i = 1; i < k; i++)
			for (int j = i; j > 0 && wt[j] > wt[j - 1]; j--) { std::swap(wt[j], wt[j - 1]); std::swap(bi[j], bi[j - 1]); }
		if (dropBelow > 0.0f && k > 1) {
			float tot = 0.0f; for (int i = 0; i < k; i++) tot += wt[i];
			int keep = 1;
			while (keep < k && wt[keep] / tot >= dropBelow) keep++;
			k = keep;
			}
		float tot = 0.0f; for (int i = 0; i < k; i++) tot += wt[i];
		for (int i = 0; i < 4; i++) { w.boneid[i] = -1; w.weight[i] = 0.0f; }
		if (k == 0) {
			// no usable influence: pin to root (or leave unbound if no bones)
			w.type = 0; w.boneid[0] = nb > 0 ? 0 : -1; w.weight[0] = 1.0f;
			continue;
			}
		for (int i = 0; i < k; i++) { w.boneid[i] = bi[i]; w.weight[i] = wt[i] / tot; }
		if (k == 1)      { w.type = 0; w.weight[0] = 1.0f; }
		else if (k == 2) { w.type = 1; w.weight[1] = 1.0f - w.weight[0]; }
		else             { w.type = 2; }
		}
	}

// Repair / report references that would produce a file MMD rejects.
void pmxmesh::validateForWrite () {
	// importers that bail half way can leave a count without its array
	if (!skeleton.data) skeleton.count = 0;
	if (!faces.data) faces.count = 0;
	if (!textures.data) textures.count = 0;
	if (!materials.data) materials.count = 0;
	if (!frames.data) frames.count = 0;
	if (!rigidBodies.data) rigidBodies.count = 0;
	if (!joints.data) joints.count = 0;
	if (!morphs.entries) morphs.count = 0;
	if (!vertices.position || !vertices.normal || !vertices.texcorrd0 || !vertices.weight || !vertices.edgeScale) {
		if (vertices.count) throw pmx_read_error("incomplete vertex data");
		}
	const signed long nb = (signed long)skeleton.count;
	const signed long nt = (signed long)textures.count;
	unsigned long fixed = 0;
	// faces
	unsigned long badf = 0;
	for (unsigned long i = 0; i < faces.count; i++) {
		if (faces.data[i] >= vertices.count) { faces.data[i] = 0; badf++; }
		}
	if (badf) pmxlog::warn() << badf << " face indices were out of range and were clamped" << std::endl;
	// material face ranges must sum to the index count
	unsigned long total = 0;
	for (unsigned long m = 0; m < materials.count; m++) {
		pmx_material_info &mi = materials.data[m];
		mi.numFaces -= mi.numFaces % 3;
		if (total + mi.numFaces > faces.count) { mi.numFaces = faces.count - total; fixed++; }
		total += mi.numFaces;
		if (mi.diffusemap_index >= nt || mi.diffusemap_index < -1) { mi.diffusemap_index = -1; fixed++; }
		if (mi.spheremap_index >= nt || mi.spheremap_index < -1) { mi.spheremap_index = -1; fixed++; }
		if (mi.toonmap_type == notshared && (mi.toonmap_index >= nt || mi.toonmap_index < -1)) { mi.toonmap_index = -1; fixed++; }
		}
	if (materials.count > 0 && total < faces.count) {
		materials.data[materials.count - 1].numFaces += faces.count - total;
		fixed++;
		}
	// bones
	for (signed long b = 0; b < nb; b++) {
		pmx_skeleton_data &d = skeleton.data[b];
		if (d.parent >= nb || d.parent < -1 || d.parent == b) { d.parent = -1; fixed++; }
		if (d.flags.hasConnection && (d.boneDestIndex >= nb || d.boneDestIndex < -1)) { d.boneDestIndex = -1; fixed++; }
		if ((d.flags.addRotationLink || d.flags.addMoveLink) && (d.linkIndex >= nb || d.linkIndex < -1)) {
			d.flags.addRotationLink = d.flags.addMoveLink = false; fixed++;
			}
		if (d.flags.isIK) {
			bool ok = d.ik_target >= 0 && d.ik_target < nb;
			for (unsigned long x = 0; ok && x < d.ik_bone_count; x++)
				ok = d.ik_bone[x].index >= 0 && d.ik_bone[x].index < nb;
			if (!ok) { d.flags.isIK = false; fixed++; pmxlog::warn() << "IK on bone '" << d.eng_name << "' referenced missing bones and was removed" << std::endl; }
			}
		}
	// frames
	for (unsigned long f = 0; f < frames.count; f++) {
		pmx_frame_data &fd = frames.data[f];
		unsigned long o = 0;
		for (unsigned long n = 0; n < fd.numOfNodes; n++) {
			const pmx_frame_node &nd = fd.nodes[n];
			const signed long lim = nd.type == frame_bone ? nb : (signed long)morphs.count;
			if (nd.index >= 0 && nd.index < lim) fd.nodes[o++] = nd;
			else fixed++;
			}
		fd.numOfNodes = o;
		}
	if (fixed) pmxlog::dbg() << fixed << " invalid references repaired before writing" << std::endl;
	}

// Smallest legal index width for each table. Vertex indices are unsigned
// (1/2/4), the rest are signed with -1 meaning "none".
void pmxmesh::chooseIndexSizes () {
	auto vsz = [](unsigned long n) -> unsigned int { return n <= 0xFF ? 1 : n <= 0xFFFF ? 2 : 4; };
	auto ssz = [](unsigned long n) -> unsigned int { return n <= 0x7F ? 1 : n <= 0x7FFF ? 2 : 4; };
	header.flags.vert_size  = vsz(vertices.count);
	header.flags.tex_size   = ssz(textures.count);
	header.flags.mat_size   = ssz(materials.count);
	header.flags.bone_size  = ssz(skeleton.count);
	header.flags.morph_size = ssz(morphs.count);
	header.flags.rbody_size = ssz(rigidBodies.count);
	}

// Texture paths in a PMX are relative to the .pmx. When the output goes to a
// different folder than the source (Output Folder option), rebase them.
void pmxmesh::rebaseTextures (const std::string &newDir) {
	const std::string oldDir = pmx.getPath();
	if (oldDir.empty() || newDir.empty() || lcase(oldDir) == lcase(newDir)) return;
	for (unsigned long t = 0; t < textures.count; t++) {
		std::string &tex = textures.data[t];
		if (tex.empty() || tex[0] == '<') continue;
		const bool absolute = tex.size() > 1 && (tex[1] == ':' || tex[0] == '\\' || tex[0] == '/');
		if (absolute) continue;
		const std::string abs = isPathRelative(tex)
			? getAbsolutePathFromRelative(oldDir, getFilenamePath(tex)) + filenameFromPath(tex)
			: oldDir + tex;
		tex = getRelativePathFromAbsolute(newDir, getFilenamePath(abs)) + filenameFromPath(abs);
		}
	}

bool pmxmesh::writePMXfile (settings &user, std::string filename) {
	// !! THIS REUSES (OVERWRITES) THE MEMORY FILE !!
	pmxlog::dbg() << "write PMX: " << filename << std::endl;

	if (user.repair_filepaths == true && textures.count > 0) {
		repair_paths(user);
		}

	if (user.replace_bone_names && skeleton.count > 0) {
		std::string new_bone_name;
		for (unsigned long i = 0; i < skeleton.count; i++) {
			new_bone_name = replaceFromStringFromList(skeleton.data[i].eng_name, user.langFileCount, user.langArray);
			if (new_bone_name == skeleton.data[i].eng_name) {
				// no hit on the English name, try the Japanese slot
				new_bone_name = replaceFromStringFromList(skeleton.data[i].jpn_name, user.langFileCount, user.langArray);
				if (new_bone_name != skeleton.data[i].jpn_name) {
					skeleton.data[i].eng_name = skeleton.data[i].jpn_name;
					skeleton.data[i].jpn_name = new_bone_name;
					}
				}
			else {
				skeleton.data[i].jpn_name = new_bone_name;
				}
			}
		constructIKs();
		}

	rebaseTextures(getFilenamePath(filename));
	optimizeFile(user);
	packWeights(user.reduce_vertex_weights ? 0.1f : 0.0f);
	ensureDisplayFrames();
	validateForWrite();
	chooseIndexSizes();

	// MMD only reads UTF-16 reliably
	header.flags.enumencoding = strEncoding::UTF16;
	header.flags.uv_count = vertices.uv_count;

	unsigned long estimate = header.sizeOf() + vertices.sizeOf(header) + faces.sizeOf(header) +
		textures.sizeOf(header) + materials.sizeOf(header) + skeleton.sizeOf(header) +
		morphs.sizeOf(header) + frames.sizeOf(header) + rigidBodies.sizeOf(header) + joints.sizeOf(header);

	pmx.sizeBuffer(estimate > 0 ? estimate : 64);
	pmx.seek(0, set);
	header.writeHeader(pmx);
	vertices.writeVertices(pmx, header, user.mesh_scale, user.flipUV);
	faces.writeFaces(pmx, header);
	textures.writeTextures(pmx, header);
	materials.writeMaterials(pmx, header);
	skeleton.writeSkeleton(pmx, header, user.mesh_scale);
	morphs.writeMorphs(pmx, header, user.mesh_scale);
	frames.writeFrames(pmx, header);
	rigidBodies.writeRBodies(pmx, header, user.mesh_scale);
	joints.writeJoints(pmx, header, user.mesh_scale);

	// write exactly what was produced (the old writer padded the file out
	// to the over-estimated size with zeros)
	const unsigned long written = pmx.ftell();
	if (written != estimate) pmxlog::dbg() << "size estimate " << estimate << " vs written " << written << std::endl;
	if (!pmx.writeFile(filename, 0, written, false)) {
		pmxlog::err() << "could not write '" << filename << "'" << std::endl;
		return false;
		}
	return true;
	}

bool pmxmesh::importToPmxfile (settings &user, std::string filename) {
	if (!doesFileExist(filename)) {
		pmxlog::fail("file not found");
		return false;
		}
	const std::string ftype = lcase(getFilenameType(filename));
	bool ok = true;
	if (ftype == ".ascii")      { ok = importXnalaraAscii(filename, user.hide_hidden_meshes); }
	else if (ftype == ".3ds")   { ok = import3dsMesh(filename); }
	else if (ftype == ".sge")   { ok = importSgeMesh(filename); }
	else if (ftype == ".obj")   { ok = importWaveFrontMesh(filename); }
	else if (ftype == ".mesh")  { ok = importXnalaraMesh(filename, user.hide_hidden_meshes); }
	else if (ftype == ".xps")   { ok = importXnalaraMesh(filename, user.hide_hidden_meshes); }
	else if (ftype == ".smd")   { ok = importSourceModelData(filename); }
	else if (ftype == ".mdl")   {
		pmxlog::fail("Source / Quake .mdl isn't supported; decompile to .smd first");
		return false;
		}
	else if (ftype == ".yobj")  {
		fmtYOBJ yobj;
		yobj.read(filename);
		ok = importYokesModel(yobj);
		}
	else if (ftype == ".pmx")   { ok = readPMXfile(filename); }
	else {
		pmxlog::fail("unsupported file type '" + ftype + "'");
		return false;
		}
	if (ok && vertices.count == 0 && skeleton.count == 0) {
		pmxlog::fail("no geometry or bones found (unsupported variant?)");
		return false;
		}
	return ok;
	}
