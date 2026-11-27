#ifndef QUAKE_MDL_H
#define QUAKE_MDL_H

/*
Structures from REDxEYE
https://github.com/REDxEYE/io_mesh_SourceMDL/blob/rewrite/MDL_DATA.py

*/

enum stripGroup {IS_FLEXED, IS_HWSKINNED, IS_DELTA_FLEXED, SUPPRESS_HW_MORPH};

struct valve_vertex_data_vertex {
	float weight[4];
	char bone[4];
	unsigned char numbones;
	p3 position;
	p3 normal;
	p2 texcoord;
	};


// apply sequentially to lod sorted vertex and tangent pools to re-establish mesh order
struct vertexFileFixup_t {
	unsigned long flod;			// used to skip culled root lod
	unsigned long fsourceVertexID;		// absolute index from start of vertex/tangent blocks
	unsigned long fnumVertexes;
	};

struct valve_vertex_data {
	unsigned long filetype;
	unsigned long version;	// 4
	unsigned long checksum;
	unsigned long num_LODs; // 1 - 8
	unsigned long num_vertices[8];
	unsigned long num_fixes; // ??
	unsigned long addr_fixes;
	unsigned long addr_vertices;
	unsigned long addr_tangents;
	vertexFileFixup_t fixeups;
	valve_vertex_data_vertex* vertices;
	};


struct StripHeader_t {
	unsigned long numIndices;
	unsigned long indexOffset;
	unsigned long numVerts;
	unsigned long vertOffset;
	unsigned short numBones;
	unsigned char flags;
	unsigned long numBoneStateChanges;
	unsigned long boneStateChangeOffset;
	void read (memory &f) {
		numIndices = f.readlong();
		indexOffset = f.readlong();
		numVerts = f.readlong();
		vertOffset = f.readlong();
		numBones = f.readshort();
		flags = f.readbyte();
		numBoneStateChanges = f.readlong();
		boneStateChangeOffset = f.readlong();
		}
	};

struct Vertex_t {
	unsigned char boneWeightIndex[3];
	unsigned char numBones;
	unsigned short origMeshVertID;
	signed char boneID[3];
	void read (memory &f) {
		boneWeightIndex[0] = f.readbyte();
		boneWeightIndex[1] = f.readbyte();
		boneWeightIndex[2] = f.readbyte();
		numBones = f.readbyte();
		origMeshVertID = f.readshort();
		boneID[0] = f.readbyte();
		boneID[1] = f.readbyte();
		boneID[2] = f.readbyte();
		}
	};

struct StripGroupHeader_t {
	unsigned long numVerts;
	unsigned long vertOffset;
	unsigned long numIndices;
	unsigned long indexOffset;
	unsigned long numStrips;
	unsigned long stripOffset;
	unsigned char flags;
	Vertex_t* vertices;
	unsigned short* indices;
	StripHeader_t* stripHeader;
	void read (memory &f) {
		numVerts = f.readlong();
		vertOffset = f.readlong();
		numIndices = f.readlong();
		indexOffset = f.readlong();
		numStrips = f.readlong();
		stripOffset = f.readlong();
		flags = f.readbyte();
		unsigned long pos = f.tell();
		if (numVerts > 0 && vertOffset > 0) {
			vertOffset += pos;
			f.seek(vertOffset, seekType::set);
			vertices = new Vertex_t[numVerts];
			for (unsigned long i = 0; i < numVerts; i++) {
				vertices[i].read(f);
				}
			}
		if (numIndices > 0 && indexOffset > 0) {
			indexOffset += pos;
			f.seek(indexOffset, seekType::set);
			indices = new unsigned short[numIndices];
			for (unsigned long i = 0; i < numIndices; i++) {
				indices[i] = f.readshort();
				}
			}
		if (numStrips > 0 && stripOffset > 0) {
			stripOffset += pos;
			stripHeader = new StripHeader_t[numStrips];
			for (unsigned long i = 0; i < numStrips; i++) {
				f.seek(stripOffset + (i * 27), seekType::set);
				stripHeader[i].read(f);
				}
			}
		}
	};

