Maggie 3D Submodule for ACE BASIC
=================================

Binding for maggie.library, the 3D library for the Vampire's Maggie
texture mapping unit (V4: hardware, V2: software renderer inside the
library).

  https://github.com/RMortenB/MaggieLibrary


Status
------

Steps 1 and 2 of specs/maggie-3d-submod.txt. All 53 library functions
are callable. No drawing demo yet.

  bmaps/maggie.bmap            43 functions (d/a register parameters)
  include/submods/Maggie3D.h   constants, vertex structs, declarations
  submods/maggie/maggie.b      module: MagOpen/MagClose and SUBs for the
                               10 functions with FPU register parameters
  submods/maggie/test_maggie.b test

Tested on a Vampire V4 FireBird with maggie.library 1.30 (the version
shipped in SAGADriver 3.4): test_maggie passes, 27 assertions. The test
draws nothing. The draw calls, matrices, clearing, magVertex and the
sprite calls have not been run yet.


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
