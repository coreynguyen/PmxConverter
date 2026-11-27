#include "pmx_mesh.h"
#include "platform.h"
#include <algorithm>
#include <vector>

mmdbones mmd_bn;

std::string readPmxString (memory &pmx, strEncoding encoding) {
	const uint32_t n = (uint32_t)pmx.readlong();
	if (n > pmx.size() - pmx.ftell()) {
		throw pmx_read_error("bad PMX string length " + std::to_string(n) + " at offset " + std::to_string(pmx.ftell()));
		}
	if (encoding == UTF8) {
		std::string s(pmx.data() + pmx.ftell(), n);
		pmx.seek(n, cur);
		return s;
		}
	std::vector<uint16_t> w(n / 2);
	for (uint32_t i = 0; i < n / 2; i++) w[i] = pmx.readshort();
	if (n & 1) pmx.readbyte();
	return plat::utf16_to_utf8(w.data(), w.size());
	}
void writePmxString (memory &pmx, strEncoding &encoding, std::string str) {
	if (encoding == UTF8) {
		pmx.writelong((unsigned long)str.size());
		for (char c : str) pmx.writebyte((unsigned char)c);
		}
	else {
		const std::u16string w = plat::utf8_to_utf16(str);
		pmx.writelong((unsigned long)(w.size() * 2));
		for (char16_t c : w) pmx.writeshort((uint16_t)c);
		}
	}
unsigned long getPmxStringSize (strEncoding &encoding, std::string str) {
	if (encoding == UTF8) return (unsigned long)str.size();
	return (unsigned long)(plat::utf8_to_utf16(str).size() * 2);
	}
// Reject element counts that can't possibly fit in the remaining bytes, so a
// corrupt header can't make us allocate gigabytes before failing.
static void pmx_check_count (memory &pmx, unsigned long count, unsigned long min_size) {
	const unsigned long left = pmx.size() - pmx.ftell();
	if (min_size && count > left / min_size) {
		throw pmx_read_error("corrupt PMX: count " + std::to_string(count) + " at offset " + std::to_string(pmx.ftell()));
		}
	}
unsigned long readIndex (memory &pmx, unsigned int &type) {
	// signed index (bone/texture/material/morph/rigid body): -1 = none.
	// The old code zero-extended, so a 1-byte -1 came back as 255.
	signed long index = 0;
	switch (type) {
		case 1: index = (int8_t)pmx.readbyte(); break;
		case 2: index = (int16_t)pmx.readshort(); break;
		case 4: index = (int32_t)pmx.readlong(); break;
		default: throw pmx_read_error("bad PMX index size " + std::to_string(type));
		}
	return (unsigned long)index;
	}
unsigned long readVertexIndex (memory &pmx, unsigned int &type) {
	switch (type) {
		case 1: return pmx.readbyte();
		case 2: return pmx.readshort();
		case 4: return pmx.readlong();
		}
	throw pmx_read_error("bad PMX vertex index size " + std::to_string(type));
	}
void writeIndex (memory &pmx, unsigned int &type, unsigned long val) {
	switch (type) {
		case 1: pmx.writebyte(val);break;
		case 2: pmx.writeshort(val);break;
		case 4: pmx.writelong(val);break;
		}
	}




pmx_weight::pmx_weight () {
	type = 0;
	boneid[0] = 0;
	boneid[1] = -1;
	boneid[2] = -1;
	boneid[3] = -1;
	weight[0] = 1.0;
	weight[1] = 0.0;
	weight[2] = 0.0;
	weight[3] = 0.0;
	quat[0] = 0.0;
	quat[1] = 0.0;
	quat[2] = 0.0;
	quat[3] = 0.0;
	quat[4] = 0.0;
	quat[5] = 0.0;
	quat[6] = 0.0;
	quat[7] = 0.0;
	quat[8] = 0.0;
	}


pmx_header_flags::pmx_header_flags () {
	enumencoding = UTF8;
	uv_count = 0;
	vert_size = 4;
	tex_size = 4;
	mat_size = 4;
	bone_size = 4;
	morph_size = 4;
	rbody_size = 4;
	}


pmx_header::pmx_header () {
	fileid = 0x20584D50;
	version = 2.0;
	jpn_modelname = "Model";
	eng_modelname = "Model";
	jpn_disclaimer = "";
	eng_disclaimer = "";
	}
unsigned long pmx_header::sizeOf () {
	unsigned long bSize = 25 + flagCount;
	bSize += getPmxStringSize(flags.enumencoding, jpn_modelname);
	bSize += getPmxStringSize(flags.enumencoding, eng_modelname);
	bSize += getPmxStringSize(flags.enumencoding, jpn_disclaimer);
	bSize += getPmxStringSize(flags.enumencoding, eng_disclaimer);
	//pmxlog::dbg() << "HeaderBlock: " << bSize << std::endl;
	return bSize;
	}
bool pmx_header::readHeader (memory &pmx) {
	//unsigned long strCount = 0;
	fileid = pmx.readlong();
	if (fileid != 0x20584D50) {return false;}
	version = pmx.readfloat();
	if (version != 2.0 && version != 2.1) {return false;}
	flagCount = pmx.readbyte();
	unsigned int byte;
	if (flagCount > 0) {
		for (unsigned int i = 0; i < flagCount; i++) {
			byte = pmx.readbyte();
			switch (i) {
				case 0:
					if (byte == 0) {
						flags.enumencoding = UTF16;
						}
					else {
						flags.enumencoding = UTF8;
						}
					break;
				case 1: flags.uv_count = byte; break;
				case 2: flags.vert_size = byte; break;
				case 3: flags.tex_size = byte; break;
				case 4: flags.mat_size = byte; break;
				case 5: flags.bone_size = byte; break;
				case 6: flags.morph_size = byte; break;
				case 7: flags.rbody_size = byte; break;
				}
			}
		}
	jpn_modelname = readPmxString(pmx, flags.enumencoding);
	eng_modelname = readPmxString(pmx, flags.enumencoding);
	jpn_disclaimer = readPmxString(pmx, flags.enumencoding);
	eng_disclaimer = readPmxString(pmx, flags.enumencoding);
	return true;
	}
bool pmx_header::writeHeader (memory &pmx) {
	pmx.writelong(0x20584D50);
	pmx.writefloat(2.0);
	pmx.writebyte(8);
	pmxlog::dbg() << "flags.enumencoding:\t" << flags.enumencoding << std::endl;
	switch (flags.enumencoding) {
		case strEncoding::UTF16: pmx.writebyte(0); break;
		case strEncoding::UTF8: pmx.writebyte(1); break;
		}
	pmx.writebyte(flags.uv_count);
	pmx.writebyte(flags.vert_size);
	pmx.writebyte(flags.tex_size);
	pmx.writebyte(flags.mat_size);
	pmx.writebyte(flags.bone_size);
	pmx.writebyte(flags.morph_size);
	pmx.writebyte(flags.rbody_size);
	writePmxString(pmx, flags.enumencoding, jpn_modelname);
	writePmxString(pmx, flags.enumencoding, eng_modelname);
	writePmxString(pmx, flags.enumencoding, jpn_disclaimer);
	writePmxString(pmx, flags.enumencoding, eng_disclaimer);
	return true;
	}

pmx_vertices::pmx_vertices () {
	count = 0;
	uv_count = 0;
	position = NULL;
	normal = NULL;
	texcorrd0 = NULL;
	texcorrd1 = NULL;
	weight = NULL;
	edgeScale = NULL;
	}
void pmx_vertices::free () {
	if (position != NULL) {delete[] position; position = NULL;}
	if (normal != NULL) {delete[] normal; normal = NULL;}
	if (texcorrd0 != NULL) {delete[] texcorrd0; texcorrd0 = NULL;}
	if (weight != NULL) {delete[] weight; weight = NULL;}
	if (edgeScale != NULL) {delete[] edgeScale; edgeScale = NULL;}
	if (texcorrd1 != NULL) {
		if (uv_count > 0) {
			for (unsigned long i = 0; i < uv_count; i++) {
				delete[] texcorrd1[i];
				texcorrd1[i] = NULL;
				}
			delete[] texcorrd1;
			texcorrd1 = NULL;
			}
		}
	count = 0;
	uv_count = 0;
	}
bool pmx_vertices::readVertices (memory &pmx, pmx_header &header) {
	uv_count = header.flags.uv_count;
	if (pmx.ftell() >= pmx.size()) {return false;}
	count = pmx.readlong();
	pmx_check_count(pmx, count, 33);
	//pmxlog::dbg() << "\tVertex Count: " << count << std::endl;
	if (count > 0) {
		position = new p3[count];
		normal = new p3[count];
		texcorrd0 = new uv[count];
		weight = new pmx_weight[count];
		edgeScale = new float[count];

		if (uv_count > 0) {
			texcorrd1 = new p4*[uv_count];
			for (unsigned long u = 0; u < uv_count; u++) {	// was u = 1: slot 0 left dangling
				texcorrd1[u] = new p4[count];
				}
			}
		for (unsigned long i = 0; i < count; i++) {
			position[i].x = pmx.readfloat();
			position[i].y = pmx.readfloat();
			position[i].z = pmx.readfloat();
			normal[i].x = pmx.readfloat();
			normal[i].y = pmx.readfloat();
			normal[i].z = pmx.readfloat();
			texcorrd0[i].u = pmx.readfloat();
			texcorrd0[i].v = pmx.readfloat();
			if (uv_count > 0) {
				for (unsigned long u = 0; u < uv_count; u++) {
					texcorrd1[u][i].x = pmx.readfloat();
					texcorrd1[u][i].y = pmx.readfloat();
					texcorrd1[u][i].z = pmx.readfloat();
					texcorrd1[u][i].w = pmx.readfloat();
					}
				}
			weight[i].type = pmx.readbyte();
			switch (weight[i].type) {
				case 0:
					weight[i].boneid[0] = readIndex(pmx, header.flags.bone_size);
					edgeScale[i] = pmx.readfloat();
					break;
				case 1:
					weight[i].boneid[0] = readIndex(pmx, header.flags.bone_size);
					weight[i].boneid[1] = readIndex(pmx, header.flags.bone_size);
					weight[i].weight[0] = pmx.readfloat();
					weight[i].weight[1] = 1 - weight[i].weight[0];
					edgeScale[i] = pmx.readfloat();
					break;
				case 2:
				case 4:	// QDEF (PMX 2.1) has the BDEF4 layout
					weight[i].boneid[0] = readIndex(pmx, header.flags.bone_size);
					weight[i].boneid[1] = readIndex(pmx, header.flags.bone_size);
					weight[i].boneid[2] = readIndex(pmx, header.flags.bone_size);
					weight[i].boneid[3] = readIndex(pmx, header.flags.bone_size);
					weight[i].weight[0] = pmx.readfloat();
					weight[i].weight[1] = pmx.readfloat();
					weight[i].weight[2] = pmx.readfloat();
					weight[i].weight[3] = pmx.readfloat();
					edgeScale[i] = pmx.readfloat();
					break;
				case 3:
					weight[i].boneid[0] = readIndex(pmx, header.flags.bone_size);
					weight[i].boneid[1] = readIndex(pmx, header.flags.bone_size);
					weight[i].weight[0] = pmx.readfloat();
					weight[i].weight[1] = 1 - weight[i].weight[0];
					edgeScale[i] = pmx.readfloat();
					weight[i].quat[0] = pmx.readfloat();
					weight[i].quat[1] = pmx.readfloat();
					weight[i].quat[2] = pmx.readfloat();
					weight[i].quat[3] = pmx.readfloat();
					weight[i].quat[4] = pmx.readfloat();
					weight[i].quat[5] = pmx.readfloat();
					weight[i].quat[6] = pmx.readfloat();
					weight[i].quat[7] = pmx.readfloat();
					weight[i].quat[8] = pmx.readfloat();
					break;
				}
			}
		}
	return true;
	}