struct MeshHeader_t {
	unsigned long numStripGroups;
	unsigned long stripGroupHeaderOffset;
	unsigned char flags;
	StripGroupHeader_t* groupHeader;
	MeshHeader_t () {
		numStripGroups = 0;
		stripGroupHeaderOffset = 0;
		flags = 0;
		groupHeader = NULL;
		}
	MeshHeader_t () {
		numStripGroups = 0;
		stripGroupHeaderOffset = 0;
		flags = 0;
		if (groupHeader != NULL) {delete[] groupHeader;}
		}
	void read (memory &f) {
		numStripGroups = f.readlong();
		stripGroupHeaderOffset = f.readlong();
		flags = f.readbyte();

		}
	};

struct ModelLODHeader_t {
	unsigned long numMeshes;
	unsigned long meshOffset;
	float switchPoint;
	MeshHeader_t* meshHeader;
	ModelLODHeader_t () {
		numMeshes = 0;
		meshOffset = 0;
		switchPoint = 0.0;
		meshHeader = NULL;
		}
	~ModelLODHeader_t () {
		numMeshes = 0;
		meshOffset = 0;
		switchPoint = 0.0;
		if (meshHeader != NULL) {delete[] meshHeader;}
		}
	void read (memory &f) {
		numMeshes = f.readlong();
		meshOffset = f.readlong();
		switchPoint = f.readfloat();
		if (numMeshes > 0 && meshOffset > 0) {
			meshOffset += f.tell();
			meshHeader = new MeshHeader_t[numMeshes];
			for (unsigned long i = 0; i < 0; i++) {
				f.seek(meshOffset + (i * 12), seekType::set);
				meshHeader[i].read(f);
				}
			}
		}
	};

struct ModelHeader_t {
	unsigned long numLODs;
	unsigned long lodOffset;
	ModelLODHeader_t* lodHeader;
	ModelHeader_t () {
		numLODs = 0;
		lodOffset = 0;
		lodHeader = NULL;
		}
	~ModelHeader_t () {
		numLODs = 0;
		lodOffset = 0;
		if (lodHeader != NULL) {delete[] lodHeader;}
		}
	void read (memory &f) {
		numLODs = f.readlong();
		lodOffset = f.readlong();
		if (numLODs > 0 && lodOffset > 0) {
			lodOffset += f.tell();
			lodHeader = new ModelLODHeader_t[numLODs];
			for (unsigned long i = 0; i < 0; i++) {
				f.seek(lodOffset + (i * 8), seekType::set);
				lodHeader[i].read(f);
				}
			}
		}
	};

struct BodyPartHeader_t {
	unsigned long numModels;
	unsigned long modelOffset;
	ModelHeader_t* modelHeader;
	BodyPartHeader_t () {
		numModels = 0;
		modelOffset = 0;
		modelHeader = NULL;
		}
	~BodyPartHeader_t () {
		numModels = 0;
		modelOffset = 0;
		if (modelHeader != NULL) {delete[] modelHeader;}
		}
	void read (memory &f) {
		numModels = f.readlong();
		modelOffset = f.readlong();
		if (numModels > 0 && modelOffset > 0) {
			modelOffset += f.tell()
			modelHeader = new ModelHeader_t[numModels];
			for (unsigned long i = 0; i < 0; i++) {
				f.seek(modelOffset + (i * 8), seekType::set);
				modelHeader[i].read(f);
				}
			}
		}
	};


struct valve_triangle_extension {
	unsigned long version;
	unsigned long vertCacheSize;
	unsigned short maxBonesPerStrip;
	unsigned short maxBonesPerTri;
	unsigned long maxBonesPerVert;
	unsigned long checkSum;
	unsigned long numLODs;
	unsigned long materialReplacementListOffset;
	unsigned long numBodyParts;
	unsigned long bodyPartOffset;
	BodyPartHeader_t bodyParts[8];
	void read (memory& f) {
		version = f.readlong();
		vertCacheSize = f.readlong();
		maxBonesPerStrip = f.readshort();
		maxBonesPerTri = f.readshort();
		maxBonesPerVert = f.readlong();
		checkSum = f.readlong();
		numLODs = f.readlong();
		materialReplacementListOffset = f.readlong();
		numBodyParts = f.readlong();
		bodyPartOffset = f.readlong();
		BodyPartHeader_t* bodyParts;
		if (numBodyParts > 0) {
			bodyParts = new BodyPartHeader_t[numBodyParts];
			for (unsigned long i = 0; i < 0; i++) {
				f.seek(bodyPartOffset + (i * 8), seekType::set);
				bodyParts[i].read(f);
				}
			}
		}
	};

