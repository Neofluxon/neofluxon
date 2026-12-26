# Neofluxon

Neofluxon is a [Free Software](https://www.gnu.org/philosophy/free-sw.html)
desktop application for photography workflow and digital asset management.

![Neofluxon desktop application](packaging/screenshot.png)

The project is in early development, and features
and functionality are still developed.

**Current release:** 0.4.0

**License:** GNU General Public License, Version 3

**Website:** [https://neofluxon.com](https://neofluxon.com)

## Supported platforms

- GNU/Linux
- Windows

## Current features

### Photo Browsing and Viewing

- Browse photos from the file system and libraries.
- Scan directories individually or recursively.
- Supported image formats:
  - RAW: Canon CR2 and CR3, Nikon NEF, Fujifilm RAF, and Adobe DNG.
  - Raster: JPEG (JPG/JPEG) and PNG.
- View thumbnails in a grid or filmstrip, with a large preview in filmstrip mode.
- Browse file system sources in a right-side panel,
  including folder tree, locations list, and storage list.

### Metadata

- View EXIF, IPTC, and XMP metadata in the metadata panel.
- Support for XMP sidecar files
- Edit IPTC metadata and update XMP
  sidecars when metadata changes.
- Apply bulk metadata during import.
- Search & assign, and manage hierarchical keywords.
- Import and export keyword hierarchies

### Library Management

- Create, rename, delete, and switch between libraries
  within the same application instance.
- Import folders into a library.
- Browse library contents using folder,
  date, and equipment (camera/lens) tree views.

### Photo Organization and Search

- Sort photos by name, date taken, file size, favorite, and rating.
- Filter photos by RAW, JPEG, PNG, favorite, and rating.
- Search library photos by text and criteria.
- Mark photos as favorites.
- Rate photos using a 0–5 star rating system.

### Project Management and Workflow

- Create and manage projects.
- Create project folders with names and descriptions.
- Import photo folders into projects.
- Cull project photos using favorites, ratings, pick, and reject.
- Archive projects by indexing their photos into a selected
  library, using move or in-place modes.

### Performance and Usability

- Three-level image caching: display cache,
  memory cache, and disk cache.
- Multi-threaded background image decoding.
- Keyboard shortcuts for browsing, search,
  filters, ratings, favorites, metadata, and sorting.


## Build from source

### Requirements

- CMake 3.31 or newer.
- A C++ compiler with C++26 support.
- Qt 6: Core, Gui, and Widgets
- Development libraries and dependences:
   - LibRaw,
   - libjpeg-turbo,
   - Exiv2,
   - Zlib,
   - libpng,
   - SQLite3
   - stb
   - inih / INIReader
   - pkg-config

## Build and Install

Install the required development packages for the target platform, then configure and build:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
cmake --install build
```

## Documentation

The user guide is written in LaTeX in `doc/Neofluxon_User_Guide.tex`.
To generate PDF, install a LaTeX distribution that provides `pdflatex`,
then run:

```sh
cmake -S . -B build -DNEOFLUXON_DOCUMENTATION=ON
cmake --build build --parallel
```

The PDF is generated at
`build/doc/Neofluxon_User_Guide-<version>.pdf` and is included when the
application is installed. Documentation generation is disabled by default.

## Planned features

The project is currently focused on building its digital
asset management (DAM) foundation.

### Planned Features Before Version 1.0

- Application stabilization.
- Improvements to existing features.
- Duplicate detection during import.
- Detection of connected storage devices, such as phones.
- Improved browsing of slow storage devices,
  such as phones and other external storage.
- Improved importing from slow storage devices.
- Improved photo import workflow.
- Performance improvements.
- Improved reliability and data integrity.
- Enhanced photo safety and protection of original files.
- UI refinement and design improvements.
- Other minor features and improvements as needed.

### After Version 1.0

Development will continue with new features,
including basic non-destructive photo editing.

## Technical overview

Neofluxon is written in C++ with Qt. Its core is implemented in C++,
 independent of any GUI framework, while the desktop interface is built with Qt.

## License

Neofluxon is [Free Software](https://www.gnu.org/philosophy/free-sw.html),
released under the [GNU General Public License, version 3 or (at your option)
any later version](https://www.gnu.org/licenses/gpl-3.0.html). See
[LICENSE](LICENSE).