bool pmx_vertices::writeVertices (memory &pmx, pmx_header &header, double mscale, bool flipUV) {
	pmx.writelong(count);

	pmxlog::dbg() << "writeVertices " << count << std::endl;
	if (count > 0) {
		for (unsigned long i = 0; i < count; i++) {
			pmx.writefloat(position[i].x * mscale);
			pmx.writefloat(position[i].y * mscale);
			pmx.writefloat(position[i].z * mscale);
			pmx.writefloat(normal[i].x);
			pmx.writefloat(normal[i].y);
			pmx.writefloat(normal[i].z);
			pmx.writefloat(texcorrd0[i].u);
			if (!flipUV) {pmx.writefloat(texcorrd0[i].v);} else {pmx.writefloat(1 - texcorrd0[i].v);}
			if (uv_count > 0) {
				for (unsigned long u = 0; u < uv_count; u++) {
					pmx.writefloat(texcorrd1[u][i].x);
					pmx.writefloat(texcorrd1[u][i].y);
					pmx.writefloat(texcorrd1[u][i].z);
					pmx.writefloat(texcorrd1[u][i].w);
					}
				}
			pmx.writebyte(weight[i].type);
			switch (weight[i].type) {
				case 0:
					writeIndex(pmx, header.flags.bone_size, weight[i].boneid[0]);
					pmx.writefloat(edgeScale[i]);
					break;
				case 1:
					writeIndex(pmx, header.flags.bone_size, weight[i].boneid[0]);
					writeIndex(pmx, header.flags.bone_size, weight[i].boneid[1]);
					pmx.writefloat(weight[i].weight[0]);
					pmx.writefloat(edgeScale[i]);
					break;
				case 2:
				case 4:
					writeIndex(pmx, header.flags.bone_size, weight[i].boneid[0]);
					writeIndex(pmx, header.flags.bone_size, weight[i].boneid[1]);
					writeIndex(pmx, header.flags.bone_size, weight[i].boneid[2]);
					writeIndex(pmx, header.flags.bone_size, weight[i].boneid[3]);
					pmx.writefloat(weight[i].weight[0]);
					pmx.writefloat(weight[i].weight[1]);
					pmx.writefloat(weight[i].weight[2]);
					pmx.writefloat(weight[i].weight[3]);
					pmx.writefloat(edgeScale[i]);
					break;
				case 3:
					writeIndex(pmx, header.flags.bone_size, weight[i].boneid[0]);
					writeIndex(pmx, header.flags.bone_size, weight[i].boneid[1]);
					pmx.writefloat(weight[i].weight[0]);
					pmx.writefloat(edgeScale[i]);
					pmx.writefloat(weight[i].quat[0]);
					pmx.writefloat(weight[i].quat[1]);
					pmx.writefloat(weight[i].quat[2]);
					pmx.writefloat(weight[i].quat[3]);
					pmx.writefloat(weight[i].quat[4]);
					pmx.writefloat(weight[i].quat[5]);
					pmx.writefloat(weight[i].quat[6]);
					pmx.writefloat(weight[i].quat[7]);
					pmx.writefloat(weight[i].quat[8]);
					break;
				}
			}
		}
	return true;
	}
unsigned long pmx_vertices::sizeOf (pmx_header &header) {
	unsigned long bSize = 0;

	pmxlog::dbg() << "header.flags.uv_count " << header.flags.uv_count << std::endl;
	pmxlog::dbg() << "vertices count " << count << std::endl;


	bSize += 4 + ((32 + (header.flags.uv_count * 16)) * count);
	if (count > 0) {
		for (unsigned long i = 0; i < count; i++) {
			switch (weight[i].type) {
				case 0: bSize += 5 + header.flags.bone_size; break;
				case 1: bSize += 9 + (header.flags.bone_size * 2); break;
				case 2: case 4: bSize += 21 + (header.flags.bone_size * 4); break;
				case 3: bSize += 45 + (header.flags.bone_size * 2); break;
				}
			}
		}
	//pmxlog::dbg() << "VertexBlock: " << bSize << std::endl;
	return bSize;
	}


pmx_polygons::pmx_polygons () {
	count = 0;
	data = NULL;
	}
bool pmx_polygons::readFaces (memory &pmx, pmx_header &header) {
	count = pmx.readlong();
	pmx_check_count(pmx, count, 1);
	if (count > 0) {
		data = new unsigned long[count];
		for (unsigned long i = 0; i < count; i++) {
			data[i] = readVertexIndex(pmx, header.flags.vert_size);
			}
		}
	return true;
	}
bool pmx_polygons::writeFaces (memory &pmx, pmx_header &header) {
	pmx.writelong(count);
	if (count > 0) {
		for (unsigned long i = 0; i < count; i++) {
			writeIndex(pmx, header.flags.vert_size, data[i]);
			}
		}
	return true;
	}
unsigned long pmx_polygons::sizeOf (pmx_header &header) {
	unsigned long bSize = 4 + (header.flags.vert_size * count);
	//pmxlog::dbg() << "FaceBlock: " << bSize << std::endl;
	return bSize;
	}
void pmx_polygons::free () {
	if (data != NULL) {
		delete[] data;
		data = NULL;
		}
	count = 0;
	}

pmx_textures::pmx_textures () {
	count = 0;
	data = NULL;
	}
signed long pmx_textures::getIndex (std::string tex_name) {
	signed long index = -1;
	if (count > 0 && data != NULL) {
		for (unsigned long i = 0; i < count; i++) {
			if (data[i] == tex_name) {
				index = i;
				break;
				}
			}
		}
	return index;
	}
bool pmx_textures::readTextures (memory &pmx, pmx_header &header) {
	count = pmx.readlong();
	pmx_check_count(pmx, count, 4);
	if (count > 0) {
		data = new std::string[count];
		for (unsigned long i = 0; i < count; i++) {
			data[i] = readPmxString(pmx, header.flags.enumencoding);
			}
		}
	return true;
	}
bool pmx_textures::writeTextures (memory &pmx, pmx_header &header) {
	pmx.writelong(count);
	if (count > 0) {
		for (unsigned long i = 0; i < count; i++) {
			writePmxString(pmx, header.flags.enumencoding, data[i]);
			}
		}
	return true;
	}
unsigned long pmx_textures::sizeOf (pmx_header &header) {
	unsigned long bSize = 4 + (4 * count);
	if (count > 0) {
		for (unsigned long i = 0; i < count; i++) {
			bSize += getPmxStringSize(header.flags.enumencoding, data[i]);
			}
		}
	//pmxlog::dbg() << "TextureBlock: " << bSize << std::endl;
	return bSize;
	}
void pmx_textures::free () {
	if (data != NULL) {
		delete[] data;
		data = NULL;
		}
	count = 0;
	}


pmx_material_flags::pmx_material_flags () {
	enable2Sides = false;
	enableCastShadow = false;
	enableShadowMap = false;
	enableGroundShadow = false;
	enableEdges = false;
	reserved0 = false;
	reserved1 = false;
	reserved02 = false;
	}
bool pmx_material_flags::readMaterialFlags (unsigned char value) {
	enable2Sides = getBit(value, 0);
	enableCastShadow = getBit(value, 1);
	enableShadowMap = getBit(value, 2);
	enableGroundShadow = getBit(value, 3);
	enableEdges = getBit(value, 4);
	reserved0 = getBit(value, 5);
	reserved1 = getBit(value, 6);
	reserved02 = getBit(value, 7);
	return true;
	}

pmx_material_info::pmx_material_info () {
	eng_name = "Mat";
	jpn_name = "Mat";
	diffuse.r = 1.0;
	diffuse.g = 1.0;
	diffuse.b = 1.0;
	diffuse.a = 1.0;
	specular.r = 1.0;
	specular.g = 1.0;
	specular.b = 1.0;
	specular.a = 1.0;
	power = 0.01;
	ambient.r = 1.0;
	ambient.g = 1.0;
	ambient.b = 1.0;
	ambient.a = 1.0;
	edgeColour.r = 1.0;
	edgeColour.g = 1.0;
	edgeColour.b = 1.0;
	edgeColour.a = 1.0;
	edgeThickness = 1.0;
	diffusemap_index = -1;
	spheremap_index = -1;
	spheremap_type = invalid;
	toonmap_type = shared;
	toonmap_index = 0;
	comment = "Comment";
	numFaces = 0;
	}
bool pmx_material_info::readMaterialInfo (memory &pmx, pmx_header &header) {
	jpn_name = readPmxString(pmx, header.flags.enumencoding);
	eng_name = readPmxString(pmx, header.flags.enumencoding);
	diffuse.r = pmx.readfloat();
	diffuse.g = pmx.readfloat();
	diffuse.b = pmx.readfloat();
	diffuse.a = pmx.readfloat();
	specular.r = pmx.readfloat();
	specular.g = pmx.readfloat();
	specular.b = pmx.readfloat();
	power = pmx.readfloat();
	ambient.r = pmx.readfloat();
	ambient.g = pmx.readfloat();
	ambient.b = pmx.readfloat();
	render_flags.readMaterialFlags(pmx.readbyte());
	edgeColour.r = pmx.readfloat();
	edgeColour.g = pmx.readfloat();
	edgeColour.b = pmx.readfloat();
	edgeColour.a = pmx.readfloat();
	edgeThickness = pmx.readfloat();
	diffusemap_index = readIndex(pmx, header.flags.tex_size);
	spheremap_index = readIndex(pmx, header.flags.tex_size);
	spheremap_type = spheremapFlag(pmx.readbyte());
	toonmap_type = toonMapMethod(pmx.readbyte());
	switch (toonmap_type) {
		case toonMapMethod::notshared:
			toonmap_index = readIndex(pmx, header.flags.tex_size);
			break;
		case toonMapMethod::shared:
			toonmap_index = pmx.readbyte();
			break;
		}
	comment = readPmxString(pmx, header.flags.enumencoding);
	numFaces = pmx.readlong();
	return true;
	}


pmx_materials::pmx_materials () {
	count = 0;
	data = NULL;
	}
bool pmx_materials::readMaterials (memory &pmx, pmx_header &header) {
	count = pmx.readlong();
	pmx_check_count(pmx, count, 60);
	if (count > 0) {
		data = new pmx_material_info[count];
		for (unsigned long i = 0; i < count; i++) {
			data[i].readMaterialInfo(pmx, header);
			}
		}
	return true;
	}