struct mstudiobonecontroller_t {
	unsigned long bone;	// -1 == 0
	unsigned long type;	// X, Y, Z, XR, YR, ZR, M
	float start;
	float end;
	unsigned long rest;	// byte index value at rest
	unsigned long inputfield;	// 0-3 user set controller, 4 mouth
	unsigned long unused[8];
	};

struct mstudiobone_t {
	unsigned long sznameindex;
	std::string pszName;
	unsigned long parent;
	unsigned long bonecontroller[6];
	p3 pos;
	p4 quat;
	p3 rot;
	p3 posscale;
	p3 rotscale;
	Mat4x4 poseToBone;
	p4 qAlignment;
	unsigned long flags;
	unsigned long proctype;
	unsigned long procindex;		// procedural rule
	unsigned long physicsbone;	// index into physically simulated bone
	inline void *pProcedure( ) const { if (procindex == 0) return NULL; else return  (void *)(((byte *)this) + procindex); };
	unsigned long surfacepropidx;	// index into string tablefor property name
	inline char * const pszSurfaceProp( void ) const { return ((char *)this) + surfacepropidx; }
	unsigned long contents;		// See BSPFlags.h for the contents flags
	unsigned long unused[8];		// remove as appropriate
	};

struct mstudiohitboxset_t {
	unsigned long sznameindex;
	std::string pszName;
	unsigned long numhitboxes;
	unsigned long hitboxindex;
	};

struct mstudiotexture_t {
	unsigned long sznameindex;
	std::string pszName;
	unsigned long flags;
	unsigned long used;
	unsigned long unused1;
	unsigned long unused[10];
	};

struct mstudiobodyparts_t {
	unsigned long sznameindex;
	std::string pszName;
	unsigned long nummodels;
	unsigned long base;
	unsigned long modelindex;
	};

struct mstudioattachment_t {
	unsigned long sznameindex;
	std::string pszName;
	unsigned long flags;
	unsigned long localbone;
	unsigned long local;
	unsigned long unused[8];
	};

struct mstudioflexdesc_t {
	unsigned long szFACSindex;
	};

struct mstudioflexcontroller_t {
	unsigned long sztypeindex;
	std::string pszType;
	unsigned long sznameindex;
	std::string pszName;
	float min;
	float max;
	};

struct mstudioflexop_t {
	unsigned long op;
	unsigned long index;
	unsigned long value;
	};

struct mstudioflexrule_t {
	unsigned long flex;
	unsigned long numops;
	unsigned long opindex;
	mstudioflexop_t* iFlexOp;
	};

struct studiohdr_t {
	unsigned long id;
	unsigned long version;
	unsigned long checksum;
	std::string name;
	unsigned long dataLength;
	p3 eyeposition;
	p3 illumposition;
	p3 hull_min;
	p3 hull_max;
	p3 view_bbmin;
	p3 view_bbmax;
	unsigned long flags;

	// mstudiobone_t
	unsigned long bone_count;
	unsigned long bone_offset;
	mstudiobone_t* bone;

	// mstudiobonecontroller_t
	unsigned long bonecontroller_count;
	unsigned long bonecontroller_offset;
	mstudiobonecontroller_t* bonecontroller;

	// mstudiohitboxset_t
	unsigned long hitbox_count;
	unsigned long hitbox_offset;
	mstudiohitboxset_t* hitbox;

	// mstudioanimdesc_t
	unsigned long localanim_count;
	unsigned long localanim_offset;

	// mstudioseqdesc_t
	unsigned long localseq_count;
	unsigned long localseq_offset;

	unsigned long activitylistversion; // ??
	unsigned long eventsindexed;	// ??

	// VMT texture filenames
	// mstudiotexture_t
	unsigned long texture_count;
	unsigned long texture_offset;
	mstudiotexture_t* texture;

	unsigned long texturedir_count;
	unsigned long texturedir_offset;

	// Each skin-family assigns a texture-id to a skin location
	unsigned long skinreference_count;
	unsigned long skinrfamily_count;
	unsigned long skinreference_index;

	// mstudiobodyparts_t
	unsigned long bodypart_count;
	unsigned long bodypart_offset;
	mstudiobodyparts_t* bodypart;
        // Local attachment points
	// mstudioattachment_t
	unsigned long attachment_count;
	unsigned long attachment_offset;
	mstudioattachment_t* attachment;

