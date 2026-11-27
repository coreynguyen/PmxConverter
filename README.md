# PMX Converter

Convert XNALara / XPS models to MikuMikuDance (PMX). Batch, drag and drop,
light and dark themes. A single Windows exe with no dependencies.

![PMX Converter, dark theme, after a batch conversion](docs/screenshots/dark-converted.png)

| | |
|---|---|
| ![Light theme, Bones options](docs/screenshots/light-bones.png) | ![Dark theme, Output options](docs/screenshots/dark-output.png) |

## Features

- **Inputs:** `.xps` / `.mesh` (binary XPS, all known versions), `.mesh.ascii`,
  `.pmx`, `.obj`, `.smd`, `.3ds`, `.yobj` (partial) and `.sge`.
- **Output:** `<name>_new.pmx` next to the source or in a folder you pick.
  With merge on, everything goes into one `<first>_merged.pmx`.
- **Bone renaming:** English XPS bone names become the Japanese names MMD
  motions expect, and leg IK is added. The table is `lang.ini`; edit it from
  the app.
- **Cleanup:** remove unused bones, weld vertices, drop weak vertex weights,
  skip hidden meshes, flip V.
- **Textures:** repair missing texture paths from a list of search folders,
  or just collect every texture a model uses into one folder.
- **Display frames:** converted models get display frames, so their bones show
  up in MMD's timeline straight away.
- **Batch:** drop files or whole folders on the window or on the exe. The
  conversion runs in the background with a log, and you can cancel it.
- **CLI:** `pmxconv-cli.exe` for batch files. The 1.x switches still work.

## Download

Get the latest build from [Releases](https://github.com/coreynguyen/PmxConverter/releases).
Unzip it and keep `lang.ini` next to `pmxconv.exe`.

### Legacy 1.x builds

The old FLTK builds, kept for reference. Version 2.0 replaces them all.

| version | link | notes |
|---|---|---|
| 1.32 | [mega.nz](https://mega.nz/file/A6pjFDYS#9SeYVA4QS3GTER3FX3Q7DhWEsg_DYpJR95TF_i8mPMk) | last 1.x release |
| 1.31 | [mega.nz](https://mega.nz/file/d2gXRQxC#wTArGfVtACkBFTnzHvhOH7GAKCDlE27oCoFClO4KO3o) | |
| 1.30 | [mega.nz](https://mega.nz/#!drAl0YTL!qiGV0EHPuOCi3CI9_yg42GbcXbLCoiLhhjIX17YxFQU) | |
| 1.29 | [mega.nz](https://mega.nz/#!FnomCA7b!1LsPLWI21ukPyjJkiB4okE7WLYg0fsfmGjQJ8T7IRys) | |
| 1.28 | [mega.nz](https://mega.nz/#!cipQAK4S!MYKPIKyJfZ-WVHcNkk2Vfr8RwblRX902WWAWPZX2Ccc) | |
| 1.27 | [mega.nz](https://mega.nz/#!w6pBUQBK!Ai6WKMGZ3a6KN-JqValIlN5SXjRDrYQnnADjrsE3yPI) | |
| 1.26 | [mega.nz](https://mega.nz/#!QrBgyQCC!EnpsunlYx84duf1TB4IaHzzrdBf-zDeCC9fQQMNwnS4) | |
| 1.24 | [mega.nz](https://mega.nz/#!8rZVgAhY!LhotTAKUMd3S5IMmLPCgQBYUxMSK2VjbwUUTxTUb9hY) | first GUI version |
| 1.00 | [mediafire](https://www.mediafire.com/file/h94hj1ate1atb4k/pmxconv.zip/file) | command line only, no GUI |

## Video guide

- Current: https://youtu.be/ISYab0a95iE
- Old / obsolete: https://youtu.be/avQgxEt3TiA, https://youtu.be/FGmVBcbv1Us

## Usage

1. Drop `.xps` / `.mesh` / `.mesh.ascii` files, or a folder of them, onto the
   window. Dropping them on `pmxconv.exe` converts straight away.
2. Pick your options on the Mesh, Bones, Textures and Output tabs.
3. Click **Convert**. Double-click a finished row to show the PMX in Explorer.

Keys: `Ctrl+O` add, `Del` remove, `Ctrl+A` select all, `F5` convert,
`Esc` cancel, `Tab` / `Space` move between and toggle controls.

### Command line

```
pmxconv-cli [options] file [file ...]
  -o, --out DIR        --scale N           --rename-bones    --cull-bones
  --reduce-weights     --weld              --hide-meshes     --flip-uv
  --fix-paths          --merge             --copy-textures DIR
  --lang FILE          --paths FILE        --no-overwrite    --no-settings
  -v / -q
```

1.x switches (`-MSCALE 1.5 -USELANG 1 -CULLBONES 1 ...`) still work. The exit
code is non-zero if any file failed.

### Settings

These files sit next to the exe:

- `settings.ini`: options, UTF-8 `KEY=value`.
- `lang.ini`: bone name table, `Japanese<TAB>English` per line. UTF-8,
  UTF-16 and Shift-JIS are all accepted.
- `paths.ini`: texture search folders, one per line. Sub-folders are searched
  too.

## Building

No third-party libraries, only system DLLs. C++17.

```sh
# MinGW-w64 (MSYS2, or cross from Linux with CROSS=x86_64-w64-mingw32-)
make                     # build/pmxconv.exe, build/pmxconv-cli.exe

# CMake / Visual Studio
cmake -B out -A x64
cmake --build out --config Release

# tests (POSIX build of the CLI + python3)
make cli-native && make check
```

### Layout

```
src/core/   converter, portable C++17; only platform.cpp touches the OS
src/app/    job driver + pmxconv-cli
src/gui/    Win32 front end: built-in anti-aliased renderer, themes, DPI
res/        icon, manifest, version info
data/       lang.ini
tests/      regression tests (generated OBJ cases, optional model corpus)
tools/      pmxcheck.py (independent PMX validator), pmxdiff.py
attic/      unfinished Source MDL importer (not built)
```

Version 2.0 replaced the FLTK front end with native Win32. It also fixed a
long list of converter bugs: Unicode paths, PMX reading, bone culling, merge,
weights, OBJ faces and more. See [CHANGELOG.md](CHANGELOG.md).

## Feedback

Open an [issue](https://github.com/coreynguyen/PmxConverter/issues). If a
specific model fails, include a link to it.

## Why this exists, and a note on XPS

I wrote this to help people move their models out of XNALara and into
MikuMikuDance. Soon after, Blender became the tool everyone used, and the MMD
community has shrunk since. The converter is still here for anyone who has
XPS models to rescue.

> Xna Posing Studio (XPS) is a lie! It is an infectious program which steals
> users' private information and is created by a person willing to steal and
> con users.
>
> Everyone please stop using XPS and stop distributing models in XPS format!
>
> I go into depth talking about this issue in my YouTube video:
> https://www.youtube.com/watch?v=j3uxtHlbDjA
>
> If you need a 3D program please try out these other free programs which are
> written by trusted authors:
>
> - Blender: https://www.blender.org/download/
> - Noesis: https://richwhitehouse.com/index.php?content=inc_projects.php
>
> Models should be shared using either glTF, or FBX if you have to. They are
> an industry standard and preserve all your model and material data.
>
> -Corey

## Credits

- Corey Nguyen (mariokart64n): author.
- johnzero7: XPS format notes (XNALaraMesh).
- yumetodo: Windows Unicode notes.
- junkoenoshima: 1.x beta testing.

## License

Public domain, under [The Unlicense](UNLICENSE).