bool pmx_materials::writeMaterials (memory &pmx, pmx_header &header) {
	unsigned long total = 0;
	if (count > 0) {
		for (unsigned long i = 0; i < count; i++) {
			if (data[i].numFaces > 0) {
				total++;
				}
			}
		}
	pmx.writelong(total);
	if (total > 0) {
		for (unsigned long i = 0; i < count; i++) {
		//for (unsigned long i = count - 1; i >= 0 && i < count; i--) {
			//pmxlog::dbg() << "Count: " << i << std::endl;
			if (data[i].numFaces > 0) {
				writePmxString(pmx, header.flags.enumencoding, data[i].jpn_name);
				writePmxString(pmx, header.flags.enumencoding, data[i].eng_name);
				pmx.writefloat(data[i].diffuse.r);
				pmx.writefloat(data[i].diffuse.g);
				pmx.writefloat(data[i].diffuse.b);
				pmx.writefloat(data[i].diffuse.a);
				pmx.writefloat(data[i].specular.r);
				pmx.writefloat(data[i].specular.g);
				pmx.writefloat(data[i].specular.b);
				pmx.writefloat(data[i].power);
				pmx.writefloat(data[i].ambient.r);
				pmx.writefloat(data[i].ambient.g);
				pmx.writefloat(data[i].ambient.b);
				pmx.writebyte(
					(data[i].render_flags.enable2Sides * 0x01	) | \
					(data[i].render_flags.enableCastShadow * 0x02) | \
					(data[i].render_flags.enableShadowMap * 0x04) | \
					(data[i].render_flags.enableGroundShadow * 0x08) | \
					(data[i].render_flags.enableEdges * 0x10) | \
					(data[i].render_flags.reserved0 * 0x20) | \
					(data[i].render_flags.reserved1 * 0x40) | \
					(data[i].render_flags.reserved02 * 0x80)
					);
				pmx.writefloat(data[i].edgeColour.r);
				pmx.writefloat(data[i].edgeColour.g);
				pmx.writefloat(data[i].edgeColour.b);
				pmx.writefloat(data[i].edgeColour.a);
				pmx.writefloat(data[i].edgeThickness);
				writeIndex(pmx, header.flags.tex_size, data[i].diffusemap_index);
				writeIndex(pmx, header.flags.tex_size, data[i].spheremap_index);
				pmx.writebyte((int)data[i].spheremap_type);
				pmx.writebyte((int)data[i].toonmap_type);
				switch (data[i].toonmap_type) {
					case toonMapMethod::notshared:
						writeIndex(pmx, header.flags.tex_size, data[i].toonmap_index);
						break;
					case toonMapMethod::shared:
						pmx.writebyte(data[i].toonmap_index);
						break;
					}
				writePmxString(pmx, header.flags.enumencoding, data[i].comment);
				pmx.writelong(data[i].numFaces);
				}
			}
		}
	return true;
	}
unsigned long pmx_materials::sizeOf (pmx_header &header) {
	unsigned long bSize = 0;
	bSize += 4 + ((83 + (header.flags.tex_size * 2)) * count);
	if (count > 0) {
		for (unsigned long i = 0; i < count; i++) {
			bSize += getPmxStringSize(header.flags.enumencoding, data[i].jpn_name);
			bSize += getPmxStringSize(header.flags.enumencoding, data[i].eng_name);
			bSize += getPmxStringSize(header.flags.enumencoding, data[i].comment);
			switch (data[i].toonmap_type) {
				case toonMapMethod::shared: bSize += header.flags.tex_size; break;
				case toonMapMethod::notshared: bSize += 1; break;
				}
			}
		}
	//pmxlog::dbg() << "MaterialBlock: " << bSize << std::endl;
	return bSize;
	}
void pmx_materials::free () {
	if (data != NULL) {
		delete[] data;
		data = NULL;
		}
	count = 0;
	}


pmx_skeleton_flags::pmx_skeleton_flags () {
	hasConnection = false;
	isRotatable = true;
	isMovable = true;
	isVisible = true;
	isEnabled = true;
	isIK = false;
	reserved0 = false;
	addLocalDeform = false;
	addRotationLink = false;
	addMoveLink = false;
	fixedAxis = false;
	localAxis = false;
	physicalTransform = false;
	parentTransform = false;
	reserved1 = false;
	reserved2 = false;
	}
void pmx_skeleton_flags::readSkeletonFlags (unsigned short value) {
	hasConnection = getBit(value, 0);
	isRotatable = getBit(value, 1);
	isMovable = getBit(value, 2);
	isVisible = getBit(value, 3);
	isEnabled = getBit(value, 4);
	isIK = getBit(value, 5);
	reserved0 = getBit(value, 6);
	addLocalDeform = getBit(value, 7);
	addRotationLink = getBit(value, 8);
	addMoveLink = getBit(value, 9);
	fixedAxis = getBit(value, 10);
	localAxis = getBit(value, 11);
	physicalTransform = getBit(value, 12);
	parentTransform = getBit(value, 13);
	reserved1 = getBit(value, 14);
	reserved2 = getBit(value, 15);
	}


pmx_skeleton_ik::pmx_skeleton_ik () {
	index = -1;
	ik_enable_limits = 0;
	ik_lower_limit.x = 0.0;
	ik_lower_limit.y = 0.0;
	ik_lower_limit.z = 0.0;
	ik_upper_limit.x = 0.0;
	ik_upper_limit.y = 0.0;
	ik_upper_limit.z = 0.0;
	}

pmx_skeleton_data::pmx_skeleton_data () {
	jpn_name = "";
	eng_name = "";
	position.x = 0.0;
	position.y = 0.0;
	position.z = 0.0;
	parent = -1;
	layer = 0;
	boneDestIndex = -1;
	boneDestPos.x = 0.0;
	boneDestPos.y = 0.0;
	boneDestPos.z = 0.0;
	linkIndex = -1;
	linkWeight = 0.0;
	fixedAxis.x = 0.0;
	fixedAxis.y = 0.0;
	fixedAxis.z = 0.0;
	localAxisLower.x = 0.0;
	localAxisLower.y = 0.0;
	localAxisLower.z = 0.0;
	localAxisUpper.x = 0.0;
	localAxisUpper.y = 0.0;
	localAxisUpper.z = 0.0;
	parentTransformIndex = -1;
	ik_target = -1;
	ik_loop = 0;
	ik_angle_unit = 1.0;
	ik_bone_count = 0;
	ik_bone = NULL;
	}
void pmx_skeleton_data::free () {
	if (ik_bone != NULL) {
		delete[] ik_bone;
		ik_bone = NULL;
		}
	ik_bone_count = 0;
	}
bool pmx_skeleton_data::readBones (memory &pmx, pmx_header &header) {
	jpn_name = readPmxString(pmx, header.flags.enumencoding);
	eng_name = readPmxString(pmx, header.flags.enumencoding);
	position.x = pmx.readfloat();
	position.y = pmx.readfloat();
	position.z = pmx.readfloat();
	parent = readIndex(pmx, header.flags.bone_size);
	layer = pmx.readlong();
	flags.readSkeletonFlags(pmx.readshort());
	if (flags.hasConnection) {
		boneDestIndex = readIndex(pmx, header.flags.bone_size);
		}
	else {
		boneDestPos.x = pmx.readfloat(); // Relative Coordinate
		boneDestPos.y = pmx.readfloat();
		boneDestPos.z = pmx.readfloat();
		}
	if (flags.addRotationLink || flags.addMoveLink) { //Grant Move/Rotate
		linkIndex = readIndex(pmx, header.flags.bone_size);
		linkWeight = pmx.readfloat();
		}
	if (flags.fixedAxis) { // Limit Axis Rotation
		fixedAxis.x = pmx.readfloat();
		fixedAxis.y = pmx.readfloat();
		fixedAxis.z = pmx.readfloat();
		}
	if (flags.localAxis) { // Local Axis
		localAxisLower.x = pmx.readfloat();
		localAxisLower.y = pmx.readfloat();
		localAxisLower.z = pmx.readfloat();
		localAxisUpper.x = pmx.readfloat();
		localAxisUpper.y = pmx.readfloat();
		localAxisUpper.z = pmx.readfloat();
		}
	if (flags.parentTransform) { // External parent deformation
		parentTransformIndex =  pmx.readlong();
		}
	if (flags.isIK) { // Inverse Kinetics
		ik_target = readIndex(pmx, header.flags.bone_size);
		ik_loop = pmx.readlong();
		ik_angle_unit = pmx.readfloat();
		ik_bone_count = pmx.readlong();
		pmx_check_count(pmx, ik_bone_count, 2);
		if (ik_bone_count > 0) {
			ik_bone = new pmx_skeleton_ik[ik_bone_count];
			for (unsigned long x = 0; x < ik_bone_count; x++) {
				ik_bone[x].index = readIndex(pmx, header.flags.bone_size);
				ik_bone[x].ik_enable_limits = pmx.readbyte();
				if (ik_bone[x].ik_enable_limits == 1) {
					ik_bone[x].ik_lower_limit.x = pmx.readfloat();
					ik_bone[x].ik_lower_limit.y = pmx.readfloat();
					ik_bone[x].ik_lower_limit.z = pmx.readfloat();
					ik_bone[x].ik_upper_limit.x = pmx.readfloat();
					ik_bone[x].ik_upper_limit.y = pmx.readfloat();
					ik_bone[x].ik_upper_limit.z = pmx.readfloat();
					}
				}
			}
		}
	return true;
	}

pmx_skeleton::pmx_skeleton () {
	count = 0;
	data = NULL;
	}
void pmx_skeleton::getChildren (signed long boneIndex, signed long* &result, unsigned long &resultCount) {
	for (signed long i = 0; i < int(count); i++) {
		if (i != boneIndex && data[i].parent == boneIndex) {
			result[resultCount] = i;
			resultCount++;
			getChildren(i, result, resultCount);
			}
		}
	}
void pmx_skeleton::resize (unsigned long newCount) {
	if (newCount > 0 && data != NULL) {
		if (newCount > count) {
			pmx_skeleton_data* tmp;
			tmp = new pmx_skeleton_data[count];
			for (unsigned long i = 0; i < count; i++) {
				tmp[i].jpn_name = data[i].jpn_name;
				tmp[i].eng_name = data[i].eng_name;
				tmp[i].position = data[i].position;
				tmp[i].parent = data[i].parent;
				tmp[i].layer = data[i].layer;
				tmp[i].flags = data[i].flags;
				tmp[i].boneDestIndex = data[i].boneDestIndex;
				tmp[i].boneDestPos = data[i].boneDestPos;
				tmp[i].linkIndex = data[i].linkIndex;
				tmp[i].linkWeight = data[i].linkWeight;
				tmp[i].fixedAxis = data[i].fixedAxis;
				tmp[i].localAxisLower = data[i].localAxisLower;
				tmp[i].localAxisUpper = data[i].localAxisUpper;
				tmp[i].parentTransformIndex = data[i].parentTransformIndex;
				tmp[i].ik_target = data[i].ik_target;
				tmp[i].ik_loop = data[i].ik_loop;
				tmp[i].ik_angle_unit = data[i].ik_angle_unit;
				tmp[i].ik_bone_count = data[i].ik_bone_count;
				if (tmp[i].ik_bone_count > 0) {
					tmp[i].ik_bone = new pmx_skeleton_ik[tmp[i].ik_bone_count];
					for (unsigned long ii = 0; ii < tmp[i].ik_bone_count; ii++) {
						tmp[i].ik_bone[ii] = data[i].ik_bone[ii];
						}
					}
				if (data[i].ik_bone != NULL) {delete[] data[i].ik_bone;}
				}
			delete[] data;
			data = new pmx_skeleton_data[newCount];
			for (unsigned long i = 0; i < count; i++) {
				data[i].jpn_name = tmp[i].jpn_name;
				data[i].eng_name = tmp[i].eng_name;
				data[i].position = tmp[i].position;
				data[i].parent = tmp[i].parent;
				data[i].layer = tmp[i].layer;
				data[i].flags = tmp[i].flags;
				data[i].boneDestIndex = tmp[i].boneDestIndex;
				data[i].boneDestPos = tmp[i].boneDestPos;
				data[i].linkIndex = tmp[i].linkIndex;
				data[i].linkWeight = tmp[i].linkWeight;
				data[i].fixedAxis = tmp[i].fixedAxis;
				data[i].localAxisLower = tmp[i].localAxisLower;
				data[i].localAxisUpper = tmp[i].localAxisUpper;
				data[i].parentTransformIndex = tmp[i].parentTransformIndex;
				data[i].ik_target = tmp[i].ik_target;
				data[i].ik_loop = tmp[i].ik_loop;
				data[i].ik_angle_unit = tmp[i].ik_angle_unit;
				data[i].ik_bone_count = tmp[i].ik_bone_count;
				if (data[i].ik_bone_count > 0) {
					data[i].ik_bone = new pmx_skeleton_ik[data[i].ik_bone_count];
					for (unsigned long ii = 0; ii < data[i].ik_bone_count; ii++) {
						data[i].ik_bone[ii] = tmp[i].ik_bone[ii];
						}
					}
				if (tmp[i].ik_bone != NULL) {delete[] tmp[i].ik_bone;}
				}
			delete[] tmp;
			count = newCount;
			}
		else {count = newCount;}
		}
	}
