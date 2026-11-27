# Changelog

## 2.0.0 - 2026-11

Clean-up release. Same converter core, new front end, a long list of fixes.
Outputs were checked against 1.33 on 24 sample models (XPS binary and ascii,
.mesh, PMX, SMD, OBJ): geometry, UVs, normals and skinning are identical; the
files are now also structurally valid PMX (1.33 padded every file with zero
bytes past the joint table).

### UI
- FLTK dropped. Native Win32 UI drawn with a small built-in anti-aliased
  renderer: light, dark and follow-system themes, dark title bar, per-monitor
  DPI, keyboard navigation.
- All sound effects removed (the "wow" / 1-up / tada clips and the custom
  success message box).
- Queue of files with per-file status and stats; drop files *or folders* on
  the window or on the exe; conversion runs on a worker thread with a log
  panel, progress and cancel.
- Option descriptions inline instead of warning pop-ups.
- New: output folder, overwrite / number existing outputs, verbose log,
  "Open in PmxEditor when done" actually launches PmxEditor now (1.x saved the
  setting but never used it).
- Manifest no longer requests administrator rights (that also blocked drag
  and drop from a normal Explorer window).
- `pmxconv-cli.exe`: separate console build for batch use; accepts the 1.x
  `-MSCALE 1 -USELANG 1 ...` switches plus `--scale`, `--merge`, `-o DIR`...

### Conversion fixes
- Unicode paths: UTF-8 -> UTF-16 conversion corrupted every 2-byte sequence
  (accented Latin, Cyrillic, Greek ...), so such paths failed to open; no
  surrogate pair support. Re-converting onto an existing output failed
  silently for non-ASCII paths (CREATE_NEW).
- Reading PMX: extra UV channels left slot 0 unallocated (crash on any PMX
  with additional UVs); 1/2-byte bone/texture/material indices were not sign
  extended (-1 read as 255 / 65535); QDEF (PMX 2.1) vertices were not read.
- Writing PMX: morph table used an 8-bit loop counter (hang with > 255
  morphs); fixed-axis vectors were multiplied by the mesh scale; exact-size
  output; smallest index widths; weights packed losslessly into BDEF1/2/4.
- Remove Unused Bones: crashed on PMX input (bone morph array indexed
  backwards, IK links copied with the bone count), dropped every bone's flags,
  wrote tail.z into tail.x, deleted IK targets / links / append parents that
  kept bones still used. Rewritten.
- Reduce Vertex Weights: quantised every weight to 0.1 steps and treated
  every vertex as 4 influences (switch fall-through). Now drops influences
  under 10% and renormalises.
- Merge Inputs: skeleton was sized org+org (overflow when the second model had
  more bones), morph entries read from the wrong index, material morphs fell
  through into flip morphs, frames / rigid bodies / joints of the second
  model were not re-indexed. Rewritten; relative texture paths of the second
  model are rebased.
- Weld Vertices: the degenerate-triangle cleanup it ends with shrank the index
  list without touching the material ranges, shifting every material after
  the first removed face.
- OBJ: `v//n` corners were misread, negative vt/vn indices resolved against
  the vertex count, 5+ sided polygons triangulated wrongly, no bounds checks.
- SMD: off-by-one bone index check (write past the skeleton array).
- Leg IK built by the bone renamer could point at bones the model doesn't
  have (IK target -1 in the written file); such IK is now dropped with a
  warning. A pre-write validation pass also clamps out-of-range face, texture,
  parent and frame references.
- Display frames: converted models now get Root / 表情 / Bones frames so the
  bones show up in MMD's timeline without a trip through PmxEditor.
- settings.ini: values were upper-cased on load (paths came back as
  `C:\USERS\...`), relative paths were never detected, UTF-16 lang.ini was
  read into a 4-byte wchar_t outside Windows, and opening a locked file
  could stall for 10 s. Now plain UTF-8 key=value.
- Misc: `p3::cross` was wrong, vertex colours from .ascii had G/B swapped,
  several `size_t` ->
  `unsigned long` truncations that broke `npos` checks on 64-bit Windows.
- All file readers are bounds checked: truncated or corrupt files fail with a
  message instead of reading past the buffer (fuzzed with ASan/UBSan).

