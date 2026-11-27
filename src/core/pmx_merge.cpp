// pmx_merge.cpp - append one model onto another ("Merge Inputs").
//
// Rewritten in 2026. The 2020 version allocated the skeleton as
// org.count + org.count (so any second model with more bones than the
// first overflowed), read the second model's morph entries at
// [m + org.count], fell through from material morphs into flip morphs,
// and never offset the second model's frame / rigid body / joint indices.
#include "pmx_mesh.h"

#include <vector>

struct pmx_merger {
	template <class T>
	static T* grow (T* a, unsigned long na, unsigned long nb) {
		T* r = new T[na + nb]();
		for (unsigned long i = 0; i < na; i++) r[i] = a[i];
		delete[] a;
		return r;
		}

	// Append B's per-type morph arrays onto A's (deep copy of B, A moved).
	template <class T, class Fix>
	static void morph_type (pmx_morph &A, const pmx_morph &B, T** pmx_morph::*arr, int t, Fix fix) {
		const unsigned long na = A.counts[t], nb = B.counts[t];
		if (nb == 0) return;
		T** r = new T*[na + nb]();
		for (unsigned long i = 0; i < na; i++) r[i] = (A.*arr)[i];
		for (unsigned long e = 0; e < B.count; e++) {
			const pmx_morph_entry &me = B.entries[e];
			if ((int)me.type != t || me.array_index < 0 || (unsigned long)me.array_index >= nb || me.count == 0) continue;
			const T* src = (B.*arr)[me.array_index];
			if (!src) continue;
			T* c = new T[me.count];
			for (unsigned long k = 0; k < me.count; k++) { c[k] = src[k]; fix(c[k]); }
			r[na + me.array_index] = c;
			}
		delete[] (A.*arr);
		(A.*arr) = r;
		A.counts[t] = na + nb;
		}