bool pmx_skeleton::readSkeleton (memory &pmx, pmx_header &header) {
	count = pmx.readlong();
	pmx_check_count(pmx, count, 20);
	if (count > 0) {
		data = new pmx_skeleton_data[count];
		for (unsigned long i = 0; i < count; i++) {
			data[i].readBones(pmx, header);
			}
		}
	return true;
	}
bool pmx_skeleton::writeSkeleton (memory &pmx, pmx_header &header, double mscale) {
	pmx.writelong(count);
	if (count > 0) {
		for (unsigned long i = 0; i < count; i++) {
			writePmxString(pmx, header.flags.enumencoding, data[i].jpn_name);
			writePmxString(pmx, header.flags.enumencoding, data[i].eng_name);
			pmx.writefloat(data[i].position.x * mscale);
			pmx.writefloat(data[i].position.y * mscale);
			pmx.writefloat(data[i].position.z * mscale);
			writeIndex(pmx, header.flags.bone_size, data[i].parent);
			pmx.writelong(data[i].layer);
			pmx.writeshort(
				(data[i].flags.hasConnection * 0x0001) | \
				(data[i].flags.isRotatable * 0x0002) | \
				(data[i].flags.isMovable * 0x0004) | \
				(data[i].flags.isVisible * 0x0008) | \
				(data[i].flags.isEnabled * 0x0010) | \
				(data[i].flags.isIK * 0x0020) | \
				(data[i].flags.reserved0 * 0x0040) | \
				(data[i].flags.addLocalDeform * 0x0080) | \
				(data[i].flags.addRotationLink * 0x0100	) | \
				(data[i].flags.addMoveLink * 0x0200) | \
				(data[i].flags.fixedAxis * 0x0400) | \
				(data[i].flags.localAxis * 0x0800) | \
				(data[i].flags.physicalTransform * 0x1000) | \
				(data[i].flags.parentTransform * 0x2000) | \
				(data[i].flags.reserved1 * 0x4000) | \
				(data[i].flags.reserved2 * 0x8000)
				);
			if (data[i].flags.hasConnection) {
				writeIndex(pmx, header.flags.bone_size, data[i].boneDestIndex);
				}
			else {
				pmx.writefloat(data[i].boneDestPos.x * mscale);
				pmx.writefloat(data[i].boneDestPos.y * mscale);
				pmx.writefloat(data[i].boneDestPos.z * mscale);
				}
			if (data[i].flags.addRotationLink || data[i].flags.addMoveLink) {
				writeIndex(pmx, header.flags.bone_size, data[i].linkIndex);
				pmx.writefloat(data[i].linkWeight);
				}
			if (data[i].flags.fixedAxis) {
				pmx.writefloat(data[i].fixedAxis.x);	// direction: not scaled
				pmx.writefloat(data[i].fixedAxis.y);
				pmx.writefloat(data[i].fixedAxis.z);
				}
			if (data[i].flags.localAxis) {
				pmx.writefloat(data[i].localAxisLower.x);
				pmx.writefloat(data[i].localAxisLower.y);
				pmx.writefloat(data[i].localAxisLower.z);
				pmx.writefloat(data[i].localAxisUpper.x);
				pmx.writefloat(data[i].localAxisUpper.y);
				pmx.writefloat(data[i].localAxisUpper.z);
				}
			if (data[i].flags.parentTransform) {
				pmx.writelong(data[i].parentTransformIndex);
				}
			if (data[i].flags.isIK) { // Inverse Kinetics
				writeIndex(pmx, header.flags.bone_size, data[i].ik_target);
				pmx.writelong(data[i].ik_loop);
				pmx.writefloat(data[i].ik_angle_unit);
				pmx.writelong(data[i].ik_bone_count);
				if (data[i].ik_bone_count > 0) {
					for (unsigned long x = 0; x < data[i].ik_bone_count; x++) {
						writeIndex(pmx, header.flags.bone_size, data[i].ik_bone[x].index);
						pmx.writebyte(data[i].ik_bone[x].ik_enable_limits);
						if (data[i].ik_bone[x].ik_enable_limits == 1) {
							pmx.writefloat(data[i].ik_bone[x].ik_lower_limit.x);
							pmx.writefloat(data[i].ik_bone[x].ik_lower_limit.y);
							pmx.writefloat(data[i].ik_bone[x].ik_lower_limit.z);
							pmx.writefloat(data[i].ik_bone[x].ik_upper_limit.x);
							pmx.writefloat(data[i].ik_bone[x].ik_upper_limit.y);
							pmx.writefloat(data[i].ik_bone[x].ik_upper_limit.z);
							}
						}
					}
				}
			}
		}
	return true;
	}
unsigned long pmx_skeleton::sizeOf (pmx_header &header) {
	unsigned long bSize = 4 + ((26 + header.flags.bone_size) * count);
	if (count > 0) {
		for (unsigned long i = 0; i < count; i++) {
			bSize += getPmxStringSize(header.flags.enumencoding, data[i].jpn_name);
			bSize += getPmxStringSize(header.flags.enumencoding, data[i].eng_name);

			if (data[i].flags.hasConnection) {
				bSize += header.flags.bone_size;
				}
			else {
				bSize += 12;
				}
			if (data[i].flags.addRotationLink || data[i].flags.addMoveLink) {
				bSize += header.flags.bone_size + 4;
				}
			if (data[i].flags.fixedAxis) {
				bSize += 12;
				}
			if (data[i].flags.localAxis) {
				bSize += 24;
				}
			if (data[i].flags.parentTransform) {
				bSize += 4;
				}
			if (data[i].flags.isIK) {
				bSize += header.flags.bone_size + data[i].ik_bone_count + 12;
				for (unsigned long ii = 0; ii < data[i].ik_bone_count; ii++) {
					bSize += header.flags.bone_size + (data[i].ik_bone[ii].ik_enable_limits * 24);
					}
				}
			}
		}
	//pmxlog::dbg() << "SkeletonBlock: " << bSize << std::endl;
	return bSize;
	}
void pmx_skeleton::free () {
	if (data != NULL) {
		if (count > 0) {
			for (unsigned long i = 0; i < count; i++) {
				if (data[i].ik_bone != NULL) {
					data[i].free();
					}
				}
			}
		delete[] data;
		data = NULL;
		}
	count = 0;
	}


pmx_morph_entry::pmx_morph_entry () {
	jpn_name = "";
	eng_name = "";
	type = morphTypeID::group;
	count = 0;
	list_index = -1;
	array_index = -1;
	}

pmx_morph::pmx_morph () {
	count = 0;
	entries = NULL;
	group = NULL;
	verts = NULL;
	bones = NULL;
	texcoord0s = NULL;
	texcoord1s = NULL;
	texcoord2s = NULL;
	texcoord3s = NULL;
	texcoord4s = NULL;
	materials = NULL;
	flips = NULL;
	impulses = NULL;
	counts[0] = 0;
	counts[1] = 0;
	counts[2] = 0;
	counts[3] = 0;
	counts[4] = 0;
	counts[5] = 0;
	counts[6] = 0;
	counts[7] = 0;
	counts[8] = 0;
	counts[9] = 0;
	counts[10] = 0;
	}
void pmx_morph::free () {
	if (group != NULL) {
		if (counts[0] > 0) {
			for (unsigned long i = 0; i < counts[0]; i++) {
				if (group[i] != NULL) {
					delete[] group[i];
					}
				group[i] = NULL;
				}
			}
		delete[] group;
		group = NULL;
		}
	if (verts != NULL) {
		if (counts[1] > 0) {
			for (unsigned long i = 0; i < counts[1]; i++) {
				if (verts[i] != NULL) {
					delete[] verts[i];
					}
				verts[i] = NULL;
				}
			}
		delete[] verts;
		verts = NULL;
		}
	if (bones != NULL) {
		if (counts[2] > 0) {
			for (unsigned long i = 0; i < counts[2]; i++) {
				if (bones[i] != NULL) {
					delete[] bones[i];
					}
				bones[i] = NULL;
				}
			}
		delete[] bones;
		bones = NULL;
		}
	if (texcoord0s != NULL) {
		if (counts[3] > 0) {
			for (unsigned long i = 0; i < counts[3]; i++) {
				if (texcoord0s[i] != NULL) {
					delete[] texcoord0s[i];
					}
				texcoord0s[i] = NULL;
				}
			}
		delete[] texcoord0s;
		texcoord0s = NULL;
		}
	if (texcoord1s != NULL) {
		if (counts[4] > 0) {
			for (unsigned long i = 0; i < counts[4]; i++) {
				if (texcoord1s[i] != NULL) {
					delete[] texcoord1s[i];
					}
				texcoord1s[i] = NULL;
				}
			}
		delete[] texcoord1s;
		texcoord1s = NULL;
		}
	if (texcoord2s != NULL) {
		if (counts[5] > 0) {
			for (unsigned long i = 0; i < counts[5]; i++) {
				if (texcoord2s[i] != NULL) {
					delete[] texcoord2s[i];
					}
				texcoord2s[i] = NULL;
				}
			}
		delete[] texcoord2s;
		texcoord2s = NULL;
		}
	if (texcoord3s != NULL) {
		if (counts[6] > 0) {
			for (unsigned long i = 0; i < counts[6]; i++) {
				if (texcoord3s[i] != NULL) {
					delete[] texcoord3s[i];
					}
				texcoord3s[i] = NULL;
				}
			}
		delete[] texcoord3s;
		texcoord3s = NULL;
		}
	if (texcoord4s != NULL) {
		if (counts[7] > 0) {
			for (unsigned long i = 0; i < counts[7]; i++) {
				if (texcoord4s[i] != NULL) {
					delete[] texcoord4s[i];
					}
				texcoord4s[i] = NULL;
				}
			}
		delete[] texcoord4s;
		texcoord4s = NULL;
		}
	if (materials != NULL) {
		if (counts[8] > 0) {
			for (unsigned long i = 0; i < counts[8]; i++) {
				if (materials[i] != NULL) {
					delete[] materials[i];
					}
				materials[i] = NULL;
				}
			}
		delete[] materials;
		materials = NULL;
		}
	if (flips != NULL) {
		if (counts[9] > 0) {
			for (unsigned long i = 0; i < counts[9]; i++) {
				if (flips[i] != NULL) {
					delete[] flips[i];
					}
				flips[i] = NULL;
				}
			}
		delete[] flips;
		flips = NULL;
		}
	if (impulses != NULL) {
		if (counts[10] > 0) {
			for (unsigned long i = 0; i < counts[10]; i++) {
				if (impulses[i] != NULL) {
					delete[] impulses[i];
					}
				impulses[i] = NULL;
				}
			}
		delete[] impulses;
		impulses = NULL;
		}
	if (entries != NULL) {
		delete[] entries;
		}
	entries = NULL;
	count = 0;
	counts[0] = 0;
	counts[1] = 0;
	counts[2] = 0;
	counts[3] = 0;
	counts[4] = 0;
	counts[5] = 0;
	counts[6] = 0;
	counts[7] = 0;
	counts[8] = 0;
	counts[9] = 0;
	counts[10] = 0;
	}