	// Node values appear to be single bytes, while their names are null-terminated strings.
	unsigned long localnode_count;
	unsigned long localnode_index;
	unsigned long localnode_name_index;

	// mstudioflexdesc_t
	unsigned long flexdesc_count;
	unsigned long flexdesc_index;
	mstudioflexdesc_t* flexdesc;

	// mstudioflexcontroller_t
	unsigned long flexcontroller_count;
	unsigned long flexcontroller_index;
	mstudioflexcontroller_t* flexcontroller

	// mstudioflexrule_t
	unsigned long flexrules_count;
	unsigned long flexrules_index;
	mstudioflexrule_t* flexrules;

	// IK probably referse to inverse kinematics
	// mstudioikchain_t
	unsigned long ikchain_count;
	unsigned long ikchain_index;

	// Information about any "mouth" on the model for speech animation
	// More than one sounds pretty creepy.
	// mstudiomouth_t
	unsigned long mouths_count;
	unsigned long mouths_index;

	// mstudioposeparamdesc_t
	unsigned long localposeparam_count;
	unsigned long localposeparam_index;

	/*
	 * For anyone trying to follow along, as of this writing,
	 * the next "surfaceprop_index" value is at position 0x0134 (308)
	 * from the start of the file.
	 */

	// Surface property value (single null-terminated string)
	unsigned long surfaceprop_index;

	// Unusual: In this one index comes first, then count.
	// Key-value data is a series of strings. If you can't find
	// what you're interested in, check the associated PHY file as well.
	unsigned long keyvalue_index;
	unsigned long keyvalue_count;

	// More inverse-kinematics
	// mstudioiklock_t
	unsigned long iklock_count;
	unsigned long iklock_index;


	float mass; 		// Mass of object (4-bytes)
	unsigned long contents;	// ??

	// Other models can be referenced for re-used sequences and animations
	// (See also: The $includemodel QC option.)
	// mstudiomodelgroup_t
	unsigned long includemodel_count;
	unsigned long includemodel_index;

	unsigned long virtualModel;	// Placeholder for mutable-void*

	// mstudioanimblock_t
	unsigned long animblocks_name_index;
	unsigned long animblocks_count;
	unsigned long animblocks_index;

	unsigned long animblockModel; // Placeholder for mutable-void*

	// Points to a series of bytes?
	unsigned long bonetablename_index;

	unsigned long vertex_base;	// Placeholder for void*
	unsigned long offset_base;	// Placeholder for void*

	// Used with $constantdirectionallight from the QC
	// Model should have flag #13 set if enabled
	unsigned char directionaldotproduct;

	unsigned char rootLod;	// Preferred rather than clamped

	// 0 means any allowed, N means Lod 0 -> (N-1)
	unsigned char numAllowedRootLods;

	unsigned char unused; // ??
	unsigned long unused; // ??

	// mstudioflexcontrollerui_t
	unsigned long flexcontrollerui_count;
	unsigned long flexcontrollerui_index;

	/**
	 * Offset for additional header information.
	 * May be zero if not present, or also 408 if it immediately
	 * follows this studiohdr_t
	 */
	// studiohdr2_t
	unsigned long studiohdr2index;

	unsigned long unused; // ??