### Project
- Split the 9.5k-line `pmx_mesh.cpp` into format / ops / merge / per-importer
  files; removed the dead 1.x `writePMX` path (~1.5k lines), the unfinished
  Source MDL importer (moved to `attic/`), sound headers, FLTK files and
  build artefacts.
- Core is portable C++17 (std::filesystem, no Win32 outside `platform.cpp`);
  builds with MinGW-w64, CMake (VS / MinGW) and on Linux for testing.
- `tests/run_tests.py` and `tools/pmxcheck.py` (independent PMX validator).

## 1.x history (from the old main.cpp)

```
1.33 - [2022-02-19]
removed the WOW sound effect
separated a few headers into .h and .cpp files
cleaned up alot of the compiler warnings
added reading class for yokes yobj to read rumble roses xx models
_____________________________________________________________________________
1.25
A bug was discovered when converting XPS models with multiple UV's ends up
I had setup my arrays incorrectly so a hard crash would occur if any models
had additional UV's

I patched it i believe for both XPS binaries and ascii files however the
code is soo messy, who knows lol

I also learnt that the extra UV channels in MMD are not actually useless,
they are used for UV animations, but sadly not the materials.

Seems like supporting multiple UV's from XPS is sort of pointless as XPS
uses them for materials, and this cannot be cleanly ported to MMD..

hrmm..
_____________________________________________________________________________
1.26
wrote up a wavefront obj importer, that was annoying!
ended up adding more code to my stringArray class to add filterstring like i
had in 3dsmax maxscript

filterstring now populates the string array based on a delimiter
the delimiter is supplied as a string so each char in the string acts as a
token for the delimiting which is great.

the obj importer I wrote had many issues, so I'm not sure how stable it is??

Since the triangles had to be read per face I ended up actually writing the
vertex welding function, but its not complete.

It will weld vertices, and write new face indices however the vertex morphs
are NOT taken into account.

It works well enough for obj files but I'll need to focus on SMD importing
and completing the vertex welding function later.
_____________________________________________________________________________
1.27
Had issues handling unicode paths, discovered the fstream doesnt work under
windows without using Microsoft's VC Standard Library
Solutions were hackish mostly going into using fopen most the time anyways..

asked on xentax discord, Kane suggested using CreateFileW, which I believe
is for windows anyway so I decided to go that route.

performance seems the same, and so far no negative impact to operation

so as of no fstream is removed, or atleast needs to be removed
_____________________________________________________________________________
1.28
cleaned up some of the code in main, there was a file type test in 3 places
so i removed the redundancy as well moved the filename processing into
a single function so that I could call it within the but callback

also made tweaks to the windows file selector so that it would allow multi
file select. This presented some problems as it returns a char buffer of 260
chars and the files are sectioned by a NULL character '0'

a few issues i'm curious about like what happens when i go past the buffer?

I certainly don't have any checked in place lol

and he null causes issues when casting to a string :\

So I have hacked together some code to just transfer the bytes into then
string and then chop it up into an array

Eventually settled on the files being delimited with a quote like;
"file1" "file3" etc

So now that files can be multi selected I've also added a new toggle for
merging files.

Currently working on writing a function that will merge to pmx classes
_____________________________________________________________________________
1.29
Added two more features to help with project management,
1.) Repair File Paths
	Will search string table in PMX and check each path
	If file is no found then a search begins
	A Text file containing known search paths will search each path
	and its sub folder to find the missing file.
	When files are located, where possible the path will be saved
	relative to the PMX's location
2.) Copy Textures to Path
	Reads the PMX string table and if file is found its path and file are
	copied to a new destination that is set by the user
	When feature is enabled outputting of a PMX is disabled in favor of
	just only copying files. A message box will prompt the user of this
	behavior. The the feature will also toggle off after single use to
	no confuse user trying to do model conversions

Tweaked the user options class, noticed that on startup certain ini files
are not created prior to the app launching which disrupts the open text
buttons. So lazily I snipped the code from the export and copied it to
the end of the import function. This is not really proper and causes
redundancies but was a quick fix. The user settings import code should be
re looked at and maybe even written at some time.

received a report from 'https://www.deviantart.com/somebody418'
apparently 2 DMC models were causing a crash

I debugged and found that one crash was caused cause I assumed that
if there was a render group that were was always 3 Underscores that
followed. So i tried to add additional checks to prevent reading for
underscores that aren't there

second issue was that I didnt have a solid understanding of how
tangents were defined, and actually I still don't

found this struct on the old tombraider forums
https://www.tombraiderforums.com/showthread.php?t=202655&page=2

so added the corrections, but not sure how solid this will carry over
cause I don't have a library of mesh versions to test against
-----------------------------------------------------------------
				//Skeleton:
				Int32 BoneCount;

				Bone * BoneCount
				{
					Byte NameLength;
					String Name; //NameLength
					Int32 Parent;
					Single Position.X;
					Single Position.Y;
					Single Position.Z;
				}

				//Mesh:
				Int32 GroupCount;

				Group * GroupCount
				{
					Byte NameLength;
					String Name;//NameLength

					Int32 UVCount;
					Int32 MatCount;

					Material * MatCount
					{
						Byte NameLength
						String Name; //NameLength
						Int32 UVIndex;
					}

					Int32 PointCount;

					Points * PointCount
					{
						Single Position.X;
						Single Position.Y;
						Single Position.Z;

						Single Normal.X;
						Single Normal.Y;
						Single Normal.Z;

						Byte Color.R;
						Byte Color.G;
						Byte Color.B;
						Byte Color.A;

						UV * UVCount
						{
							Single UV.U;
							Single UV.V;
						}

						UV * UVCount
						{
							Single Tangent.X;
							Single Tangent.Y;
							Single Tangent.Z;
							Single Tangent.W;
						}

						if (BoneCount > 0)
						{
							Weight.BoneIndex * 4
							{
								Int16 Weight.BoneIndex;
							}

							Weight.Weight * 4
							{
								Single Weight.BoneWeight;
							}
						}
					}

					Int32 TriCount;

					Triangle * TriCount
					{
						Int32 Triangle.Point0
						Int32 Triangle.Point1
						Int32 Triangle.Point2
					}
				}
------------------------------------------------------------------
_____________________________________________________________________________
1.30
forced the text encoding flag to utf16 on file write. Not sure its working as
sometimes a file is still in utf8 for some reason... hrm

    tweaked vertex weld, to hopefully adjust for weights now

    lol apparently the user prompt on completion got removed, so i added it back :P

texture copy didn't work with more testing, really dont get it... :/
so thats broke as of now lol

MarKreations on deviantart discovered that some obj files converted empty
Looked into it and the way the text is encoded was slightly different...

Apparently Linux uses 0x0D Mac uses 0x0A and windows uses both 0x0A0D

so the way I was parsing lines was bad and it wasn't reading the each line
right.. :\
created a new function called readline() to specifically deal with the issue
but I haven't done any extensive testing yet

added new class to read .3DS files, however still need to allocate the 3ds
data into the pmx struct

to summarize, 3ds, dae support half ass complete, smd, obj are broken!

March 21, 2020
been awhile, came back to it and tried to debug the null faces, fixed that
also discovered that the .ascii importer was broken because the readline
function was added, seems all previous files using it are not functioning
not entirely sure what depends on it?


May 15, 2020
reading of XPS files kept failing, so just used what john zero wrote for his
https://github.com/johnzero7/XNALaraMesh

Basically he checks the version number, while I was attempting to verify
data in the vertex to predict the vertex stride and thus type..
however that appears to no longer be stable.

Made it so if the japan leg bones are present then it'll create an
IK chain hopefully compatible with MMD's motion files

Feature was a feature I long put off, but clearly still much in
demand;
https://www.deviantart.com/junk-hoes/status-update/20639105

removed the discord link, replace with email re-direct instead..
MikuMikuPortEmporium has been a huge disappoint, very seldom does
anyone join who are into porting, or have a porting issue.

Most of the new members join, maybe ask a question then never post again
_____________________________________________________________________________
1.32
Aug 18, 2020
Followed up on the errors reported by Nik-2213, basically my old way of detecting
XPS version was faulty and I had switched over to John's version control test.
Apparently I had forgot to switch over the tangent test to a version test so
some files would crash. corrected now

Replaced the completion dialog prompt with a more positive sound effect and icon as
suggested by amonberserker

Replaced Contact Me Link with 'Click To Watch Guide' which redirects to my youtube
video on usage. Hopefully this will reduce alot of silly questions on how to use this
```
