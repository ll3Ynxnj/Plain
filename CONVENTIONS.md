# Coding conventions

New code in Plain follows these rules. Older code does not follow all of them:
leave it as it is unless the change is about that code, since renaming breaks
the projects that use Plain.

## Dependencies stay inside

Projects that use Plain must not need to know which libraries it is built on.

- Public headers of `core` do not include headers of OpenCV, GLUT, FreeType or
  an OS, and do not have their types in signatures. Pass Plain's own types
- Code that needs a library lives in the directory of that library
  (`plain/opencv/`, `plain/glut/`, `plain/freetype/`)

- Enums that projects choose from name what they get (`Cascade`, `CUDA`), not
  the library that does it (`OpenCV`, `GLUT`). Where a platform has only one
  choice, do not ask for it

Some of the present API still breaks this rule. Do not add to it.

## Names

| What | Rule | Example |
|---|---|---|
| Class | `PLA` + three letters for its kind + name | `PLAOBJImage`, `PLALYRLabel` |
| Basic type, enum | `PLA` + name | `PLAVec3f`, `PLAImageType` |
| Implementation on a library | `PLA` + library, not shortened + name | `PLAOpenCVFontRasterizer` |
| Implementation on an OS or its API | `PLA` + OS or API + name | `PLAIOSCanvasView`, `PLAMTLCanvasRenderer` |
| Interface | `I` + the name it would have | `IPLATileLayerDataSource` |
| C struct | `PLA` + name | `PLACanvasImage` |
| Member, argument, constant | `_name`, `aName`, `kPLAName` | `_fontSize`, `aFontSize`, `kPLAColorWhite` |
| Macro, CMake variable | `PLA_NAME` | `PLA_ERROR_ISSUE` |

Fields of plain structs have no underscore (`PLAFontMetrics::lineHeight`).

Kinds: `OBJ` object, `AGT` agent, `LYR` layer, `TML` timeline, `IPT` input,
`PRM` primitive, `DCD` decoder, `LIB` library, `CVS` canvas.

- Enums are `enum class` on `PLAInt`, and end with `kNumberOfItems` and
  `None = kPLAIntUndefined`
- Objects are made with `static Create(...)`
- `namespace Plain` (`plain/plain.h`) is the entrance for projects that use
  Plain. Code inside Plain does not use it

## Files

- One main type in each file, and the file has its name. Small types that only
  serve it may share the file
- `.hpp` for headers that need a C++ compiler, also when they declare
  Objective-C classes. `.h` for headers that C, Objective-C and Swift can read.
  `plain.h` and `PLAGLUT.h` are older and stay as they are
- `.cpp` for C++, `.mm` for Objective-C++
- Headers are in `include/plain/<part>/` and sources in `src/plain/<part>/`,
  with the same directories below. `canvas/` and `ios/` have their own
  `include/plain/<part>/` and `src/`
- Include Plain's headers as `"plain/..."`, never with a relative path
- Start with `// Copyright (c) <year>. CLAYWORK LLC. All rights reserved.`
- The include guard is `PLAIN_` + file name: `PLAIN_PLAOBJIMAGE_HPP`

## Style

- Indent with 2 spaces, no tabs. Keep lines within about 80 columns
- The brace of a type or a function goes on its own line. For `if`, `for` and
  the like, do as the file does
- `Type *name`, `const Type &aName`
- Write comments in English. Describe public types and functions with `///`
  where the name does not say enough

## CMake

- A library target is `plain_` + the name of its directory, with an alias to
  link it by: `plain_core` and `Plain::Core`. The whole is `Plain`
- Projects that use Plain link `Plain`. Apps that need only the canvas view for
  iOS link `Plain::IOS`
- Tests are in `test/`, and their targets end with `_test`: `plain_test`,
  `plain_canvas_test`
- Link and include as `PRIVATE`. Use `PUBLIC` only when a public header needs
  it, and `INTERFACE` when only the users of the target do
- Link targets (`OpenGL::GL`) rather than variables (`${OPENGL_LIBRARIES}`)
  where the package has them
