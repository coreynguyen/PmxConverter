#ifndef XNALARA_MESH_H
#define XNALARA_MESH_H

// credit johnzero7 for xps spec, https://github.com/johnzero7


#include "helper.h"
#include "read_binary.h"

struct xnalara_bone {
	std::string name;
	signed long parent;
	p3 position;
	};

struct xnalara_texture {
	std::string filename;
	unsigned long layerIndex;
	};

struct xnalara_vertex {
	p3 position;
	p3 normal;
	color colour;
	p2* texture;
	unsigned short boneid[4];
	float weight[4];
	};

struct xnalara_mesh {
	std::string name;
	unsigned long uvLayerCount;
	unsigned long textureCount;
	xnalara_texture* textures;
	unsigned long vertexCount;
	xnalara_vertex* vertices;
	unsigned long faceCount;
	unsigned long* faces;
	};

enum xps_render_group_highlights {xps_hno, xps_hyes, xps_intensity};
enum xps_render_group_shading {xps_vertex, xps_sno, xps_syes, xps_syes_n_sno};
enum xps_render_group_maps {xps_nomap, xps_diffuse, xps_normal, xps_light, xps_specular, xps_emission, xps_mask, xps_env, xps_bump1, xps_bump2};

struct xps_render_group {
	unsigned char id;
	unsigned char count;
	xps_render_group_maps texture[7];
	xps_render_group_shading shading;
	bool alpha;
	bool poseable;
	bool bump1;
	bool bump2;
	xps_render_group_highlights highlights;
	};

struct xps_render_groups {
	/*
	Information based on dudes chart here;
		https://www.deviantart.com/junkymana/art/XNALara-XPS-Render-Groups-543000260
	*/
	unsigned char count;
	xps_render_group renderGroup[41];
	xps_render_groups ();
	};


std::string removeRenderGroupFromMatName (std::string matName);


class xpsmesh {
private:
	unsigned long magic_number;	//32323232
	unsigned short ver_major;
	unsigned short ver_minor;
	std::string XNAaraL;
	unsigned long settingsLen;
	unsigned long boneCount;
	unsigned long meshCount;
public:
	std::string compNetworkName;
	std::string compUserName;
	std::string fullFilename;
	xnalara_bone* bones;
	xnalara_mesh* meshes;
	xpsmesh ();
	void free();
	void guessBoneInsertion (memory &xpsfile);
	void skipTheCrap (memory &xpsfile);
	bool readAsciiFile (std::string filename);
	bool readfile (std::string filename);
	unsigned long numBones ();
	unsigned long numMeshes ();
	};


#endif // XNALARA_MESH_H