void pmx_morph::skipMorphBlock (memory &pmx, pmx_header &header, unsigned long numOf, morphTypeID type) {
	switch (type) {
		case morphTypeID::group: pmx.seek((4 + header.flags.morph_size ) * numOf, cur); break;
		case morphTypeID::vertex: pmx.seek((12 + header.flags.vert_size) * numOf, cur); break;
		case morphTypeID::bone: pmx.seek((28 + header.flags.bone_size) * numOf, cur); break;
		case morphTypeID::texcoord0: pmx.seek((16 + header.flags.vert_size) * numOf, cur); break;
		case morphTypeID::texcoord1: pmx.seek((16 + header.flags.vert_size) * numOf, cur); break;
		case morphTypeID::texcoord2: pmx.seek((16 + header.flags.vert_size) * numOf, cur); break;
		case morphTypeID::texcoord3: pmx.seek((16 + header.flags.vert_size) * numOf, cur); break;
		case morphTypeID::texcoord4: pmx.seek((16 + header.flags.vert_size) * numOf, cur); break;
		case morphTypeID::material: pmx.seek((113 + header.flags.mat_size) * numOf, cur); break;
		case morphTypeID::flip: pmx.seek((4 + header.flags.morph_size) * numOf, cur); break;
		case morphTypeID::impulse: pmx.seek((25 + header.flags.rbody_size) * numOf, cur); break;
		}
	}
bool pmx_morph::readMorphs (memory &pmx, pmx_header &header) {
	// Read How Many Morphs In total
	count = pmx.readlong();
	pmx_check_count(pmx, count, 14);
	// Do a Pre-Pass so that the arrays can be initialized
	if (count > 0) {
		// Grab our starting position, so we can return after first pass
		unsigned long pos = pmx.ftell();

		// set length of our array
		entries = new pmx_morph_entry[count];

		// loop through each entry
		for (unsigned long i = 0; i < count; i++) {
			// collect index
			entries[i].list_index = i;

			// read the name of the morph, kind of sloppy but oh wells
			entries[i].jpn_name = readPmxString(pmx, header.flags.enumencoding);
			entries[i].eng_name = readPmxString(pmx, header.flags.enumencoding);

			entries[i].group = morphGroupID(pmx.readbyte());

			// read the morph type; like is it a vertex morph, material morph, bone morphs etc..
			entries[i].type = morphTypeID(pmx.readbyte());

			// read how much data is in the morph
			entries[i].count = pmx.readlong();
			pmx_check_count(pmx, entries[i].count, 1);

			// If there is data, then skip it
			if (entries[i].count > 0) {
				skipMorphBlock(pmx, header, entries[i].count, entries[i].type);
				switch (entries[i].type) {
					case morphTypeID::group: counts[0]++; break;
					case morphTypeID::vertex: counts[1]++; break;
					case morphTypeID::bone: counts[2]++; break;
					case morphTypeID::texcoord0: counts[3]++; break;
					case morphTypeID::texcoord1: counts[4]++; break;
					case morphTypeID::texcoord2: counts[5]++; break;
					case morphTypeID::texcoord3: counts[6]++; break;
					case morphTypeID::texcoord4: counts[7]++; break;
					case morphTypeID::material: counts[8]++; break;
					case morphTypeID::flip: counts[9]++; break;
					case morphTypeID::impulse: counts[10]++; break;
					}
				}
			}

		// Use Counts acquired from Pre-Pass and init arrays
		if (counts[0] > 0) {group = new pmx_morph_group*[counts[0]]();}	// zeroed: free() walks every slot
		if (counts[1] > 0) {verts = new pmx_morph_verts*[counts[1]]();}	// zeroed: free() walks every slot
		if (counts[2] > 0) {bones = new pmx_morph_bone*[counts[2]]();}	// zeroed: free() walks every slot
		if (counts[3] > 0) {texcoord0s = new pmx_morph_texcoord*[counts[3]]();}	// zeroed: free() walks every slot
		if (counts[4] > 0) {texcoord1s = new pmx_morph_texcoord*[counts[4]]();}	// zeroed: free() walks every slot
		if (counts[5] > 0) {texcoord2s = new pmx_morph_texcoord*[counts[5]]();}	// zeroed: free() walks every slot
		if (counts[6] > 0) {texcoord3s = new pmx_morph_texcoord*[counts[6]]();}	// zeroed: free() walks every slot
		if (counts[7] > 0) {texcoord4s = new pmx_morph_texcoord*[counts[7]]();}	// zeroed: free() walks every slot
		if (counts[8] > 0) {materials = new pmx_morph_material*[counts[8]]();}	// zeroed: free() walks every slot
		if (counts[9] > 0) {flips = new pmx_morph_flip*[counts[9]]();}	// zeroed: free() walks every slot
		if (counts[10] > 0) {impulses = new pmx_morph_impulse*[counts[10]]();}	// zeroed: free() walks every slot

		// On each Pass read the morphs data into each array respectfully by type
		unsigned long index;
		for (unsigned char m = 0; m < 11; m++) {
			if (counts[m] > 0) {
				index = 0;
				pmx.seek(pos, set);
				for (unsigned long i = 0; i < count; i++) {
					// skip the beginning as we've already read that
					pmx.seek(pmx.readlong(), cur);
					pmx.seek(pmx.readlong(), cur);
					pmx.seek(6, cur);
					if (entries[i].type == morphTypeID(m) && entries[i].count > 0) {
						switch (entries[i].type) {
							case morphTypeID::group:
								entries[i].array_index = index;
								group[index] = new pmx_morph_group[entries[i].count];
								for (unsigned long v = 0; v < entries[i].count; v++) {
									group[index][v].index = readIndex(pmx, header.flags.morph_size);
									group[index][v].weight = pmx.readfloat();
									}
								break;
							case morphTypeID::vertex:
								entries[i].array_index = index;
								verts[index] = new pmx_morph_verts[entries[i].count];
								for (unsigned long v = 0; v < entries[i].count; v++) {
									verts[index][v].index = readVertexIndex(pmx, header.flags.vert_size);
									verts[index][v].position.x = pmx.readfloat();
									verts[index][v].position.y = pmx.readfloat();
									verts[index][v].position.z = pmx.readfloat();
									}
								break;
							case morphTypeID::bone:
								entries[i].array_index = index;
								bones[index] = new pmx_morph_bone[entries[i].count];
								for (unsigned long v = 0; v < entries[i].count; v++) {
									bones[index][v].index = readIndex(pmx, header.flags.bone_size);
									bones[index][v].position.x = pmx.readfloat();
									bones[index][v].position.y = pmx.readfloat();
									bones[index][v].position.z = pmx.readfloat();
									bones[index][v].rotation.x = pmx.readfloat();
									bones[index][v].rotation.y = pmx.readfloat();
									bones[index][v].rotation.z = pmx.readfloat();
									bones[index][v].rotation.w = pmx.readfloat();
									}
								break;
							case morphTypeID::texcoord0:
								entries[i].array_index = index;
								texcoord0s[index] = new pmx_morph_texcoord[entries[i].count];
								for (unsigned long v = 0; v < entries[i].count; v++) {
									texcoord0s[index][v].index = readVertexIndex(pmx, header.flags.vert_size);
									texcoord0s[index][v].texcoord.x = pmx.readfloat();
									texcoord0s[index][v].texcoord.y = pmx.readfloat();
									texcoord0s[index][v].texcoord.z = pmx.readfloat();
									texcoord0s[index][v].texcoord.w = pmx.readfloat();
									}
								break;
							case morphTypeID::texcoord1:
								entries[i].array_index = index;
								texcoord1s[index] = new pmx_morph_texcoord[entries[i].count];
								for (unsigned long v = 0; v < entries[i].count; v++) {
									texcoord1s[index][v].index = readVertexIndex(pmx, header.flags.vert_size);
									texcoord1s[index][v].texcoord.x = pmx.readfloat();
									texcoord1s[index][v].texcoord.y = pmx.readfloat();
									texcoord1s[index][v].texcoord.z = pmx.readfloat();
									texcoord1s[index][v].texcoord.w = pmx.readfloat();
									}
								break;
							case morphTypeID::texcoord2:
								entries[i].array_index = index;
								texcoord2s[index] = new pmx_morph_texcoord[entries[i].count];
								for (unsigned long v = 0; v < entries[i].count; v++) {
									texcoord2s[index][v].index = readVertexIndex(pmx, header.flags.vert_size);
									texcoord2s[index][v].texcoord.x = pmx.readfloat();
									texcoord2s[index][v].texcoord.y = pmx.readfloat();
									texcoord2s[index][v].texcoord.z = pmx.readfloat();
									texcoord2s[index][v].texcoord.w = pmx.readfloat();
									}
								break;
							case morphTypeID::texcoord3:
								entries[i].array_index = index;
								texcoord3s[index] = new pmx_morph_texcoord[entries[i].count];
								for (unsigned long v = 0; v < entries[i].count; v++) {
									texcoord3s[index][v].index = readVertexIndex(pmx, header.flags.vert_size);
									texcoord3s[index][v].texcoord.x = pmx.readfloat();
									texcoord3s[index][v].texcoord.y = pmx.readfloat();
									texcoord3s[index][v].texcoord.z = pmx.readfloat();
									texcoord3s[index][v].texcoord.w = pmx.readfloat();
									}
								break;
							case morphTypeID::texcoord4:
								entries[i].array_index = index;
								texcoord4s[index] = new pmx_morph_texcoord[entries[i].count];
								for (unsigned long v = 0; v < entries[i].count; v++) {
									texcoord4s[index][v].index = readVertexIndex(pmx, header.flags.vert_size);
									texcoord4s[index][v].texcoord.x = pmx.readfloat();
									texcoord4s[index][v].texcoord.y = pmx.readfloat();
									texcoord4s[index][v].texcoord.z = pmx.readfloat();
									texcoord4s[index][v].texcoord.w = pmx.readfloat();
									}
								break;
							case morphTypeID::material:
								entries[i].array_index = index;
								materials[index] = new pmx_morph_material[entries[i].count];
								for (unsigned long v = 0; v < entries[i].count; v++) {
									materials[index][v].index = readIndex(pmx, header.flags.mat_size);
									materials[index][v].method = morphMaterialMethod(pmx.readbyte());
									materials[index][v].diffuse.r = pmx.readfloat();
									materials[index][v].diffuse.g = pmx.readfloat();
									materials[index][v].diffuse.b = pmx.readfloat();
									materials[index][v].diffuse.a = pmx.readfloat();
									materials[index][v].specular.r = pmx.readfloat();
									materials[index][v].specular.g = pmx.readfloat();
									materials[index][v].specular.b = pmx.readfloat();
									materials[index][v].power = pmx.readfloat();
									materials[index][v].ambient.r = pmx.readfloat();
									materials[index][v].ambient.g = pmx.readfloat();
									materials[index][v].ambient.b = pmx.readfloat();
									materials[index][v].edgeColour.r = pmx.readfloat();
									materials[index][v].edgeColour.g = pmx.readfloat();
									materials[index][v].edgeColour.b = pmx.readfloat();
									materials[index][v].edgeColour.a = pmx.readfloat();
									materials[index][v].edgeSize = pmx.readfloat();
									materials[index][v].diffuseMap_Tint.r = pmx.readfloat();
									materials[index][v].diffuseMap_Tint.g = pmx.readfloat();
									materials[index][v].diffuseMap_Tint.b = pmx.readfloat();
									materials[index][v].diffuseMap_Tint.a = pmx.readfloat();
									materials[index][v].sphereMap_Tint.r = pmx.readfloat();
									materials[index][v].sphereMap_Tint.g = pmx.readfloat();
									materials[index][v].sphereMap_Tint.b = pmx.readfloat();
									materials[index][v].sphereMap_Tint.a = pmx.readfloat();
									materials[index][v].toonMap_Tint.r = pmx.readfloat();
									materials[index][v].toonMap_Tint.g = pmx.readfloat();
									materials[index][v].toonMap_Tint.b = pmx.readfloat();
									materials[index][v].toonMap_Tint.a = pmx.readfloat();
									}
								break;
							case morphTypeID::flip:
								entries[i].array_index = index;
								flips[index] = new pmx_morph_flip[entries[i].count];
								for (unsigned long v = 0; v < entries[i].count; v++) {
									flips[index][v].index = readIndex(pmx, header.flags.morph_size);
									flips[index][v].weight = pmx.readfloat();
									}
								break;
							case morphTypeID::impulse:
								entries[i].array_index = index;
								impulses[index] = new pmx_morph_impulse[entries[i].count];
								for (unsigned long v = 0; v < entries[i].count; v++) {
									impulses[index][v].index = readIndex(pmx, header.flags.rbody_size);
									impulses[index][v].position.x = pmx.readfloat();
									impulses[index][v].position.y = pmx.readfloat();
									impulses[index][v].position.z = pmx.readfloat();
									impulses[index][v].rotation.x = pmx.readfloat();
									impulses[index][v].rotation.y = pmx.readfloat();
									impulses[index][v].rotation.z = pmx.readfloat();
									}
								break;
							}
						index++;
						}
					else {
						skipMorphBlock(pmx, header, entries[i].count, entries[i].type);
						}
					}
				}
			}

		}
		return true;
	}