	void read (memory &f) {
		id = f.readline();
		if (id == 0x54534449) {
			version = f.readline();
			checksum = f.readline();
			name = f.readstring(64, 0, 0, 0);
			dataLength = f.readline();
			eyeposition = p3(f.readfloat(), f.readfloat(), f.readfloat());
			illumposition = p3(f.readfloat(), f.readfloat(), f.readfloat());
			hull_min = p3(f.readfloat(), f.readfloat(), f.readfloat());
			hull_max = p3(f.readfloat(), f.readfloat(), f.readfloat());
			view_bbmin = p3(f.readfloat(), f.readfloat(), f.readfloat());
			view_bbmax = p3(f.readfloat(), f.readfloat(), f.readfloat());
			flags = f.readline();

			// mstudiobone_t
			unsigned long bone_count;
			unsigned long bone_offset;
			mstudiobone_t* bones;

			// mstudiobonecontroller_t
			unsigned long bonecontroller_count;
			unsigned long bonecontroller_offset;

			// mstudiohitboxset_t
			unsigned long hitbox_count;
			unsigned long hitbox_offset;

			// mstudioanimdesc_t
			unsigned long localanim_count;
			unsigned long localanim_offset;

			// mstudioseqdesc_t
			unsigned long localseq_count;
			unsigned long localseq_offset;

			unsigned long activitylistversion; // ??
			unsigned long eventsindexed;	// ??

			// VMT texture filenames
			// mstudiotexture_t
			unsigned long texture_count;
			unsigned long texture_offset;

			// This offset points to a series of ints.
				// Each int value, in turn, is an offset relative to the start of this header/the-file,
				// At which there is a null-terminated string.
			unsigned long texturedir_count;
			unsigned long texturedir_offset;

			// Each skin-family assigns a texture-id to a skin location
			unsigned long skinreference_count;
			unsigned long skinrfamily_count;
			unsigned long skinreference_index;

			// mstudiobodyparts_t
			unsigned long bodypart_count;
			unsigned long bodypart_offset;

				// Local attachment points
			// mstudioattachment_t
			unsigned long attachment_count;
			unsigned long attachment_offset;

			// Node values appear to be single bytes, while their names are null-terminated strings.
			unsigned long localnode_count;
			unsigned long localnode_index;
			unsigned long localnode_name_index;

			// mstudioflexdesc_t
			unsigned long flexdesc_count;
			unsigned long flexdesc_index;

			// mstudioflexcontroller_t
			unsigned long flexcontroller_count;
			unsigned long flexcontroller_index;

			// mstudioflexrule_t
			unsigned long flexrules_count;
			unsigned long flexrules_index;

			// IK probably referse to inverse kinematics
			// mstudioikchain_t
			unsigned long ikchain_count;
			unsigned long ikchain_index;

			// Information about any "mouth" on the model for speech animation
			// More than one sounds pretty creepy.
			// mstudiomouth_t
			unsigned long mouths_count;
			unsigned long mouths_index;

			// mstudioposeparamdesc_t
			unsigned long localposeparam_count;
			unsigned long localposeparam_index;

			/*
			 * For anyone trying to follow along, as of this writing,
			 * the next "surfaceprop_index" value is at position 0x0134 (308)
			 * from the start of the file.
			 */

			// Surface property value (single null-terminated string)
			unsigned long surfaceprop_index;

			// Unusual: In this one index comes first, then count.
			// Key-value data is a series of strings. If you can't find
			// what you're interested in, check the associated PHY file as well.
			unsigned long keyvalue_index;
			unsigned long keyvalue_count;

			// More inverse-kinematics
			// mstudioiklock_t
			unsigned long iklock_count;
			unsigned long iklock_index;


			float mass; 		// Mass of object (4-bytes)
			unsigned long contents;	// ??

			// Other models can be referenced for re-used sequences and animations
			// (See also: The $includemodel QC option.)
			// mstudiomodelgroup_t
			unsigned long includemodel_count;
			unsigned long includemodel_index;

			unsigned long virtualModel;	// Placeholder for mutable-void*

			// mstudioanimblock_t
			unsigned long animblocks_name_index;
			unsigned long animblocks_count;
			unsigned long animblocks_index;

			unsigned long animblockModel; // Placeholder for mutable-void*

			// Points to a series of bytes?
			unsigned long bonetablename_index;

			unsigned long vertex_base;	// Placeholder for void*
			unsigned long offset_base;	// Placeholder for void*

			// Used with $constantdirectionallight from the QC
			// Model should have flag #13 set if enabled
			unsigned char directionaldotproduct;

			unsigned char rootLod;	// Preferred rather than clamped

			// 0 means any allowed, N means Lod 0 -> (N-1)
			unsigned char numAllowedRootLods;

			unsigned char unused; // ??
			unsigned long unused; // ??

			// mstudioflexcontrollerui_t
			unsigned long flexcontrollerui_count;
			unsigned long flexcontrollerui_index;

			/**
			 * Offset for additional header information.
			 * May be zero if not present, or also 408 if it immediately
			 * follows this studiohdr_t
			 */
			// studiohdr2_t
			unsigned long studiohdr2index;

			unsigned long unused; // ??









			}

		}
};

class quake_mdl {
	studiohdr_t header;
	valve_vertex_data vvd;
	valve_triangle_extension vtx;
	};

#endif // QUAKE_MDL_H
