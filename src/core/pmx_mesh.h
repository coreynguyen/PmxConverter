#ifndef PMX_MESH_H
#define PMX_MESH_H

#include <fstream>
#include <iostream>
#include <cmath>
#include <cmath>
//#include "OBJ_Loader.h"
#include "helper.h"
#include "xnalara_mesh.h"
#include "read_binary.h"
#include "fmtYOBJ.h"
#include "helper.h"
#include "m3ds_file.h"
#include "sge_file.h"
#include "mmd_bone_names.h"

using std::string;

using std::endl;

enum strEncoding {UTF8, UTF16};
enum spheremapFlag {invalid, multiply, addition, subtexture};
enum toonMapMethod {notshared, shared};
enum morphTypeID {group, vertex, bone, texcoord0, texcoord1, texcoord2, texcoord3, texcoord4, material, flip, impulse};
enum morphGroupID {morph_system, morph_eyebrows, morph_eyes, morph_mouth, morph_other};
enum morphMaterialMethod {multiply_smap, add_smap};
enum frametype {frame_bone, frame_morph};
enum rbodyShapes {rb_sphere, rb_box, rb_capsule};
enum jointTypes {sixDegFreedom1, sixDegFreedom2, p2p, coneTwist, slider, hinge};

extern mmdbones mmd_bn;

std::string readPmxString (memory &pmx, strEncoding encoding);
void writePmxString (memory &pmx, strEncoding &encoding, std::string str);
unsigned long getPmxStringSize (strEncoding &encoding, std::string str);
unsigned long readIndex (memory &pmx, unsigned int &type);
unsigned long readVertexIndex (memory &pmx, unsigned int &type);
void writeIndex (memory &pmx, unsigned int &type, unsigned long val);

struct pmx_lang_str {
	std::string eng;	// upper-cased for case-insensitive lookup
	std::string jpn;
	};
// User options. Persisted to settings.ini (UTF-8, key=value) next to the exe.
// The bone-name table lives in lang.ini (Japanese<TAB>English per line).
struct settings {
	unsigned long langFileCount;
	pmx_lang_str* langArray;
	std::string iniFileLocation;
	std::string lastOpenedFile;
	std::string langFileLocation;
	std::string pmxEditorLocation;
	std::string fpath;
	std::string texture_save_path;
	std::string pathSearchTableLocation;
	std::string output_dir;		// empty = next to input
	float mesh_scale;
	int theme;			// 0 = follow system, 1 = light, 2 = dark
	bool replace_bone_names;
	bool remove_unused_bones;
	bool reduce_vertex_weights;
	bool hide_hidden_meshes;
	bool weld_vertices;
	bool merge_inputs;
	bool launch_pmxeditor_after_conv;
	bool flipUV;
	bool repair_filepaths;
	bool copy_texs_to_path;
	bool overwrite_output;
	settings ();
	~settings ();
	settings (const settings&) = delete;
	settings& operator= (const settings&) = delete;
	void setParamFromStr (std::string line);
	void checkFileExistsIfNotWrite (std::string &file_path_to_check, std::string &path_verified_at, std::string file_default_path = "", std::string file_default_msg = "");
	std::string resolve (const std::string &p) const;	// relative -> fpath + p
	bool loadLangTable ();
	void clear ();
	void store ();
	void import ();
	};
struct pmx_weight {
	unsigned int type;	// 0 = BDEF1, 1 = BDEF2, 2 = BDEF4, 3 = SDEF, 4 = QDEF
	signed long boneid[4];
	float weight[4];
	float quat[9];
	pmx_weight ();
	};
struct pmx_header_flags {
	strEncoding enumencoding;
	unsigned int uv_count;
	unsigned int vert_size;
	unsigned int tex_size;
	unsigned int mat_size;
	unsigned int bone_size;
	unsigned int morph_size;
	unsigned int rbody_size;
	pmx_header_flags ();
	};
struct pmx_header {
	unsigned long fileid;
	float version;
	unsigned char flagCount;
	pmx_header_flags flags;
	std::string jpn_modelname;
	std::string eng_modelname;
	std::string jpn_disclaimer;
	std::string eng_disclaimer;
	pmx_header ();
	unsigned long sizeOf ();
	bool readHeader (memory &pmx);
	bool writeHeader (memory &pmx);
	};
struct pmx_vertices {
public:
	unsigned long uv_count;
	unsigned long count;
	p3* position;
	p3* normal;
	uv* texcorrd0;
	p4** texcorrd1;
	//unsigned int* wpb; // weight per bone
	pmx_weight* weight;
	float* edgeScale;
	pmx_vertices ();
	void free ();
	bool readVertices (memory &pmx, pmx_header &header);
	bool writeVertices (memory &pmx, pmx_header &header, double mscale = 1.0, bool flipUV = false);
	unsigned long sizeOf (pmx_header &header);
	};
struct pmx_polygons {
	unsigned long count;
	unsigned long* data;
	pmx_polygons ();
	bool readFaces (memory &pmx, pmx_header &header);
	bool writeFaces (memory &pmx, pmx_header &header);
	unsigned long sizeOf (pmx_header &header);
	void free ();
	};