bool pmx_morph::writeMorphs (memory &pmx, pmx_header &header, double mscale) {
	// write count
	pmx.writelong(count);
	if (count > 0) {
		// Morphs are stored per type; list_index is their position in the
		// file. Write in list_index order (stable, so merged/duplicate
		// indices keep their relative order). The old version used an
		// unsigned char loop counter and hung on models with >255 morphs.
		std::vector<unsigned long> order(count);
		for (unsigned long i = 0; i < count; i++) order[i] = i;
		std::stable_sort(order.begin(), order.end(), [this](unsigned long x, unsigned long y) {
			return entries[x].list_index < entries[y].list_index;
			});
		for (unsigned long i = 0; i < count; i++) entries[order[i]].list_index = (signed long)i;

		for (unsigned long oi = 0; oi < count; oi++) {
			const unsigned long morLstIdx = order[oi];
			{
				{
					// Morph Name
					writePmxString(pmx, header.flags.enumencoding, entries[morLstIdx].jpn_name);
					writePmxString(pmx, header.flags.enumencoding, entries[morLstIdx].eng_name);

					// Morph Category; Face, Mouth, Eyes, Other
					pmx.writebyte(entries[morLstIdx].group);

					// Morph Type; Vertex, Bone, Material, etc
					pmx.writebyte(entries[morLstIdx].type);

					// Number of Definitions in the Morph
					// Check that array index is in range


					if (counts[(signed int)entries[morLstIdx].type] > 0) {
						if (entries[morLstIdx].array_index < int(counts[(signed int)entries[morLstIdx].type])) {
							// in range, write count
							pmx.writelong(entries[morLstIdx].count);
							}
						else {
							// index out of range, cannot write, because lost the data
							pmxlog::dbg() << "Error on:\t" << entries[morLstIdx].eng_name;
							pmxlog::dbg() << "\n\tIndex [" << entries[morLstIdx].array_index;
							pmxlog::dbg() << "] is larger then array of ";
							pmxlog::dbg() << (signed int)entries[morLstIdx].type << std::endl;
							pmx.writelong(0);
							}
						}
					else {
						pmx.writelong(0);
						}


					// write the corresponding morph data from morph arrays
					switch (entries[morLstIdx].type) {
						case morphTypeID::group:
							for (unsigned long v = 0; v < entries[morLstIdx].count; v++) {
								writeIndex(pmx, header.flags.morph_size, group[entries[morLstIdx].array_index][v].index);
								pmx.writefloat(group[entries[morLstIdx].array_index][v].weight);
								}
							break;
						case morphTypeID::vertex:
							for (unsigned long v = 0; v < entries[morLstIdx].count; v++) {
								writeIndex(pmx, header.flags.vert_size, verts[entries[morLstIdx].array_index][v].index);
								pmx.writefloat(verts[entries[morLstIdx].array_index][v].position.x * mscale);
								pmx.writefloat(verts[entries[morLstIdx].array_index][v].position.y * mscale);
								pmx.writefloat(verts[entries[morLstIdx].array_index][v].position.z * mscale);
								}
							break;
						case morphTypeID::bone:
							for (unsigned long v = 0; v < entries[morLstIdx].count; v++) {
								writeIndex(pmx, header.flags.bone_size, bones[entries[morLstIdx].array_index][v].index);
								pmx.writefloat(bones[entries[morLstIdx].array_index][v].position.x * mscale);
								pmx.writefloat(bones[entries[morLstIdx].array_index][v].position.y * mscale);
								pmx.writefloat(bones[entries[morLstIdx].array_index][v].position.z * mscale);
								pmx.writefloat(bones[entries[morLstIdx].array_index][v].rotation.x);
								pmx.writefloat(bones[entries[morLstIdx].array_index][v].rotation.y);
								pmx.writefloat(bones[entries[morLstIdx].array_index][v].rotation.z);
								pmx.writefloat(bones[entries[morLstIdx].array_index][v].rotation.w);
								}
							break;
						case morphTypeID::texcoord0:
							for (unsigned long v = 0; v < entries[morLstIdx].count; v++) {
								writeIndex(pmx, header.flags.vert_size, texcoord0s[entries[morLstIdx].array_index][v].index);
								pmx.writefloat(texcoord0s[entries[morLstIdx].array_index][v].texcoord.x);
								pmx.writefloat(texcoord0s[entries[morLstIdx].array_index][v].texcoord.y);
								pmx.writefloat(texcoord0s[entries[morLstIdx].array_index][v].texcoord.z);
								pmx.writefloat(texcoord0s[entries[morLstIdx].array_index][v].texcoord.w);
								}
							break;
						case morphTypeID::texcoord1:
							for (unsigned long v = 0; v < entries[morLstIdx].count; v++) {
								writeIndex(pmx, header.flags.vert_size, texcoord1s[entries[morLstIdx].array_index][v].index);
								pmx.writefloat(texcoord1s[entries[morLstIdx].array_index][v].texcoord.x);
								pmx.writefloat(texcoord1s[entries[morLstIdx].array_index][v].texcoord.y);
								pmx.writefloat(texcoord1s[entries[morLstIdx].array_index][v].texcoord.z);
								pmx.writefloat(texcoord1s[entries[morLstIdx].array_index][v].texcoord.w);
								}
							break;
						case morphTypeID::texcoord2:
							for (unsigned long v = 0; v < entries[morLstIdx].count; v++) {
								writeIndex(pmx, header.flags.vert_size, texcoord2s[entries[morLstIdx].array_index][v].index);
								pmx.writefloat(texcoord2s[entries[morLstIdx].array_index][v].texcoord.x);
								pmx.writefloat(texcoord2s[entries[morLstIdx].array_index][v].texcoord.y);
								pmx.writefloat(texcoord2s[entries[morLstIdx].array_index][v].texcoord.z);
								pmx.writefloat(texcoord2s[entries[morLstIdx].array_index][v].texcoord.w);
								}
							break;
						case morphTypeID::texcoord3:
							for (unsigned long v = 0; v < entries[morLstIdx].count; v++) {
								writeIndex(pmx, header.flags.vert_size, texcoord3s[entries[morLstIdx].array_index][v].index);
								pmx.writefloat(texcoord3s[entries[morLstIdx].array_index][v].texcoord.x);
								pmx.writefloat(texcoord3s[entries[morLstIdx].array_index][v].texcoord.y);
								pmx.writefloat(texcoord3s[entries[morLstIdx].array_index][v].texcoord.z);
								pmx.writefloat(texcoord3s[entries[morLstIdx].array_index][v].texcoord.w);
								}
							break;
						case morphTypeID::texcoord4:
							for (unsigned long v = 0; v < entries[morLstIdx].count; v++) {
								writeIndex(pmx, header.flags.vert_size, texcoord4s[entries[morLstIdx].array_index][v].index);
								pmx.writefloat(texcoord4s[entries[morLstIdx].array_index][v].texcoord.x);
								pmx.writefloat(texcoord4s[entries[morLstIdx].array_index][v].texcoord.y);
								pmx.writefloat(texcoord4s[entries[morLstIdx].array_index][v].texcoord.z);
								pmx.writefloat(texcoord4s[entries[morLstIdx].array_index][v].texcoord.w);
								}
							break;
						case morphTypeID::material:
							for (unsigned long v = 0; v < entries[morLstIdx].count; v++) {
								writeIndex(pmx, header.flags.mat_size, materials[entries[morLstIdx].array_index][v].index);
								pmx.writebyte((int)materials[entries[morLstIdx].array_index][v].method);
								pmx.writefloat(materials[entries[morLstIdx].array_index][v].diffuse.r);
								pmx.writefloat(materials[entries[morLstIdx].array_index][v].diffuse.g);
								pmx.writefloat(materials[entries[morLstIdx].array_index][v].diffuse.b);
								pmx.writefloat(materials[entries[morLstIdx].array_index][v].diffuse.a);
								pmx.writefloat(materials[entries[morLstIdx].array_index][v].specular.r);
								pmx.writefloat(materials[entries[morLstIdx].array_index][v].specular.g);
								pmx.writefloat(materials[entries[morLstIdx].array_index][v].specular.b);
								pmx.writefloat(materials[entries[morLstIdx].array_index][v].power);
								pmx.writefloat(materials[entries[morLstIdx].array_index][v].ambient.r);
								pmx.writefloat(materials[entries[morLstIdx].array_index][v].ambient.g);
								pmx.writefloat(materials[entries[morLstIdx].array_index][v].ambient.b);
								pmx.writefloat(materials[entries[morLstIdx].array_index][v].edgeColour.r);
								pmx.writefloat(materials[entries[morLstIdx].array_index][v].edgeColour.g);
								pmx.writefloat(materials[entries[morLstIdx].array_index][v].edgeColour.b);
								pmx.writefloat(materials[entries[morLstIdx].array_index][v].edgeColour.a);
								pmx.writefloat(materials[entries[morLstIdx].array_index][v].edgeSize);
								pmx.writefloat(materials[entries[morLstIdx].array_index][v].diffuseMap_Tint.r);
								pmx.writefloat(materials[entries[morLstIdx].array_index][v].diffuseMap_Tint.g);
								pmx.writefloat(materials[entries[morLstIdx].array_index][v].diffuseMap_Tint.b);
								pmx.writefloat(materials[entries[morLstIdx].array_index][v].diffuseMap_Tint.a);
								pmx.writefloat(materials[entries[morLstIdx].array_index][v].sphereMap_Tint.r);
								pmx.writefloat(materials[entries[morLstIdx].array_index][v].sphereMap_Tint.g);
								pmx.writefloat(materials[entries[morLstIdx].array_index][v].sphereMap_Tint.b);
								pmx.writefloat(materials[entries[morLstIdx].array_index][v].sphereMap_Tint.a);
								pmx.writefloat(materials[entries[morLstIdx].array_index][v].toonMap_Tint.r);
								pmx.writefloat(materials[entries[morLstIdx].array_index][v].toonMap_Tint.g);
								pmx.writefloat(materials[entries[morLstIdx].array_index][v].toonMap_Tint.b);
								pmx.writefloat(materials[entries[morLstIdx].array_index][v].toonMap_Tint.a);
								}
							break;
						case morphTypeID::flip:
							for (unsigned long v = 0; v < entries[morLstIdx].count; v++) {
								writeIndex(pmx, header.flags.morph_size, flips[entries[morLstIdx].array_index][v].index);
								pmx.writefloat(flips[entries[morLstIdx].array_index][v].weight);
								}
							break;
						case morphTypeID::impulse:
							for (unsigned long v = 0; v < entries[morLstIdx].count; v++) {
								writeIndex(pmx, header.flags.rbody_size, impulses[entries[morLstIdx].array_index][v].index);
								pmx.writefloat(impulses[entries[morLstIdx].array_index][v].position.x * mscale);
								pmx.writefloat(impulses[entries[morLstIdx].array_index][v].position.y * mscale);
								pmx.writefloat(impulses[entries[morLstIdx].array_index][v].position.z * mscale);
								pmx.writefloat(impulses[entries[morLstIdx].array_index][v].rotation.x);
								pmx.writefloat(impulses[entries[morLstIdx].array_index][v].rotation.y);
								pmx.writefloat(impulses[entries[morLstIdx].array_index][v].rotation.z);
								}
							break;
						}
					}
				}
			}
		}
	return true;
	}