	static void run (pmxmesh &A, pmxmesh &B) {
		const unsigned long nvA = A.vertices.count, nfA = A.faces.count, nmA = A.materials.count;
		const unsigned long nbA = A.skeleton.count, nmoA = A.morphs.count, nrA = A.rigidBodies.count;
		auto off = [](signed long v, unsigned long o) -> signed long { return v >= 0 ? v + (signed long)o : v; };

		// ---- source path / header -------------------------------------
		const bool firstPart = A.vertices.count == 0 && A.skeleton.count == 0 && A.materials.count == 0;
		if (A.pmx.getFilepath().empty()) A.pmx.setSource(B.pmx.getFilepath());
		if (firstPart) {
			A.header.jpn_modelname = B.header.jpn_modelname;
			A.header.eng_modelname = B.header.eng_modelname;
			A.header.jpn_disclaimer = B.header.jpn_disclaimer;
			A.header.eng_disclaimer = B.header.eng_disclaimer;
			}

		// ---- vertices -------------------------------------------------
		pmx_vertices &va = A.vertices; const pmx_vertices &vb = B.vertices;
		if (vb.count) {
			const unsigned long n = nvA + vb.count;
			const unsigned long uvn = va.uv_count > vb.uv_count ? va.uv_count : vb.uv_count;
			va.position  = grow(va.position, nvA, vb.count);
			va.normal    = grow(va.normal, nvA, vb.count);
			va.texcorrd0 = grow(va.texcorrd0, nvA, vb.count);
			va.weight    = grow(va.weight, nvA, vb.count);
			va.edgeScale = grow(va.edgeScale, nvA, vb.count);
			for (unsigned long i = 0; i < vb.count; i++) {
				const unsigned long d = nvA + i;
				va.position[d] = vb.position[i];
				va.normal[d] = vb.normal[i];
				va.texcorrd0[d] = vb.texcorrd0[i];
				va.weight[d] = vb.weight[i];
				for (int k = 0; k < 4; k++) va.weight[d].boneid[k] = off(vb.weight[i].boneid[k], nbA);
				va.edgeScale[d] = vb.edgeScale ? vb.edgeScale[i] : 1.0f;
				}
			if (uvn > 0) {
				p4** uv = new p4*[uvn];
				for (unsigned long u = 0; u < uvn; u++) {
					uv[u] = new p4[n]();
					if (u < va.uv_count && va.texcorrd1) for (unsigned long i = 0; i < nvA; i++) uv[u][i] = va.texcorrd1[u][i];
					if (u < vb.uv_count && vb.texcorrd1) for (unsigned long i = 0; i < vb.count; i++) uv[u][nvA + i] = vb.texcorrd1[u][i];
					}
				if (va.texcorrd1) { for (unsigned long u = 0; u < va.uv_count; u++) delete[] va.texcorrd1[u]; delete[] va.texcorrd1; }
				va.texcorrd1 = uv;
				}
			va.uv_count = uvn;
			va.count = n;
			A.header.flags.uv_count = uvn;
			}

		// ---- faces ----------------------------------------------------
		if (B.faces.count) {
			A.faces.data = grow(A.faces.data, nfA, B.faces.count);
			for (unsigned long i = 0; i < B.faces.count; i++) A.faces.data[nfA + i] = B.faces.data[i] + nvA;
			A.faces.count = nfA + B.faces.count;
			}

		// ---- textures (deduplicated by path) --------------------------
		// B's relative texture paths are rebased onto A's folder.
		std::vector<signed long> texMap(B.textures.count, -1);
		const std::string pa = A.pmx.getPath(), pb = B.pmx.getPath();
		for (unsigned long t = 0; t < B.textures.count; t++) {
			std::string tex = B.textures.data[t];
			const bool absolute = tex.size() > 1 && (tex[1] == ':' || tex[0] == '\\' || tex[0] == '/');
			if (!absolute && !pb.empty() && lcase(pa) != lcase(pb)) {
				std::string abs = isPathRelative(tex) ? getAbsolutePathFromRelative(pb, getFilenamePath(tex)) + filenameFromPath(tex) : pb + tex;
				tex = pa.empty() ? abs : getRelativePathFromAbsolute(pa, getFilenamePath(abs)) + filenameFromPath(abs);
				}
			signed long idx = A.textures.getIndex(tex);
			if (idx < 0) {
				A.textures.data = grow(A.textures.data, A.textures.count, 1);
				A.textures.data[A.textures.count] = tex;
				idx = (signed long)A.textures.count++;
				}
			texMap[t] = idx;
			}
		auto tex = [&](signed long i) -> signed long { return (i >= 0 && (unsigned long)i < texMap.size()) ? texMap[i] : -1; };

		// ---- materials --------------------------------------------------
		if (B.materials.count) {
			A.materials.data = grow(A.materials.data, nmA, B.materials.count);
			for (unsigned long m = 0; m < B.materials.count; m++) {
				pmx_material_info &d = A.materials.data[nmA + m];
				d = B.materials.data[m];
				d.diffusemap_index = tex(d.diffusemap_index);
				d.spheremap_index = tex(d.spheremap_index);
				if (d.toonmap_type == notshared) d.toonmap_index = tex(d.toonmap_index);	// shared = toon01..10 slot
				}
			A.materials.count = nmA + B.materials.count;
			}

		// ---- bones ------------------------------------------------------
		if (B.skeleton.count) {
			A.skeleton.data = grow(A.skeleton.data, nbA, B.skeleton.count);
			for (unsigned long s = 0; s < B.skeleton.count; s++) {
				pmx_skeleton_data &d = A.skeleton.data[nbA + s];
				const pmx_skeleton_data &src = B.skeleton.data[s];
				d = src;
				d.ik_bone = NULL;
				if (src.ik_bone_count && src.ik_bone) {
					d.ik_bone = new pmx_skeleton_ik[src.ik_bone_count];
					for (unsigned long k = 0; k < src.ik_bone_count; k++) { d.ik_bone[k] = src.ik_bone[k]; d.ik_bone[k].index = off(src.ik_bone[k].index, nbA); }
					}
				else d.ik_bone_count = 0;
				d.parent = off(d.parent, nbA);
				if (d.flags.hasConnection) d.boneDestIndex = off(d.boneDestIndex, nbA);
				if (d.flags.addRotationLink || d.flags.addMoveLink) d.linkIndex = off(d.linkIndex, nbA);
				if (d.flags.isIK) d.ik_target = off(d.ik_target, nbA);
				}
			A.skeleton.count = nbA + B.skeleton.count;
			}

		// ---- morphs -----------------------------------------------------
		if (B.morphs.count) {
			pmx_morph &ma = A.morphs; const pmx_morph &mb = B.morphs;
			unsigned long typeBase[11];
			for (int t = 0; t < 11; t++) typeBase[t] = ma.counts[t];
			morph_type(ma, mb, &pmx_morph::group,      0, [&](pmx_morph_group &x)    { x.index = off(x.index, nmoA); });
			morph_type(ma, mb, &pmx_morph::verts,      1, [&](pmx_morph_verts &x)    { x.index = off(x.index, nvA); });
			morph_type(ma, mb, &pmx_morph::bones,      2, [&](pmx_morph_bone &x)     { x.index = off(x.index, nbA); });
			morph_type(ma, mb, &pmx_morph::texcoord0s, 3, [&](pmx_morph_texcoord &x) { x.index = off(x.index, nvA); });
			morph_type(ma, mb, &pmx_morph::texcoord1s, 4, [&](pmx_morph_texcoord &x) { x.index = off(x.index, nvA); });
			morph_type(ma, mb, &pmx_morph::texcoord2s, 5, [&](pmx_morph_texcoord &x) { x.index = off(x.index, nvA); });
			morph_type(ma, mb, &pmx_morph::texcoord3s, 6, [&](pmx_morph_texcoord &x) { x.index = off(x.index, nvA); });
			morph_type(ma, mb, &pmx_morph::texcoord4s, 7, [&](pmx_morph_texcoord &x) { x.index = off(x.index, nvA); });
			morph_type(ma, mb, &pmx_morph::materials,  8, [&](pmx_morph_material &x) { x.index = off(x.index, nmA); });	// -1 = all materials
			morph_type(ma, mb, &pmx_morph::flips,      9, [&](pmx_morph_flip &x)     { x.index = off(x.index, nmoA); });
			morph_type(ma, mb, &pmx_morph::impulses,  10, [&](pmx_morph_impulse &x)  { x.index = off(x.index, nrA); });
			ma.entries = grow(ma.entries, nmoA, mb.count);
			for (unsigned long e = 0; e < mb.count; e++) {
				pmx_morph_entry &d = ma.entries[nmoA + e];
				d = mb.entries[e];
				if (d.array_index >= 0) d.array_index += (signed long)typeBase[(int)d.type];
				d.list_index = (signed long)(nmoA + (d.list_index >= 0 ? (unsigned long)d.list_index : e));
				}
			ma.count = nmoA + mb.count;
			}

		// ---- display frames: same-named frames are combined ------------
		for (unsigned long f = 0; f < B.frames.count; f++) {
			const pmx_frame_data &src = B.frames.data[f];
			signed long into = -1;
			for (unsigned long g = 0; g < A.frames.count; g++) if (A.frames.data[g].eng_name == src.eng_name && A.frames.data[g].jpn_name == src.jpn_name) into = (signed long)g;
			if (into < 0) {
				A.frames.data = grow(A.frames.data, A.frames.count, 1);
				pmx_frame_data &d = A.frames.data[A.frames.count];
				d.jpn_name = src.jpn_name; d.eng_name = src.eng_name; d.type = src.type;
				d.numOfNodes = 0; d.nodes = NULL;
				into = (signed long)A.frames.count++;
				}
			pmx_frame_data &d = A.frames.data[into];
			if (src.numOfNodes == 0) continue;
			d.nodes = grow(d.nodes, d.numOfNodes, src.numOfNodes);
			for (unsigned long k = 0; k < src.numOfNodes; k++) {
				pmx_frame_node nd = src.nodes[k];
				nd.index = off(nd.index, nd.type == frame_bone ? nbA : nmoA);
				d.nodes[d.numOfNodes + k] = nd;
				}
			d.numOfNodes += src.numOfNodes;
			}

		// ---- physics ----------------------------------------------------
		if (B.rigidBodies.count) {
			A.rigidBodies.data = grow(A.rigidBodies.data, nrA, B.rigidBodies.count);
			for (unsigned long r = 0; r < B.rigidBodies.count; r++) {
				A.rigidBodies.data[nrA + r] = B.rigidBodies.data[r];
				A.rigidBodies.data[nrA + r].parent = off(B.rigidBodies.data[r].parent, nbA);
				}
			A.rigidBodies.count = nrA + B.rigidBodies.count;
			}
		if (B.joints.count) {
			const unsigned long njA = A.joints.count;
			A.joints.data = grow(A.joints.data, njA, B.joints.count);
			for (unsigned long j = 0; j < B.joints.count; j++) {
				pmx_joints_data &d = A.joints.data[njA + j];
				d = B.joints.data[j];
				d.joint_6DOF1.parent = off(d.joint_6DOF1.parent, nrA);
				d.joint_6DOF1.child = off(d.joint_6DOF1.child, nrA);
				}
			A.joints.count = njA + B.joints.count;
			}
		}
	};

bool pmxmesh::merge (pmxmesh &pmx_new) {
	pmx_merger::run(*this, pmx_new);
	return true;
	}
