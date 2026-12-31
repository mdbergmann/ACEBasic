Maggie 3D Submodule for ACE BASIC
=================================

Binding for maggie.library, the 3D library for the Vampire's Maggie
texture mapping unit (V4: hardware, V2: software renderer inside the
library).

  https://github.com/RMortenB/MaggieLibrary


Files
-----

  bmaps/maggie.bmap            43 functions (d/a register parameters)
  include/submods/Maggie3D.h   constants, structs, declarations
  submods/maggie/maggie.b      module: MaggieOpen/MaggieClose, SUBs for the
                               10 functions with FPU register
                               parameters, matrix helpers
  submods/maggie/maggie.o      the compiled module
  submods/maggie/test_maggie.b test, draws nothing
  examples/gfx/maggie_cube.b   cube, immediate mode, sprites
  examples/gfx/maggie_depth.b  two intersecting cubes, depth buffer

All 53 library functions are callable.

Requires ACE 3.0.1 or later: the matrix helpers use SIN and COS inside
the module, and a program built with ACE 3.0.0 hangs in them unless it
uses trigonometry itself.


Status
------

Tested on a Vampire V4 FireBird with maggie.library 1.30 (the version
shipped in SAGADriver 3.4) and ACE 3.0.1: test_maggie passes with 58
assertions. In a 320x240 window maggie_cube runs at about 140 frames
per second and maggie_depth at about 110.

Not run yet: 16 bit targets, MaggieScissor, the UP triangle and polygon
calls, MaggieDrawSprites, MaggieTexCoord3, the single attribute uploads,
mipmaps and blend modes.


Known issues with maggie.library 1.30
-------------------------------------

These are in the library, not in the binding. The upstream source has
fixes for all of them in later versions.

  - Immediate mode (MaggieBegin/MaggieVertex/MaggieEnd) draws nearly black: the
    vertex intensity is stored with 8 instead of 16 bits.
  - In some runs a texture is sampled with a zigzag, every other row of
    4x4 blocks shifted. It depends on where the library's texture
    memory lands, so it changes from run to run of the same program.
  - Handles and texture sizes are not range-checked. Only pass handles
    the library returned and texture sizes 5 to 10.
  - MaggieUploadVertexBuffer rewrites the vertex data it is given.


Usage
-----

  REM #using ace:submods/maggie/maggie.o
  #include <submods/Maggie3D.h>

  IF MaggieOpen = 0 THEN
    PRINT "maggie.library not available"
    STOP
  END IF
  LIBRARY "maggie.library"

  vBuf% = MaggieAllocateVertexBuffer(3)
  MaggieUploadVertexBuffer(vBuf%, vtxMem, 0, 3)
  ...
  MaggieBeginScene
  MaggieSetScreenMemory(frameAddr, 640, 480)
  MaggieSetLightPosition(0, 0.0, 10.0, -5.0)
  MaggieSetVertexBuffer(vBuf%)
  MaggieDrawTriangles(0, 3)
  MaggieEndScene
  ...
  MaggieFreeVertexBuffer(vBuf%)
  LIBRARY CLOSE "maggie.library"
  MaggieClose

Two opens are needed because there are two kinds of call:

  - LIBRARY "maggie.library" serves the 43 functions declared with
    DECLARE FUNCTION. It exits the program if the library is missing.
  - MaggieOpen serves the 10 SUBs in maggie.o (MaggieVertex, MaggieNormal,
    MaggieTexCoord, MaggieTexCoord3, MaggieSetLightPosition,
    MaggieSetLightDirection, MaggieSetLightCone, MaggieSetLightAttenuation,
    MaggieDrawSprites, MaggieDrawSpritesUP). It returns 0 if the library is
    missing, so call it first as the availability check. A SUB called
    without MaggieOpen does nothing.

Matrices
--------

MaggieSetWorldMatrix, MaggieSetViewMatrix and MaggieSetPerspectiveMatrix take
the address of 16 SINGLEs. The module has helpers that fill them:

  DECLARE STRUCT MaggieMat4 world
  DECLARE STRUCT MaggieMat4 rot
  DECLARE STRUCT MaggieMat4 move
  DECLARE STRUCT MaggieMat4 proj

  MaggieMatRotateY(rot, angle)                 ' radians
  MaggieMatTranslate(move, 0.0, 0.0, 4.0)
  MaggieMatMul(world, move, rot)               ' rotate, then move
  MaggieMatPerspective(proj, 60.0, 240.0 / 320.0, 0.1, 50.0)
  MaggieSetWorldMatrix(world)
  MaggieSetPerspectiveMatrix(proj)

  MaggieMatIdentity(m)
  MaggieMatRotateX(m, angle), MaggieMatRotateY, MaggieMatRotateZ
  MaggieMatTranslate(m, x, y, z)
  MaggieMatPerspective(m, fov, aspect, zNear, zFar)
  MaggieMatMul(res, ma, mb)

MaggieMatMul applies mb first, then ma. MaggieMatPerspective takes the
horizontal field of view in degrees and height / width as the aspect.
A struct variable is passed as it is; its members are m00 to m33, row
first. The helpers do not need MaggieOpen.


Notes
-----

Functions without parameters are called without parentheses
(MaggieBeginScene, MaggieEndScene, MaggieBegin, MaggieEnd, MaggieGetDepthBuffer).

The SUBs pass their parameters through module variables and are not
reentrant: call them from one task only.

Build the module from the submods/maggie/ directory:

  execute make


Regenerating the bmap
---------------------

The bmap is generated from MaggieLibrary's fd/maggie.fd, which is not
kept here. To regenerate it, for instance after the library gained
functions, download that file and run on the host, from the repository
root:

  ruby utils/fd2bmap/fd2bmap.rb --prefix mag=Maggie maggie.fd bmaps/maggie.bmap

--prefix changes the function names from "mag..." to "Maggie...".

The Amiga-side fd2bmap stops at the FPU-register entries; the Ruby
version skips them and keeps the offsets of the following functions.


Names
-----

Everything in the binding is prefixed "Maggie" (constants: "MAGGIE_").
The library's own names use "mag" and "MAG_": its magBeginScene is
MaggieBeginScene here, its MAG_DRAWMODE_32BIT is MAGGIE_DRAWMODE_32BIT.
Keep that in mind when reading the library's documentation or samples.


License
-------

The binding (module, header, test, examples, this README) is part of
ACE BASIC and under ACE's license.

Parts of it come from MaggieLibrary, which is MIT licensed by its
author ("Copyright (c) 2024 Full Panic" is the notice in its LICENSE
file): the bmap is generated from its fd/maggie.fd, the constants and
vertex structs in Maggie3D.h are transcribed from its headers, and the
matrix helpers follow its maggie_vec.h. The MIT
license asks that its notice stays with copies of the software, so it
is included as LICENSE.MaggieLibrary.

maggie.library itself is not part of ACE.