unsigned long pmx_morph::sizeOf (pmx_header &header) {
	unsigned long bSize = 4 + (14 * count);
	if (count > 0) {
		for (unsigned long i = 0; i < count; i++) {
			bSize += getPmxStringSize(header.flags.enumencoding, entries[i].jpn_name);
			bSize += getPmxStringSize(header.flags.enumencoding, entries[i].eng_name);
			switch (entries[i].type) {
				case morphTypeID::group: bSize += (4 + header.flags.morph_size ) * entries[i].count; break;
				case morphTypeID::vertex: bSize += (12 + header.flags.vert_size) * entries[i].count; break;
				case morphTypeID::bone: bSize += (28 + header.flags.bone_size) * entries[i].count; break;
				case morphTypeID::texcoord0: bSize += (16 + header.flags.vert_size) * entries[i].count; break;
				case morphTypeID::texcoord1: bSize += (16 + header.flags.vert_size) * entries[i].count; break;
				case morphTypeID::texcoord2: bSize += (16 + header.flags.vert_size) * entries[i].count; break;
				case morphTypeID::texcoord3: bSize += (16 + header.flags.vert_size) * entries[i].count; break;
				case morphTypeID::texcoord4: bSize += (16 + header.flags.vert_size) * entries[i].count; break;
				case morphTypeID::material: bSize += (113 + header.flags.mat_size) * entries[i].count; break;
				case morphTypeID::flip: bSize += (4 + header.flags.morph_size) * entries[i].count; break;
				case morphTypeID::impulse: bSize += (25 + header.flags.rbody_size) * entries[i].count; break;
				}
			}
		}
	return bSize;
	}


pmx_frame_data::pmx_frame_data () {
	jpn_name = "";
	eng_name = "";
	numOfNodes = 0;
	nodes = NULL;
	}


pmx_frames::pmx_frames () {
	count = 0;
	data = NULL;
	}
bool pmx_frames::readFrames (memory &pmx, pmx_header &header) {
	count = pmx.readlong();
	pmx_check_count(pmx, count, 9);
	if (count > 0) {
		data = new pmx_frame_data[count];
		for (unsigned long i = 0; i < count; i++) {
			data[i].jpn_name = readPmxString(pmx, header.flags.enumencoding);
			data[i].eng_name = readPmxString(pmx, header.flags.enumencoding);

			data[i].type = frametype(pmx.readbyte());
			data[i].numOfNodes = pmx.readlong();
			pmx_check_count(pmx, data[i].numOfNodes, 2);
			if (data[i].numOfNodes > 0) {
				data[i].nodes = new pmx_frame_node[data[i].numOfNodes];
				for (unsigned long f = 0; f < data[i].numOfNodes; f++) {
					data[i].nodes[f].type = frametype(pmx.readbyte());
					switch (data[i].nodes[f].type) {
						case frametype::frame_bone:
							data[i].nodes[f].index = readIndex(pmx, header.flags.bone_size);
							break;
						case frametype::frame_morph:
							data[i].nodes[f].index = readIndex(pmx, header.flags.morph_size);
							break;
						}
					}
				}
			}
		}
	return true;
	}
bool pmx_frames::writeFrames (memory &pmx, pmx_header &header) {
	bool hasRootFrame = false;
	bool hasExpFrame = false;
	std::string tmpStr;
	unsigned long framesToAdd = 0;

	// two frames are required, check they are included
	if (count > 0) {
		for (unsigned long i = 0; i < count; i++) {
			if (data[i].eng_name == "Root") {
				hasRootFrame = true;
				}
			if (data[i].eng_name == "Exp") {
				hasExpFrame = true;
				}
			}
		}
	if (!hasRootFrame) {framesToAdd++;}
	if (!hasExpFrame) {framesToAdd++;}

	pmx.writelong(count + framesToAdd);

	if (!hasRootFrame) {
		writePmxString(pmx, header.flags.enumencoding, "Root");
		writePmxString(pmx, header.flags.enumencoding, "Root");
		pmx.writebyte(1);
		pmx.writelong(0);
		}
	if (!hasExpFrame) {
		if (header.flags.enumencoding == UTF8) {
			pmx.writelong(6);
			pmx.writebyte(0xE8);
			pmx.writebyte(0xA1);
			pmx.writebyte(0xA8);
			pmx.writebyte(0xE6);
			pmx.writebyte(0x83);
			pmx.writebyte(0x85);
			}
		else {
			pmx.writelong(4);
			pmx.writeshort(0x8886);
			pmx.writeshort(0x60C5);
			}
		writePmxString(pmx, header.flags.enumencoding, "Exp");
		pmx.writebyte(1);
		pmx.writelong(0);
		}

	if (count > 0) {
		for (unsigned long i = 0; i < count; i++) {
			writePmxString(pmx, header.flags.enumencoding, data[i].jpn_name);
			writePmxString(pmx, header.flags.enumencoding, data[i].eng_name);

			pmx.writebyte((int)data[i].type);
			pmx.writelong(data[i].numOfNodes);
			if (data[i].numOfNodes > 0) {
				for (unsigned long f = 0; f < data[i].numOfNodes; f++) {
					pmx.writebyte((int)data[i].nodes[f].type);
					switch (data[i].nodes[f].type) {
						case frametype::frame_bone:
							writeIndex(pmx, header.flags.bone_size, data[i].nodes[f].index);
							break;
						case frametype::frame_morph:
							writeIndex(pmx, header.flags.morph_size, data[i].nodes[f].index);
							break;
						}
					}
				}
			}
		}
	return true;
	}
unsigned long pmx_frames::sizeOf (pmx_header &header) {
	unsigned long bSize = 4 + (13 * count);
	bool hasRootFrame = false;
	bool hasExpFrame = false;
	if (count > 0) {
		for (unsigned long i = 0; i < count; i++) {
			// Two Specific Frames are Required, check that both are present
			if (data[i].eng_name == "Root") {
				hasRootFrame = true;
				}
			if (data[i].eng_name == "Exp") {
				hasExpFrame = true;
				}
			bSize += getPmxStringSize(header.flags.enumencoding, data[i].jpn_name);
			bSize += getPmxStringSize(header.flags.enumencoding, data[i].eng_name);
			if (data[i].numOfNodes > 0) {
				for (unsigned long ii = 0; ii < data[i].numOfNodes; ii++) {
					switch (data[i].nodes[ii].type) {
						case frametype::frame_bone: bSize += 1 + header.flags.bone_size; break;
						case frametype::frame_morph: bSize += 1 + header.flags.morph_size; break;
						}
					}
				}
			}
		}

	// if the required frames were missing add them to total
	if (!hasRootFrame) {
		if (count == 0) {
			bSize += 4;
			}
		if (header.flags.enumencoding == UTF8) {
			bSize += 21;
			}
		else {
			bSize += 29;
			}
		}
	if (!hasExpFrame) {
		if (count == 0) {
			bSize += 4;
			}
		if (header.flags.enumencoding == UTF8) {
			bSize += 22;
			}
		else {
			bSize += 23;
			}
		}
	return bSize;
	}
void pmx_frames::free () {
	if (data != NULL) {
		if (count > 0) {
			for (unsigned long i = 0; i < count; i++) {
				if (data[i].nodes != NULL) {
					delete[] data[i].nodes;
					data[i].nodes = NULL;
					}
				data[i].numOfNodes = 0;
				}
			}
		delete[] data;
		data = NULL;
		}
	count = 0;
	}


pmx_rbodies_data::pmx_rbodies_data () {
	jpn_name = "";
	eng_name = "";
	parent = -1;
	group_index = -1;
	group_mask = 0;
	shape = rb_box;
	dimensions.x = 1.0;
	dimensions.y = 1.0;
	dimensions.z = 1.0;
	position.x = 1.0;
	position.y = 1.0;
	position.z = 1.0;
	rotation.x = 1.0;
	rotation.y = 1.0;
	rotation.z = 1.0;
	mass = 20.0;
	linear_dampening = 0.5;
	angular_dampening = 0.5;
	recoil = 0.0;
	friction = 0.05;
	body_behavior = 0;
	}


pmx_rbodies::pmx_rbodies () {
	count = 0;
	data = NULL;
	}
bool pmx_rbodies::readRBodies (memory &pmx, pmx_header &header) {
	count = pmx.readlong();
	pmx_check_count(pmx, count, 64);
	if (count > 0) {
		data = new pmx_rbodies_data[count];
		for (unsigned long i = 0; i < count; i++) {
			data[i].jpn_name = readPmxString(pmx, header.flags.enumencoding);
			data[i].eng_name = readPmxString(pmx, header.flags.enumencoding);
			data[i].parent = readIndex (pmx, header.flags.bone_size);
			data[i].group_index = pmx.readbyte();
			data[i].group_mask = pmx.readshort();
			data[i].shape = rbodyShapes(pmx.readbyte());
			data[i].dimensions.x = pmx.readfloat();
			data[i].dimensions.y = pmx.readfloat();
			data[i].dimensions.z = pmx.readfloat();
			data[i].position.x = pmx.readfloat();
			data[i].position.y = pmx.readfloat();
			data[i].position.z = pmx.readfloat();
			data[i].rotation.x = pmx.readfloat();
			data[i].rotation.y = pmx.readfloat();
			data[i].rotation.z = pmx.readfloat();
			data[i].mass = pmx.readfloat();
			data[i].linear_dampening = pmx.readfloat();
			data[i].angular_dampening = pmx.readfloat();
			data[i].recoil = pmx.readfloat();
			data[i].friction = pmx.readfloat();
			data[i].body_behavior = pmx.readbyte();
			}
		}
	return true;
	}
