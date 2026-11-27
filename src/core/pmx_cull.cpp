// pmx_cull.cpp - "Remove Unused Bones" and default display frames.
//
// removeUnusedBones() replaces the 2020 version, which: indexed bone morphs
// as bones[i][array] instead of bones[array][i] (heap overflow on any PMX
// with bone morphs), copied IK links using the *bone* count (overflow),
// dropped every bone's flags (bones became invisible / unrotatable), wrote
// tail.z into tail.x, and deleted IK targets / links / append parents that
// the kept bones still referenced.
#include "pmx_mesh.h"

#include <vector>

void pmxmesh::removeUnusedBones () {
	const unsigned long n = skeleton.count;
	if (n == 0 || vertices.count == 0) return;
	std::vector<char> keep(n, 0);
	auto mark = [&](signed long b) { if (b >= 0 && (unsigned long)b < n) keep[b] = 1; };

	keep[0] = 1;	// root / 全ての親 stays: motions key it
	for (unsigned long v = 0; v < vertices.count; v++) {
		const pmx_weight &w = vertices.weight[v];
		const int cnt = (w.type == 0) ? 1 : (w.type == 1 || w.type == 3) ? 2 : 4;
		for (int i = 0; i < cnt; i++) {
			const float f = (w.type == 0) ? 1.0f : (w.type == 1 || w.type == 3) ? (i == 0 ? w.weight[0] : 1.0f - w.weight[0]) : w.weight[i];
			if (f > 0.0f) mark(w.boneid[i]);
			}
		}
	for (unsigned long i = 0; i < n; i++) if (skeleton.data[i].flags.isIK) keep[i] = 1;
	for (unsigned long m = 0; m < morphs.count; m++) {
		const pmx_morph_entry &e = morphs.entries[m];
		if (e.type != morphTypeID::bone || e.array_index < 0) continue;
		for (unsigned long k = 0; k < e.count; k++) mark(morphs.bones[e.array_index][k].index);
		}
	for (unsigned long r = 0; r < rigidBodies.count; r++) mark(rigidBodies.data[r].parent);

	// closure: whatever a kept bone points at must stay too
	for (bool changed = true; changed;) {
		changed = false;
		for (unsigned long i = 0; i < n; i++) {
			if (!keep[i]) continue;
			const pmx_skeleton_data &d = skeleton.data[i];
			std::vector<signed long> refs;
			if (d.flags.addRotationLink || d.flags.addMoveLink) refs.push_back(d.linkIndex);
			if (d.flags.isIK) {
				refs.push_back(d.ik_target);
				for (unsigned long x = 0; x < d.ik_bone_count; x++) refs.push_back(d.ik_bone[x].index);
				}
			for (signed long r : refs) {
				if (r >= 0 && (unsigned long)r < n && !keep[r]) { keep[r] = 1; changed = true; }
				}
			}
		}

	std::vector<signed long> map(n, -1);
	unsigned long kept = 0;
	for (unsigned long i = 0; i < n; i++) if (keep[i]) map[i] = (signed long)kept++;
	if (kept == n) return;
	pmxlog::info() << "removed " << (n - kept) << " unused bones (" << kept << " kept)" << std::endl;

	auto remap = [&](signed long b) -> signed long { return (b >= 0 && (unsigned long)b < n) ? map[b] : -1; };
	// nearest kept ancestor (cycle safe)
	auto kept_parent = [&](unsigned long i) -> signed long {
		signed long p = skeleton.data[i].parent;
		for (unsigned long guard = 0; p >= 0 && (unsigned long)p < n && guard < n; guard++) {
			if (keep[p]) return map[p];
			p = skeleton.data[p].parent;
			}
		return -1;
		};

	pmx_skeleton_data* nd = new pmx_skeleton_data[kept];
	for (unsigned long i = 0; i < n; i++) {
		if (!keep[i]) continue;
		pmx_skeleton_data &dst = nd[map[i]];
		pmx_skeleton_data &src = skeleton.data[i];
		dst = src;                 // shallow: takes ownership of ik_bone
		src.ik_bone = NULL; src.ik_bone_count = 0;
		dst.parent = kept_parent(i);
		if (dst.flags.hasConnection) {
			const signed long t = remap(dst.boneDestIndex);
			if (t < 0) {
				dst.flags.hasConnection = false;
				const signed long ot = src.boneDestIndex;
				if (ot >= 0 && (unsigned long)ot < n) {
					dst.boneDestPos = p3(skeleton.data[ot].position.x - src.position.x,
					                     skeleton.data[ot].position.y - src.position.y,
					                     skeleton.data[ot].position.z - src.position.z);
					}
				else dst.boneDestPos = p3(0.0f, 0.1f, 0.0f);
				}
			else dst.boneDestIndex = t;
			}
		if (dst.flags.addRotationLink || dst.flags.addMoveLink) dst.linkIndex = remap(dst.linkIndex);
		if (dst.flags.isIK) {
			dst.ik_target = remap(dst.ik_target);
			for (unsigned long x = 0; x < dst.ik_bone_count; x++) dst.ik_bone[x].index = remap(dst.ik_bone[x].index);
			}
		}
	skeleton.free();
	skeleton.data = nd;
	skeleton.count = kept;

	for (unsigned long v = 0; v < vertices.count; v++)
		for (int i = 0; i < 4; i++) vertices.weight[v].boneid[i] = remap(vertices.weight[v].boneid[i]);
	for (unsigned long m = 0; m < morphs.count; m++) {
		const pmx_morph_entry &e = morphs.entries[m];
		if (e.type != morphTypeID::bone || e.array_index < 0) continue;
		for (unsigned long k = 0; k < e.count; k++) morphs.bones[e.array_index][k].index = remap(morphs.bones[e.array_index][k].index);
		}
	for (unsigned long r = 0; r < rigidBodies.count; r++) rigidBodies.data[r].parent = remap(rigidBodies.data[r].parent);
	for (unsigned long f = 0; f < frames.count; f++) {
		pmx_frame_data &fd = frames.data[f];
		unsigned long o = 0;
		for (unsigned long k = 0; k < fd.numOfNodes; k++) {
			pmx_frame_node nd2 = fd.nodes[k];
			if (nd2.type == frame_bone) { nd2.index = remap(nd2.index); if (nd2.index < 0) continue; }
			fd.nodes[o++] = nd2;
			}
		fd.numOfNodes = o;
		}
	setBoneEndPoints();
	}

