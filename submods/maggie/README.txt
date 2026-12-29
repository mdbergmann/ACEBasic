Maggie 3D Submodule for ACE BASIC
=================================

Binding for maggie.library, the 3D library for the Vampire's Maggie
texture mapping unit (V4: hardware, V2: software renderer inside the
library).

  https://github.com/RMortenB/MaggieLibrary


Status
------

Step 1 of specs/maggie-3d-submod.txt: library binding only.

  bmaps/maggie.bmap            43 functions (d/a register parameters)
  include/submods/Maggie3D.h   constants, vertex structs, declarations
  submods/maggie/test_maggie.b binding test

Tested on a Vampire V4 FireBird with maggie.library 1.30 (the version
shipped in SAGADriver 3.4): test_maggie passes, 19 assertions.

There is no maggie.o module yet. The 10 functions that take parameters
in FPU registers (magVertex, magNormal, magTexCoord, magTexCoord3,
magSetLightPosition, magSetLightDirection, magSetLightCone,
magSetLightAttenuation, magDrawSprites, magDrawSpritesUP) are not
callable yet.


Usage
-----

  #include <submods/Maggie3D.h>

  LIBRARY "maggie.library"

  vBuf% = magAllocateVertexBuffer(3)
  magUploadVertexBuffer(vBuf%, vtxMem, 0, 3)
  ...
  magBeginScene
  magSetScreenMemory(frameAddr, 640, 480)
  magSetVertexBuffer(vBuf%)
  magDrawTriangles(0, 3)
  magEndScene
  ...
  magFreeVertexBuffer(vBuf%)
  LIBRARY CLOSE "maggie.library"

Functions without parameters are called without parentheses
(magBeginScene, magEndScene, magBegin, magEnd, magGetDepthBuffer).

LIBRARY exits the program if maggie.library can't be opened. See
test_maggie.b for probing with exec's OpenLibrary first. That needs
LIBRARY "exec.library" before the call: a DECLARE ... LIBRARY exec
function is called through the base that statement stores.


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
