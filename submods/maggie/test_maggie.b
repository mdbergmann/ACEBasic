REM #using ace:submods/testkit/testkit.o

{*
** test_maggie.b - Maggie 3D (maggie.library) binding test
**
** Part 1 runs everywhere: checks the vertex struct layouts that
** maggie.library expects (sizes, offsets, IEEE 754 SINGLEs).
**
** Part 2 needs maggie.library (Vampire): opens the library and
** allocates, uploads and frees a vertex buffer, an index buffer and a
** texture. Nothing is drawn. Skipped if the library is not installed.
*}

#include <submods/Maggie3D.h>
#include <submods/testkit.h>

DECLARE FUNCTION ADDRESS OpenLibrary( ADDRESS libName, LONGINT version ) LIBRARY exec
DECLARE FUNCTION CloseLibrary( ADDRESS libBase ) LIBRARY exec

DECLARE STRUCT MaggieVertex *vp
DECLARE STRUCT MaggieSpriteVertex *sp

ADDRESS vtxMem, sprMem, idxMem, texMem, probeBase, zbuf
SHORTINT vBuf%, iBuf%, tex%, i%

PRINT "=== Maggie3D Tests ==="

TkInit

{* --- Part 1: struct layout --- *}
PRINT "T1: vertex struct layout"

TkAssertEq&(SIZEOF(MaggieVertex), 40, "SIZEOF(MaggieVertex) = 40")
TkAssertEq&(SIZEOF(MaggieSpriteVertex), 16, "SIZEOF(MaggieSpriteVertex) = 16")

{* Three vertices for one triangle *}
vtxMem = ALLOC(3 * SIZEOF(MaggieVertex))
TkAssertTrue(vtxMem <> 0, "vertex memory allocated")

vp = vtxMem
vp->x = 1.0 : vp->y = -1.0 : vp->z = 2.0
vp->nx = 0.0 : vp->ny = 0.0 : vp->nz = -1.0
vp->u = 0.5 : vp->v = 0.25 : vp->w = 1.0
vp->colour = &H00FF8040

{* IEEE 754 single bit patterns at the offsets maggie.library reads *}
TkAssertEq&(PEEKL(vtxMem),      &H3F800000, "x  at +0  (1.0)")
TkAssertEq&(PEEKL(vtxMem + 4),  &HBF800000, "y  at +4  (-1.0)")
TkAssertEq&(PEEKL(vtxMem + 8),  &H40000000, "z  at +8  (2.0)")
TkAssertEq&(PEEKL(vtxMem + 20), &HBF800000, "nz at +20 (-1.0)")
TkAssertEq&(PEEKL(vtxMem + 24), &H3F000000, "u  at +24 (0.5)")
TkAssertEq&(PEEKL(vtxMem + 28), &H3E800000, "v  at +28 (0.25)")
TkAssertEq&(PEEKL(vtxMem + 32), &H3F800000, "w  at +32 (1.0)")
TkAssertEq&(PEEKL(vtxMem + 36), &H00FF8040, "colour at +36")

vp = vtxMem + SIZEOF(MaggieVertex)
vp->x = -1.0 : vp->y = -1.0 : vp->z = 2.0
vp->colour = &H00FFFFFF
TkAssertEq&(PEEKL(vtxMem + 40), &HBF800000, "second vertex x at +40")

vp = vtxMem + 2 * SIZEOF(MaggieVertex)
vp->x = 0.0 : vp->y = 1.0 : vp->z = 2.0
vp->colour = &H00FFFFFF

sprMem = ALLOC(SIZEOF(MaggieSpriteVertex))
sp = sprMem
sp->z = 2.0
sp->colour = &H00102030
TkAssertEq&(PEEKL(sprMem + 8),  &H40000000, "sprite z at +8")
TkAssertEq&(PEEKL(sprMem + 12), &H00102030, "sprite colour at +12")

{* Index data: one triangle, 16 bit entries *}
idxMem = ALLOC(6)
FOR i% = 0 TO 2
  POKEW idxMem + i% * 2, i%
NEXT

{* --- Part 2: library calls --- *}
PRINT "T2: maggie.library"

{* DECLARE ... LIBRARY exec calls go through the base that this
   LIBRARY statement stores. Without it the base is 0. *}
LIBRARY "exec.library"

probeBase = OpenLibrary(SADD("maggie.library"), 0)
IF probeBase = 0 THEN
  PRINT "SKIPPED: maggie.library not installed"
  GOTO done
END IF
CloseLibrary(probeBase)

LIBRARY "maggie.library"

zbuf = magGetDepthBuffer
TkAssertTrue(zbuf <> 0, "magGetDepthBuffer returns a buffer")

PRINT "T3: vertex buffer"
vBuf% = magAllocateVertexBuffer(3)
TkAssertTrue(vBuf% <> MAG_INVALID_HANDLE, "magAllocateVertexBuffer")
IF vBuf% <> MAG_INVALID_HANDLE THEN
  magUploadVertexBuffer(vBuf%, vtxMem, 0, 3)
  magSetVertexBuffer(vBuf%)
END IF

PRINT "T4: index buffer"
iBuf% = magAllocateIndexBuffer(3)
TkAssertTrue(iBuf% <> MAG_INVALID_HANDLE, "magAllocateIndexBuffer")
IF iBuf% <> MAG_INVALID_HANDLE THEN
  magUploadIndexBuffer(iBuf%, idxMem, 0, 3)
  magSetIndexBuffer(iBuf%)
END IF

PRINT "T5: texture"
{* 32x32 RGB texture (log2 size 5), all white *}
texMem = ALLOC(32& * 32& * 3)
FOR i% = 0 TO 767
  POKEL texMem + CLNG(i%) * 4, &HFFFFFFFF
NEXT
tex% = magAllocateTexture(5)
TkAssertTrue(tex% <> MAG_INVALID_HANDLE, "magAllocateTexture(5)")
IF tex% <> MAG_INVALID_HANDLE THEN
  magUploadTexture(tex%, 5, texMem, MAG_TEXFMT_RGB)
END IF

PRINT "T6: scene lock"
magBeginScene
magSetDrawMode(MAG_DRAWMODE_DEPTHBUFFER OR MAG_DRAWMODE_BILINEAR)
magEndScene
TkAssertTrue(1 = 1, "magBeginScene/magEndScene returned")

{* Buffers and textures are global to the library: free them. *}
IF tex%  <> MAG_INVALID_HANDLE THEN magFreeTexture(tex%)
IF iBuf% <> MAG_INVALID_HANDLE THEN magFreeIndexBuffer(iBuf%)
IF vBuf% <> MAG_INVALID_HANDLE THEN magFreeVertexBuffer(vBuf%)

LIBRARY CLOSE "maggie.library"

done:
TkSummary
