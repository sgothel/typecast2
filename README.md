# Typecast2 - C++ Library for OpenType Fonts

[Original document location](https://jausoft.com/cgit/typecast2.git/about/).

## Git Repository
This project's canonical repositories is hosted on [Gothel Software](https://jausoft.com/cgit/typecast2.git/).

## Introduction
*Typecast2* is a C++ library for the handling of OpenType fonts.

It is derived from David Schweinsberg's [Typecast](http://dcsch.github.io/typecast/) Java library.

[JogAmp](https://jogamp.org/) utilizes *Typecast* since 2011-04-01 and maintains a [jogl\_patches branch](https://jogamp.org/cgit/typecast.git/log/?h=jogl\_patches),
which is the base of this derivative.

Primary objective is to add font rendering to [Gamp](https://jausoft.com/cgit/gamp.git/about/),
exposing fully featured [Graph/GraphUI](https://jausoft.com/blog/tag/graph_type_rendering/)
for native targets *and* within the browser via [WebAssembly](https://webassembly.org/).

*Typecast2* uses [jaulib](https://jausoft.com/cgit/jaulib.git/about/) for general purpose functionality, e.g.:
- [IO Utilities](https://jausoft.com/projects/jaulib/build/documentation/cpp/html/group__IOUtils.html)
- [File Utilities](https://jausoft.com/projects/jaulib/build/documentation/cpp/html/group__FileUtils.html)
- [jau::cfmt](https://jausoft.com/projects/jaulib/build/documentation/cpp/html/group__StringCFormat.html#jau_cfmt_header)
- [jau::utf](https://jausoft.com/projects/jaulib/build/documentation/cpp/html/group__UTFUtils.html)

## Typecast2 Overview

### API Documentation
* [C++ API Doc](https://jausoft.com/projects/typecast2/build/documentation/cpp/html/index.html)
  * [Font](https://jausoft.com/projects/typecast2/build/documentation/cpp/html/classjau_1_1font_1_1typecast2_1_1Font.html#details)
  * [Glyph](https://jausoft.com/projects/typecast2/build/documentation/cpp/html/classjau_1_1font_1_1typecast2_1_1Glyph.html#details)

### File Formats

OpenType fonts come in a small range of file format flavours. *Typecast* supports
the following:

* ttf - The basic TrueType font file
* otf - Essentially the same as ttf, but usually contain a PostScript
  outline rather than a TrueType outline *incomplete*
* ttc - TrueType Collection file. This is a collection of fonts that share
  some common tables. Often utilised by far eastern fonts to make more
  efficient use of shared components
* dfont - A Macintosh Font Suitcase resource file, with the resources in
  the data fork - as utilised by MacOS X *incomplete*

### Export Formats

* svg - Scalable Vector Graphics font data *incomplete*

### Outlines

Outline support includes both TrueType and PostScript Charstring Type 2 outlines.

### Advanced Typographic Tables

Partial support is in place for the Advanced Typographic Tables, specifically
the GPOS and GSUB tables.

## C++ Requirements
See [jaulib C++ Minimum Requirements](https://jausoft.com/cgit/jaulib.git/about/README.md#cpp_min_req).
- C++20 is the minimum requirement
- C++23 is the default for current relases, while C++20 is still supported.

## Supported Platforms
See [jaulib supported platforms](https://jausoft.com/cgit/jaulib.git/about/README.md#sup_platforms).

- C++20 or better, see [jaulib C++ Minimum Requirements](https://jausoft.com/cgit/jaulib.git/about/README.md#cpp_min_req).
- [SDL2 library](https://www.libsdl.org/) is supported
- [emscripten](https://emscripten.org/) for [WebAssembly](https://webassembly.org/) (*optional*)

## Building Binaries
See [jaulib build](https://jausoft.com/cgit/jaulib.git/about/README.md#build).

It is advised to include this library into your main project like `jaulib`, e.g. as a git-submodule.

Then add *typecast2/include/* to your C++ include-path and also add the C++ source files
under *typecast2/src/* into your build recipe.

### Build Dependencies
See [jaulib](https://jausoft.com/cgit/jaulib.git/about/README.md#build).

- [jaulib](https://jausoft.com/cgit/jaulib.git/about/) *parallel to parent*
- [emscripten](https://emscripten.org/) for [WebAssembly](https://webassembly.org/) (*optional*)

#### Build preparations

~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~{.sh}
git clone --recurse-submodules git://jausoft.com/srv/scm/jaulib.git
git clone --recurse-submodules git://jausoft.com/srv/scm/typecast2.git
cd typecast2
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#### CMake Build via Presets
See [jaulib CMake build presets](https://jausoft.com/cgit/jaulib.git/about/README.md#cmake_presets_optional) ...

## Support & Sponsorship
*Typecast2* is lead by [Gothel Software](https://jausoft.com/).

If you like to utilize *Typecast2* in a commercial setting,
please contact [Gothel Software](https://jausoft.com/) to setup a potential support contract
or *just* help to fund the ongoing effort.

## Common issues
*Bugtracker etc to be setup at a later stage*.