bool pmx_rbodies::writeRBodies (memory &pmx, pmx_header &header, double mscale) {
	pmx.writelong(count);
	if (count > 0) {
		for (unsigned long i = 0; i < count; i++) {
			writePmxString(pmx, header.flags.enumencoding, data[i].jpn_name);
			writePmxString(pmx, header.flags.enumencoding, data[i].eng_name);
			writeIndex(pmx, header.flags.bone_size, data[i].parent);
			pmx.writebyte(data[i].group_index);
			pmx.writeshort(data[i].group_mask);
			pmx.writebyte((int)data[i].shape);
			pmx.writefloat(data[i].dimensions.x * mscale);
			pmx.writefloat(data[i].dimensions.y * mscale);
			pmx.writefloat(data[i].dimensions.z * mscale);
			pmx.writefloat(data[i].position.x * mscale);
			pmx.writefloat(data[i].position.y * mscale);
			pmx.writefloat(data[i].position.z * mscale);
			pmx.writefloat(data[i].rotation.x);
			pmx.writefloat(data[i].rotation.y);
			pmx.writefloat(data[i].rotation.z);
			pmx.writefloat(data[i].mass);
			pmx.writefloat(data[i].linear_dampening);
			pmx.writefloat(data[i].angular_dampening );
			pmx.writefloat(data[i].recoil);
			pmx.writefloat(data[i].friction);
			pmx.writebyte(data[i].body_behavior);
			}
		}
	return true;
	}
unsigned long pmx_rbodies::sizeOf (pmx_header &header) {
	unsigned long bSize = 4 + ((69 + header.flags.bone_size) * count);
	if (count > 0) {
		for (unsigned long i = 0; i < count; i++) {
			bSize += getPmxStringSize(header.flags.enumencoding, data[i].jpn_name);
			bSize += getPmxStringSize(header.flags.enumencoding, data[i].eng_name);
			}
		}
	return bSize;
	}
void pmx_rbodies::free () {
	if (data != NULL) {
		delete[] data;
		data = NULL;
		}
	count = 0;
	}

pmx_rbodies_sixDegFreedom1::pmx_rbodies_sixDegFreedom1 () {
	parent = -1;
	child = -1;
	position.x = 0.0;
	position.y = 0.0;
	position.z = 0.0;
	rotation.x = 0.0;
	rotation.y = 0.0;
	rotation.z = 0.0;
	move_loLimit.x = 0.0;
	move_loLimit.y = 0.0;
	move_loLimit.z = 0.0;
	move_upLimit.x = 0.0;
	move_upLimit.y = 0.0;
	move_upLimit.z = 0.0;
	rotate_loLimit.x = 0.0;
	rotate_loLimit.y = 0.0;
	rotate_loLimit.z = 0.0;
	rotate_upLimit.x = 0.0;
	rotate_upLimit.y = 0.0;
	rotate_upLimit.z = 0.0;
	move_dampening.x = 0.0;
	move_dampening.y = 0.0;
	move_dampening.z = 0.0;
	rotate_dampening.x = 0.0;
	rotate_dampening.y = 0.0;
	rotate_dampening.z = 0.0;
	}


pmx_joints_data::pmx_joints_data () {
	jpn_name = "";
	eng_name = "";
	type = sixDegFreedom1;
	}


pmx_joints::pmx_joints () {
	count = 0;
	data = NULL;
	}
bool pmx_joints::readJoints (memory &pmx, pmx_header &header) {
	count = pmx.readlong();
	pmx_check_count(pmx, count, 100);
	if (count > 0) {
		data = new pmx_joints_data[count];
		for (unsigned long i = 0; i < count; i++) {
			data[i].jpn_name = readPmxString(pmx, header.flags.enumencoding);
			data[i].eng_name = readPmxString(pmx, header.flags.enumencoding);

			data[i].type = jointTypes(pmx.readbyte());
			// only one type is supported under version 2.0
			// Apparently version 2.1 has support for more, but can't find the spec
			switch (data[i].type) {
				case jointTypes::sixDegFreedom1:
					data[i].joint_6DOF1.parent = readIndex (pmx, header.flags.rbody_size);
					data[i].joint_6DOF1.child = readIndex (pmx, header.flags.rbody_size);
					data[i].joint_6DOF1.position.x = pmx.readfloat();
					data[i].joint_6DOF1.position.y = pmx.readfloat();
					data[i].joint_6DOF1.position.z = pmx.readfloat();
					data[i].joint_6DOF1.rotation.x = pmx.readfloat();
					data[i].joint_6DOF1.rotation.y = pmx.readfloat();
					data[i].joint_6DOF1.rotation.z = pmx.readfloat();
					data[i].joint_6DOF1.move_loLimit.x = pmx.readfloat();
					data[i].joint_6DOF1.move_loLimit.y = pmx.readfloat();
					data[i].joint_6DOF1.move_loLimit.z = pmx.readfloat();
					data[i].joint_6DOF1.move_upLimit.x = pmx.readfloat();
					data[i].joint_6DOF1.move_upLimit.y = pmx.readfloat();
					data[i].joint_6DOF1.move_upLimit.z = pmx.readfloat();
					data[i].joint_6DOF1.rotate_loLimit.x = pmx.readfloat();
					data[i].joint_6DOF1.rotate_loLimit.y = pmx.readfloat();
					data[i].joint_6DOF1.rotate_loLimit.z = pmx.readfloat();
					data[i].joint_6DOF1.rotate_upLimit.x = pmx.readfloat();
					data[i].joint_6DOF1.rotate_upLimit.y = pmx.readfloat();
					data[i].joint_6DOF1.rotate_upLimit.z = pmx.readfloat();
					data[i].joint_6DOF1.move_dampening.x = pmx.readfloat();
					data[i].joint_6DOF1.move_dampening.y = pmx.readfloat();
					data[i].joint_6DOF1.move_dampening.z = pmx.readfloat();
					data[i].joint_6DOF1.rotate_dampening.x = pmx.readfloat();
					data[i].joint_6DOF1.rotate_dampening.y = pmx.readfloat();
					data[i].joint_6DOF1.rotate_dampening.z = pmx.readfloat();
					break;
				case jointTypes::sixDegFreedom2: break;
				case jointTypes::p2p: break;
				case jointTypes::hinge: break;
				case jointTypes::coneTwist: break;
				case jointTypes::slider: break;
				}
			}
		}
	return true;
	}
bool pmx_joints::writeJoints (memory &pmx, pmx_header &header, double mscale) {
	pmx.writelong(count);
	if (count > 0) {
		for (unsigned long i = 0; i < count; i++) {
			writePmxString(pmx, header.flags.enumencoding, data[i].jpn_name);
			writePmxString(pmx, header.flags.enumencoding, data[i].eng_name);
			pmx.writebyte((int)data[i].type);
			switch (data[i].type) {
				case jointTypes::sixDegFreedom1:
					writeIndex(pmx, header.flags.rbody_size, data[i].joint_6DOF1.parent);
					writeIndex(pmx, header.flags.rbody_size, data[i].joint_6DOF1.child);
					pmx.writefloat(data[i].joint_6DOF1.position.x * mscale);
					pmx.writefloat(data[i].joint_6DOF1.position.y * mscale);
					pmx.writefloat(data[i].joint_6DOF1.position.z * mscale);
					pmx.writefloat(data[i].joint_6DOF1.rotation.x);
					pmx.writefloat(data[i].joint_6DOF1.rotation.y);
					pmx.writefloat(data[i].joint_6DOF1.rotation.z);
					pmx.writefloat(data[i].joint_6DOF1.move_loLimit.x * mscale);
					pmx.writefloat(data[i].joint_6DOF1.move_loLimit.y * mscale);
					pmx.writefloat(data[i].joint_6DOF1.move_loLimit.z * mscale);
					pmx.writefloat(data[i].joint_6DOF1.move_upLimit.x * mscale);
					pmx.writefloat(data[i].joint_6DOF1.move_upLimit.y * mscale);
					pmx.writefloat(data[i].joint_6DOF1.move_upLimit.z * mscale);
					pmx.writefloat(data[i].joint_6DOF1.rotate_loLimit.x);
					pmx.writefloat(data[i].joint_6DOF1.rotate_loLimit.y);
					pmx.writefloat(data[i].joint_6DOF1.rotate_loLimit.z);
					pmx.writefloat(data[i].joint_6DOF1.rotate_upLimit.x);
					pmx.writefloat(data[i].joint_6DOF1.rotate_upLimit.y);
					pmx.writefloat(data[i].joint_6DOF1.rotate_upLimit.z);
					pmx.writefloat(data[i].joint_6DOF1.move_dampening.x);
					pmx.writefloat(data[i].joint_6DOF1.move_dampening.y);
					pmx.writefloat(data[i].joint_6DOF1.move_dampening.z);
					pmx.writefloat(data[i].joint_6DOF1.rotate_dampening.x);
					pmx.writefloat(data[i].joint_6DOF1.rotate_dampening.y);
					pmx.writefloat(data[i].joint_6DOF1.rotate_dampening.z);
					break;
				case jointTypes::sixDegFreedom2: break;
				case jointTypes::p2p: break;
				case jointTypes::hinge: break;
				case jointTypes::coneTwist: break;
				case jointTypes::slider: break;
				}
			}
		}
	return true;
	}
unsigned long pmx_joints::sizeOf (pmx_header &header) {
	unsigned long bSize = 4 + (9 * count);
	if (count > 0) {
		for (unsigned long i = 0; i < count; i++) {
			bSize += getPmxStringSize(header.flags.enumencoding, data[i].jpn_name);
			bSize += getPmxStringSize(header.flags.enumencoding, data[i].eng_name);
			switch (data[i].type) {
				case jointTypes::sixDegFreedom1: bSize += 96 + (header.flags.rbody_size * 2); break;
				case jointTypes::sixDegFreedom2: break;
				case jointTypes::p2p: break;
				case jointTypes::hinge: break;
				case jointTypes::coneTwist: break;
				case jointTypes::slider: break;
				}
			}
		}
	return bSize;
	}
void pmx_joints::free () {
	if (data != NULL) {
		delete[] data;
		data = NULL;
		}
	count = 0;
	}

std::string replaceFromStringFromList (std::string str,  unsigned long langFileCount, pmx_lang_str* &langArray) {
	std::string ustr = ucase(str);
	if (langFileCount > 0) { // from input list
		for (unsigned long i = 0; i < langFileCount; ++i) {
			//pmxlog::dbg() << "[" << ustr << "]\t[" << "[" << langArray[i].eng << "]" << std::endl;
			if (ustr == langArray[i].eng || ustr == langArray[i].jpn) {
				pmxlog::dbg() << "replaced:\t" << str << "\t:: " << langArray[i].jpn << std::endl;
				return langArray[i].jpn;
				}
			}
		}

	return str;
	}
