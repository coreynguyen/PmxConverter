#include "pmx_mesh.h"

bool pmxmesh::importQuakeModel (std::string filename) {
	/*
	memory mdl;
	mdl.openFile(filename);
	pmxlog::dbg() << "QuackModel" << std::endl;
	int id = mdl.readlong();
	if (id != 0x54534449) {return false;}
	int version = mdl.readlong();
	int checksum = mdl.readlong();
	std::string name = mdl.readstring(-1, 0, 0, 0); // 64 bytes reserved
	mdl.seek(0x4C, seekType::set);
	unsigned int dataLength = mdl.readlong();	// Data size of MDL file in bytes.
	if (dataLength < mdl.size()) {
		return false;
		}
	p3 eyeposition(mdl.readfloat(), mdl.readfloat(), mdl.readfloat());
	p3 illumposition(mdl.readfloat(), mdl.readfloat(), mdl.readfloat());
	p3 hull_min(mdl.readfloat(), mdl.readfloat(), mdl.readfloat());
	p3 hull_max(mdl.readfloat(), mdl.readfloat(), mdl.readfloat());
	p3 view_bbmin(mdl.readfloat(), mdl.readfloat(), mdl.readfloat());
	p3 view_bbmax(mdl.readfloat(), mdl.readfloat(), mdl.readfloat());
	int flags = mdl.readlong();
	mstudiobone_t *bone_data = NULL;
	int bone_count = mdl.readlong();
	int bone_offset = mdl.readlong();
	pmxlog::dbg() << "Bones (" << bone_count << ")\t0x" << bone_offset << std::endl;
	// mstudiobonecontroller_t
	int bonecontroller_count = mdl.readlong();
	int bonecontroller_offset = mdl.readlong();
	// mstudiohitboxset_t
	int hitbox_count = mdl.readlong();
	int hitbox_offset = mdl.readlong();
	// mstudioanimdesc_t
	int localanim_count = mdl.readlong();
	int localanim_offset = mdl.readlong();
	// mstudioseqdesc_t
	int localseq_count = mdl.readlong();
	int localseq_offset = mdl.readlong();
	// ??
	int activitylistversion = mdl.readlong();
	int eventsindexed = mdl.readlong();
	// mstudiotexture_t
	int texture_count = mdl.readlong();
	int texture_offset = mdl.readlong();
	// Each int value, in turn, is an offset relative to the start of this header/the-file,
	int texturedir_count = mdl.readlong();
	int texturedir_offset = mdl.readlong();
	// Each skin-family assigns a texture-id to a skin location
	int skinreference_count = mdl.readlong();
	int skinrfamily_count = mdl.readlong();
	int skinreference_index = mdl.readlong();
	// mstudiobodyparts_t
	int bodypart_count = mdl.readlong();
	int bodypart_offset = mdl.readlong();
	// mstudioattachment_t
	int attachment_count = mdl.readlong();
	int attachment_offset = mdl.readlong();
	// Node values appear to be single bytes, while their names are null-terminated strings.
	int localnode_count = mdl.readlong();
	int localnode_index = mdl.readlong();
	int localnode_name_index = mdl.readlong();
	// mstudioflexdesc_t
	int flexdesc_count = mdl.readlong();
	int flexdesc_index = mdl.readlong();
	// mstudioflexcontroller_t
	int flexcontroller_count = mdl.readlong();
	int flexcontroller_index = mdl.readlong();
	// mstudioflexrule_t
	int flexrules_count = mdl.readlong();
	int flexrules_index = mdl.readlong();
	// mstudioikchain_t
	int ikchain_count = mdl.readlong();
	int ikchain_index = mdl.readlong();
	// mstudiomouth_t
	int mouths_count = mdl.readlong();
	int mouths_index = mdl.readlong();
	// mstudioposeparamdesc_t
	int localposeparam_count = mdl.readlong();
	int localposeparam_index = mdl.readlong();
	// Surface property value (single null-terminated string)
	int surfaceprop_index = mdl.readlong();
	// Unusual: In this one index comes first, then count.
	// Key-value data is a series of strings. If you can't find
	// what you're interested in, check the associated PHY file as well.
	int keyvalue_index = mdl.readlong();
	int keyvalue_count = mdl.readlong();
	// mstudioiklock_t
	int iklock_count = mdl.readlong();
	int iklock_index = mdl.readlong();
	 // Mass of object (4-bytes)
	float mass = mdl.readfloat();
	int contents = mdl.readlong();
	// Other models can be referenced for re-used sequences and animations
	// (See also: The $includemodel QC option.)
	// mstudiomodelgroup_t
	int includemodel_count = mdl.readlong();
	int includemodel_index = mdl.readlong();
	// Placeholder for mutable-void*
	int virtualModel = mdl.readlong();
	// mstudioanimblock_t
	int animblocks_name_index = mdl.readlong();
	int animblocks_count = mdl.readlong();
	int animblocks_index = mdl.readlong();
	// Placeholder for mutable-void*
	int animblockModel = mdl.readlong();
	// Points to a series of bytes?
	int bonetablename_index = mdl.readlong();
	// Placeholder for void*
	int vertex_base = mdl.readlong();
	int offset_base = mdl.readlong();
	// Used with $constantdirectionallight from the QC
	// Model should have flag #13 set if enabled
	int directionaldotproduct = mdl.readbyte();
	// Preferred rather than clamped
	int rootLod = mdl.readbyte();
	// 0 means any allowed, N means Lod 0 -> (N-1)
	int numAllowedRootLods = mdl.readbyte();
	// ??
	int unused1 = mdl.readbyte();
	int unused2 = mdl.readlong();
	// mstudioflexcontrollerui_t
	int flexcontrollerui_count = mdl.readlong();
	int flexcontrollerui_index = mdl.readlong();
	// studiohdr2_t
	int studiohdr2index = mdl.readlong();
	int unused3 = mdl.readlong(); // ??

	if (bone_count > 0 && bone_offset > 0) {
		unsigned long bone_str_offest = 0;
		bone_data = new mstudiobone_t[bone_count];
		for (unsigned long i = 0; i < bone_count; i++) {
			mdl.seek(bone_offset + (i * 0xD8), seekType::set);
			bone_str_offest = mdl.readlong();
			if (bone_str_offest < mdl.size()) {
				bone_data[i].parent = mdl.readlong();
				mdl.seek(bone_str_offest - 8, seekType::cur);
				bone_data[i].name = mdl.readstring(-1, 0, 0, 0);
				mdl.seek(bone_offset + (i * 0xD8) + 0x20, seekType::set);
				}
			bone_data[i].flags = mdl.readlong();
			bone_data[i].bonecontroller[0] = mdl.readlong();
			bone_data[i].bonecontroller[1] = mdl.readlong();
			bone_data[i].bonecontroller[2] = mdl.readlong();
			bone_data[i].bonecontroller[3] = mdl.readlong();
			bone_data[i].bonecontroller[4] = mdl.readlong();
			bone_data[i].bonecontroller[5] = mdl.readlong();
			bone_data[i].value = p3(mdl.readfloat(), mdl.readfloat(), mdl.readfloat());
			bone_data[i].scale = p3(mdl.readfloat(), mdl.readfloat(), mdl.readfloat());
			}
		}

	if (bone_data != NULL) {delete[] bone_data;}

	mdl.close();
	*/
	return true;
	}