struct pmx_textures {
	unsigned long count;
	std::string* data;
	pmx_textures ();
	signed long getIndex (std::string tex_name);
	bool readTextures (memory &pmx, pmx_header &header);
	bool writeTextures (memory &pmx, pmx_header &header);
	unsigned long sizeOf (pmx_header &header);
	void free ();
	};
struct pmx_material_flags {
	bool enable2Sides;
	bool enableCastShadow;
	bool enableShadowMap;
	bool enableGroundShadow;
	bool enableEdges;
	bool reserved0;
	bool reserved1;
	bool reserved02;
	pmx_material_flags ();
	bool readMaterialFlags (unsigned char value);
	};
struct pmx_material_info {
	std::string eng_name;
	std::string jpn_name;
	color diffuse;
	color specular;
	float power;
	color ambient;
	pmx_material_flags render_flags;
	color edgeColour;
	float edgeThickness;
	signed long diffusemap_index;
	signed long spheremap_index;
	spheremapFlag spheremap_type;
	toonMapMethod toonmap_type;
	signed long toonmap_index;
	std::string comment;
	unsigned long numFaces;
	pmx_material_info ();
	bool readMaterialInfo (memory &pmx, pmx_header &header);
	};
struct pmx_materials {
	unsigned long count;
	pmx_material_info* data;
	pmx_materials ();
	bool readMaterials (memory &pmx, pmx_header &header);
	bool writeMaterials (memory &pmx, pmx_header &header);
	unsigned long sizeOf (pmx_header &header);
	void free ();
	};
struct pmx_skeleton_flags {
	bool hasConnection;
	bool isRotatable;
	bool isMovable;
	bool isVisible;
	bool isEnabled;
	bool isIK;
	bool reserved0;
	bool addLocalDeform;
	bool addRotationLink;
	bool addMoveLink;
	bool fixedAxis;
	bool localAxis;
	bool physicalTransform;
	bool parentTransform;
	bool reserved1;
	bool reserved2;
	pmx_skeleton_flags ();
	void readSkeletonFlags (unsigned short value);
	};
struct pmx_skeleton_ik {
	signed long index;
	unsigned char ik_enable_limits;
	p3 ik_lower_limit;
	p3 ik_upper_limit;
	pmx_skeleton_ik ();
	};
struct pmx_skeleton_data {
	std::string jpn_name;
	std::string eng_name;
	p3 position;
	signed long parent;
	unsigned long layer;
	pmx_skeleton_flags flags;
	signed long boneDestIndex;
	p3 boneDestPos;
	signed long linkIndex;
	float linkWeight;
	p3 fixedAxis;
	p3 localAxisLower;
	p3 localAxisUpper;
	signed long parentTransformIndex;
	signed long ik_target;
	unsigned long ik_loop;
	float ik_angle_unit;
	unsigned long ik_bone_count;
	pmx_skeleton_ik* ik_bone;
	pmx_skeleton_data ();
	void free ();
	bool readBones (memory &pmx, pmx_header &header);
	};
struct pmx_skeleton {
	unsigned long count;
	pmx_skeleton_data* data;
	pmx_skeleton ();
	void getChildren (signed long boneIndex, signed long* &result, unsigned long &resultCount);
	void resize (unsigned long newCount);
	bool readSkeleton (memory &pmx, pmx_header &header);
	bool writeSkeleton (memory &pmx, pmx_header &header, double mscale = 1.0);
	unsigned long sizeOf (pmx_header &header);
	void free ();
	};
struct pmx_morph_group {
	signed long index;
	float weight;
	};
struct pmx_morph_verts {
	signed long index;
	p3 position;
	};
struct pmx_morph_bone {
	signed long index;
	p3 position;
	p4 rotation;
	};
struct pmx_morph_texcoord {
	signed long index;
	p4 texcoord;
	};
struct pmx_morph_material {
	signed long index;
	morphMaterialMethod method;
	color diffuse;
	color specular;
	float power;
	color ambient;
	color edgeColour;
	float edgeSize;
	color diffuseMap_Tint;
	color sphereMap_Tint;
	color toonMap_Tint;
	};
struct pmx_morph_flip {
	signed long index;
	float weight;
	};
struct pmx_morph_impulse {
	signed long index;
	unsigned char flag;
	p3 position;
	p3 rotation;
	};
struct pmx_morph_entry {
	std::string jpn_name;
	std::string eng_name;
	morphGroupID group;
	morphTypeID type;
	unsigned long count;
	signed long list_index;
	signed long array_index;
	pmx_morph_entry ();
	};
struct pmx_morph {
	unsigned long count;
	unsigned long counts[11];
	pmx_morph_entry* entries;
	pmx_morph_group** group;
	pmx_morph_verts** verts;
	pmx_morph_bone** bones;
	pmx_morph_texcoord** texcoord0s;
	pmx_morph_texcoord** texcoord1s;
	pmx_morph_texcoord** texcoord2s;
	pmx_morph_texcoord** texcoord3s;
	pmx_morph_texcoord** texcoord4s;
	pmx_morph_material** materials;
	pmx_morph_flip** flips;
	pmx_morph_impulse** impulses;
	pmx_morph ();
	void free ();
	void skipMorphBlock (memory &pmx, pmx_header &header, unsigned long numOf, morphTypeID type);
	bool readMorphs (memory &pmx, pmx_header &header);
	bool writeMorphs (memory &pmx, pmx_header &header, double mscale = 1.0);
	unsigned long sizeOf (pmx_header &header);
	};
