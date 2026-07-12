# CityDomainPreprocessor

Interactive 3D terrain tool (OpenGL/GLUT) that creates input data for
atmospheric boundary layer (ABL) / urban microclimate CFD modeling. It lets
you position and rotate a rectangular sub-domain over a height map and
export it (heights + thermal-area colour/marker) as `boundary.dat`. This is
a preprocessor, not just a viewer — the ABL solver runs separately and
consumes the exported file.

<img width="1280" height="688" alt="image" src="https://github.com/user-attachments/assets/2d6189c1-b032-4038-bb48-7866b0da2284" />


## What it does

1. Loads from the `in/` folder:
   - `zzz.asc` — a height map with 50 m horizontal spacing (plain text: a
     6-line header, then `NX*NY` values);
   - `sat.png` — a satellite photo of the same area (true colour);
   - `temp.png` — a thermal-area source image: each pixel's colour encodes
     membership in one of `mark_num` areas (e.g. city vs. river — a river's
     temperature doesn't vary over the day the way a city surface's does).
     Colours are matched against a fixed binary RGB palette (see
     `get_coarse_mesh()` in `domain_mesh.cpp`).
2. Builds a coarse `NX_C x NY_C` grid that sits on the height map as a
   rotated rectangle — this is the computational domain. You can move the
   camera, rotate the domain, and adjust the vertical scale interactively.
3. On `Space`, writes `boundary.dat`: coordinates, height, and colour for
   every point along the domain's lower boundary.

A sample `boundary.dat` is included in `out/`. That folder can also hold
`out/GROUND` and `out/ZCASE1-1.CSV` for an older solver input format, via
`export_z_map()` in `file_io.cpp` — currently not called from `main.cpp`.

## Controls

| Key / action | Effect |
|---|---|
| `1` / `2` | fine-overlay texture: satellite / thermal areas |
| `r` | toggle the full-resolution relief overlay |
| `.` / `,` | rotate the computational domain |
| `[` / `]` | decrease / increase vertical scale |
| `W`/`S`, `A`/`D` | camera forward/back, strafe left/right |
| `Q`/`E` | camera up/down |
| mouse drag | orbit the camera |
| `Space` | save `boundary.dat` |

Domain size and resolution are set by the `NX_C`, `NY_C`, `dx_c`, `dy_c`
constants in `globals.h`/`globals.cpp` (requires a rebuild to change).

## Building

### Requirements
- a C++ compiler (g++/MinGW or any gcc-compatible toolchain);
- GLUT (freeglut) and libpng (headers + libraries).

Linux: `apt-get install freeglut3-dev libpng-dev`, then `make`.

Windows (MSYS2/MinGW64):
```sh
pacman -S mingw-w64-x86_64-freeglut mingw-w64-x86_64-libpng
g++ -O2 -o CityDomainPreprocessor.exe main.cpp globals.cpp domain_mesh.cpp file_io.cpp render.cpp \
    -lfreeglut -lopengl32 -lglu32 -lpng
```
Run it from the project root — it reads `in/...` as a relative path.

A Qt Creator project is also included (`CityDomainPreprocessor.pro`, uses
`qmake`).

## Source layout

| File | Purpose |
|---|---|
| `main.cpp` | entry point, input handling (`kb`, `m_m`, `m_d`), setup (`init`), `boundary.dat` export (`save_file`) |
| `globals.h/.cpp` | shared state: camera, height grids, domain parameters |
| `domain_mesh.h/.cpp` | builds the rotated coarse domain grid over the height map (`get_coarse_mesh`), smoothing (`filter`) |
| `file_io.h/.cpp` | loads the `.asc` height map and PNG textures; exports the older solver input format (`export_z_map`, currently unused) |
| `render.h/.cpp` | scene rendering and the 2D HUD (status, key hints, thermal-area marker legend) |

Screenshots are in `screenshots/`.
