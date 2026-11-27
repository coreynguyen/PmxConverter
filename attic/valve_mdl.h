#ifndef VALVE_MDL_H
#define VALVE_MDL_H

#include <string>
#include "helper.h"

struct mstudiobone_t {
	std::string name;   		// bone name for symbolic links
	int parent;     			// parent bone
	int flags;      			// ??
	int bonecontroller[6];		// bone controller index, -1 == none
	p3 value;					// default DoF values
	p3 scale;					// scale for delta DoF values
	};

#endif // VALVE_MDL_H