// Imported (non-PMX) models arrive with no display frames, which means none
// of their bones show up in MMD's timeline until someone fixes it in
// PmxEditor. Build Root / 表情 / Bones frames when nothing is there.
void pmxmesh::ensureDisplayFrames () {
	bool anyNodes = false;
	for (unsigned long f = 0; f < frames.count; f++) if (frames.data[f].numOfNodes) anyNodes = true;
	if (anyNodes || skeleton.count == 0) return;
	frames.free();
	frames.count = 3;
	frames.data = new pmx_frame_data[3];
	pmx_frame_data &root = frames.data[0];
	root.jpn_name = "Root"; root.eng_name = "Root";
	root.type = (frametype)1;	// special frame
	root.numOfNodes = 1;
	root.nodes = new pmx_frame_node[1];
	root.nodes[0].type = frame_bone; root.nodes[0].index = 0;

	pmx_frame_data &exp = frames.data[1];
	exp.jpn_name = "\xE8\xA1\xA8\xE6\x83\x85";	// 表情
	exp.eng_name = "Exp";
	exp.type = (frametype)1;
	exp.numOfNodes = morphs.count;
	exp.nodes = morphs.count ? new pmx_frame_node[morphs.count] : NULL;
	for (unsigned long m = 0; m < morphs.count; m++) { exp.nodes[m].type = frame_morph; exp.nodes[m].index = (signed long)m; }

	pmx_frame_data &bf = frames.data[2];
	bf.jpn_name = "\xE3\x83\x9C\xE3\x83\xBC\xE3\x83\xB3";	// ボーン
	bf.eng_name = "Bones";
	bf.type = (frametype)0;
	bf.numOfNodes = skeleton.count - 1;
	bf.nodes = bf.numOfNodes ? new pmx_frame_node[bf.numOfNodes] : NULL;
	for (unsigned long b = 1; b < skeleton.count; b++) { bf.nodes[b - 1].type = frame_bone; bf.nodes[b - 1].index = (signed long)b; }
	}