struct pmx_frame_node {
	frametype type;
	signed long index;
	};
struct pmx_frame_data {
	std::string jpn_name;
	std::string eng_name;
	frametype type;
	unsigned long numOfNodes;
	pmx_frame_node* nodes;
	pmx_frame_data ();
	};
struct pmx_frames {
	unsigned long count;
	pmx_frame_data* data;
	pmx_frames ();
	bool readFrames (memory &pmx, pmx_header &header);
	bool writeFrames (memory &pmx, pmx_header &header);
	unsigned long sizeOf (pmx_header &header);
	void free ();
	};
struct pmx_rbodies_data {
	std::string jpn_name;
	std::string eng_name;
	long signed parent;
	unsigned char group_index;
	unsigned short group_mask;
	rbodyShapes shape;
	p3 dimensions;
	p3 position;
	p3 rotation;
	float mass;
	float linear_dampening;
	float angular_dampening;
	float recoil;
	float friction;
	unsigned char body_behavior;
	pmx_rbodies_data ();
	};
struct pmx_rbodies {
	unsigned long count;
	pmx_rbodies_data* data;
	pmx_rbodies ();
	bool readRBodies (memory &pmx, pmx_header &header);
	bool writeRBodies (memory &pmx, pmx_header &header, double mscale = 1.0);
	unsigned long sizeOf (pmx_header &header);
	void free ();
	};
struct pmx_rbodies_sixDegFreedom1 {
	signed long parent;
	signed long child;
	p3 position;
	p3 rotation;
	p3 move_loLimit;
	p3 move_upLimit;
	p3 rotate_loLimit;
	p3 rotate_upLimit;
	p3 move_dampening;
	p3 rotate_dampening;
	pmx_rbodies_sixDegFreedom1 ();
	};
struct pmx_joints_data {
	std::string jpn_name;
	std::string eng_name;
	jointTypes type;
	pmx_rbodies_sixDegFreedom1 joint_6DOF1;
	pmx_joints_data ();
	};
struct pmx_joints {
	unsigned long count;
	pmx_joints_data* data;
	pmx_joints ();
	bool readJoints (memory &pmx, pmx_header &header);
	bool writeJoints (memory &pmx, pmx_header &header, double mscale = 1.0);
	unsigned long sizeOf (pmx_header &header);
	void free ();
	};

std::string replaceFromStringFromList (std::string str,  unsigned long langFileCount, pmx_lang_str* &langArray);

class pmxmesh {
public:
	pmxmesh () {}
	~pmxmesh () { free(); }
	pmxmesh (const pmxmesh&) = delete;
	pmxmesh& operator= (const pmxmesh&) = delete;
	std::string sourcePath () { return pmx.getFilepath(); }
private:
	memory pmx;
	friend struct pmx_merger;
	pmx_header header;
	pmx_vertices vertices;
	pmx_polygons faces;
	pmx_textures textures;
	pmx_materials materials;
	pmx_skeleton skeleton;
	pmx_morph morphs;
	pmx_frames frames;
	pmx_rbodies rigidBodies;
	pmx_joints joints;
	void setBoneEndPoints ();
	void sortWeights (pmx_weight &arr);
	void balanceWeights ();
	void packWeights (float dropBelow);
	void removeUnusedBones ();
	void ensureDisplayFrames ();
	void rebaseTextures (const std::string &newDir);
	void validateForWrite ();
	void chooseIndexSizes ();
public:
	void copy_textures (std::string dest);
	void repair_paths (settings &user);
	void free ();
	void cullInvalidFaces ();
	void weldVertices (float thres = 0.001);
	void optimizeFile (settings &user);
	void constructIKs ();
	bool merge (pmxmesh &pmx_new);
	bool importSgeMesh (std::string filename);
	bool import3dsMesh (std::string filename);
	bool importWaveFrontObj (std::string filename);
	bool importWaveFrontMesh (std::string filename, bool flipUV = true);
	bool importXnalaraAscii (std::string filename, bool hide_hidden_meshes = false);
	bool importXnalaraMesh (std::string filename, bool hide_hidden_meshes = false);
	bool importSourceModelData (std::string filename);
	bool importYokesModel (fmtYOBJ &yobj, double mscale = 1.0);
	bool readPMXfile (std::string filename);
	bool writePMXfile (settings &user, std::string filename);
	bool importToPmxfile (settings &user, std::string filename);
	// stats for the front end
	unsigned long vertexCount () const { return vertices.count; }
	unsigned long faceCount () const { return faces.count / 3; }
	unsigned long boneCount () const { return skeleton.count; }
	unsigned long materialCount () const { return materials.count; }
	unsigned long morphCount () const { return morphs.count; }
	};


#endif // PMX_MESH_H
