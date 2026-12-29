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
  submods/maggie/maggie.b      module: MagOpen/MagClose, SUBs for the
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

Not run yet: 16 bit targets, magScissor, the UP triangle and polygon
calls, magDrawSprites, magTexCoord3, the single attribute uploads,
mipmaps and blend modes.


Known issues with maggie.library 1.30
-------------------------------------

These are in the library, not in the binding. The upstream source has
fixes for all of them in later versions.

  - Immediate mode (magBegin/magVertex/magEnd) draws nearly black: the
    vertex intensity is stored with 8 instead of 16 bits.
  - In some runs a texture is sampled with a zigzag, every other row of
    4x4 blocks shifted. It depends on where the library's texture
    memory lands, so it changes from run to run of the same program.
  - Handles and texture sizes are not range-checked. Only pass handles
    the library returned and texture sizes 5 to 10.
  - magUploadVertexBuffer rewrites the vertex data it is given.


Usage
-----

  REM #using ace:submods/maggie/maggie.o
  #include <submods/Maggie3D.h>

  IF MagOpen = 0 THEN
    PRINT "maggie.library not available"
    STOP
  END IF
  LIBRARY "maggie.library"

  vBuf% = magAllocateVertexBuffer(3)
  magUploadVertexBuffer(vBuf%, vtxMem, 0, 3)
  ...
  magBeginScene
  magSetScreenMemory(frameAddr, 640, 480)
  magSetLightPosition(0, 0.0, 10.0, -5.0)
  magSetVertexBuffer(vBuf%)
  magDrawTriangles(0, 3)
  magEndScene
  ...
  magFreeVertexBuffer(vBuf%)
  LIBRARY CLOSE "maggie.library"
  MagClose

Two opens are needed because there are two kinds of call:

  - LIBRARY "maggie.library" serves the 43 functions declared with
    DECLARE FUNCTION. It exits the program if the library is missing.
  - MagOpen serves the 10 SUBs in maggie.o (magVertex, magNormal,
    magTexCoord, magTexCoord3, magSetLightPosition,
    magSetLightDirection, magSetLightCone, magSetLightAttenuation,
    magDrawSprites, magDrawSpritesUP). It returns 0 if the library is
    missing, so call it first as the availability check. A SUB called
    without MagOpen does nothing.

Matrices
--------

magSetWorldMatrix, magSetViewMatrix and magSetPerspectiveMatrix take
the address of 16 SINGLEs. The module has helpers that fill them:

  DECLARE STRUCT MagMat4 world
  DECLARE STRUCT MagMat4 rot
  DECLARE STRUCT MagMat4 move
  DECLARE STRUCT MagMat4 proj

  MagMatRotateY(rot, angle)                 ' radians
  MagMatTranslate(move, 0.0, 0.0, 4.0)
  MagMatMul(world, move, rot)               ' rotate, then move
  MagMatPerspective(proj, 60.0, 240.0 / 320.0, 0.1, 50.0)
  magSetWorldMatrix(world)
  magSetPerspectiveMatrix(proj)

  MagMatIdentity(m)
  MagMatRotateX(m, angle), MagMatRotateY, MagMatRotateZ
  MagMatTranslate(m, x, y, z)
  MagMatPerspective(m, fov, aspect, zNear, zFar)
  MagMatMul(res, ma, mb)

MagMatMul applies mb first, then ma. MagMatPerspective takes the
horizontal field of view in degrees and height / width as the aspect.
A struct variable is passed as it is; its members are m00 to m33, row
first. The helpers do not need MagOpen.


Notes
-----

Functions without parameters are called without parentheses
(magBeginScene, magEndScene, magBegin, magEnd, magGetDepthBuffer).

The SUBs pass their parameters through module variables and are not
reentrant: call them from one task only.

Build the module from the submods/maggie/ directory:

  execute make


Regenerating the bmap
---------------------

maggie_lib.fd is the unmodified fd/maggie.fd from MaggieLibrary. On the
host, from the repository root:

  ruby utils/fd2bmap/fd2bmap.rb submods/maggie/maggie_lib.fd bmaps/maggie.bmap

The Amiga-side fd2bmap stops at the FPU-register entries; the Ruby
version skips them and keeps the offsets of the following functions.


License
-------

Header, test and README: same as ACE BASIC.
maggie_lib.fd: MIT, Copyright (c) 2024 Full Panic, see
LICENSE.MaggieLibrary.
