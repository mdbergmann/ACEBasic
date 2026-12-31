REM #using ace:submods/maggie/maggie.o
REM #using ace:submods/testkit/testkit.o

{*
** test_maggie.b - Maggie 3D (maggie.library) binding test
**
** Part 1 runs everywhere: checks the vertex struct layouts that
** maggie.library expects (sizes, offsets, IEEE 754 SINGLEs) and the
** matrix helpers.
**
** Part 2 needs maggie.library (Vampire): opens the library and
** allocates, uploads and frees a vertex buffer, an index buffer and a
** texture, then calls the FPU-register wrappers of the maggie module
** that only set state. Nothing is drawn. Skipped if the library is not
** installed.
*}

#include <submods/Maggie3D.h>
#include <submods/testkit.h>

DECLARE FUNCTION ADDRESS OpenLibrary( ADDRESS libName, LONGINT version ) LIBRARY exec
DECLARE FUNCTION CloseLibrary( ADDRESS libBase ) LIBRARY exec

DECLARE STRUCT MaggieVertex *vp
DECLARE STRUCT MaggieSpriteVertex *sp
DECLARE STRUCT MaggieMat4 ma
DECLARE STRUCT MaggieMat4 mb
DECLARE STRUCT MaggieMat4 mc

ADDRESS vtxMem, sprMem, idxMem, texMem, zbuf, libBase, p
ADDRESS lightAddr
LONGINT ofs, foundDir, foundPhi, foundAtt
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

{* --- Matrix helpers (no library needed) --- *}
PRINT "T1b: matrix helpers"

TkAssertEq&(SIZEOF(MaggieMat4), 64, "SIZEOF(MaggieMat4) = 64")

MaggieMatIdentity(ma)
TkAssertEqFloat(ma->m00, 1.0, "identity m00")
TkAssertEqFloat(ma->m11, 1.0, "identity m11")
TkAssertEqFloat(ma->m01, 0.0, "identity m01")
TkAssertEqFloat(ma->m33, 1.0, "identity m33")

MaggieMatTranslate(ma, 1.0, 2.0, 3.0)
TkAssertEqFloat(ma->m30, 1.0, "translate m30 = x")
TkAssertEqFloat(ma->m31, 2.0, "translate m31 = y")
TkAssertEqFloat(ma->m32, 3.0, "translate m32 = z")
TkAssertEq&(PEEKL(ma + 56), &H40400000, "m32 is at byte 56")

{* 90 degrees *}
MaggieMatRotateX(mb, 1.5707963)
TkAssertEqFloat(mb->m11, 0.0, "rotateX m11 = cos")
TkAssertEqFloat(mb->m12, 1.0, "rotateX m12 = sin")
TkAssertEqFloat(mb->m21, -1.0, "rotateX m21 = -sin")
MaggieMatRotateY(mb, 1.5707963)
TkAssertEqFloat(mb->m02, -1.0, "rotateY m02 = -sin")
TkAssertEqFloat(mb->m20, 1.0, "rotateY m20 = sin")
MaggieMatRotateZ(mb, 1.5707963)
TkAssertEqFloat(mb->m01, -1.0, "rotateZ m01 = -sin")
TkAssertEqFloat(mb->m10, 1.0, "rotateZ m10 = sin")

{* 90 degree field of view: w = 1 *}
MaggieMatPerspective(mb, 90.0, 0.5, 1.0, 11.0)
TkAssertEqFloat(mb->m00, 1.0, "perspective m00 = w")
TkAssertEqFloat(mb->m11, 2.0, "perspective m11 = w / aspect")
TkAssertEqFloat(mb->m22, 1.1, "perspective m22")
TkAssertEqFloat(mb->m32, -1.1, "perspective m32")
TkAssertEqFloat(mb->m23, 1.0, "perspective m23")
TkAssertEqFloat(mb->m33, 0.0, "perspective m33")

{* translate(1,2,3) * translate(10,20,30) = translate(11,22,33) *}
MaggieMatTranslate(ma, 1.0, 2.0, 3.0)
MaggieMatTranslate(mb, 10.0, 20.0, 30.0)
MaggieMatMul(mc, ma, mb)
TkAssertEqFloat(mc->m30, 11.0, "mul: translations add (x)")
TkAssertEqFloat(mc->m32, 33.0, "mul: translations add (z)")
TkAssertEqFloat(mc->m00, 1.0, "mul: diagonal stays 1")

{* MaggieMatMul(res, a, b) applies b first, then a.
   Rotate by 90 degrees around y, then move 5 along z: *}
MaggieMatRotateY(ma, 1.5707963)
MaggieMatTranslate(mb, 0.0, 0.0, 5.0)
MaggieMatMul(mc, mb, ma)
TkAssertEqFloat(mc->m02, -1.0, "mul rotate, move: rotation kept")
TkAssertEqFloat(mc->m32, 5.0, "mul rotate, move: z = 5")
TkAssertEqFloat(mc->m30, 0.0, "mul rotate, move: x = 0")

{* Move first, then rotate: the offset is rotated from z to x.
   The result may be one of the operands. *}
MaggieMatMul(ma, ma, mb)
TkAssertEqFloat(ma->m02, -1.0, "mul move, rotate: rotation kept")
TkAssertEqFloat(ma->m30, 5.0, "mul move, rotate: x = 5")
TkAssertEqFloat(ma->m32, 0.0, "mul move, rotate: z = 0")

{* --- Part 2: library calls --- *}
PRINT "T2: maggie.library"

{* MaggieOpen opens the library for the module's wrappers and, unlike
   LIBRARY, returns instead of exiting when the library is missing. *}
IF MaggieOpen = 0 THEN
  PRINT "SKIPPED: maggie.library not installed"
  GOTO done
END IF

LIBRARY "maggie.library"

zbuf = MaggieGetDepthBuffer
TkAssertTrue(zbuf <> 0, "MaggieGetDepthBuffer returns a buffer")

PRINT "T3: vertex buffer"
vBuf% = MaggieAllocateVertexBuffer(3)
TkAssertTrue(vBuf% <> MAGGIE_INVALID_HANDLE, "MaggieAllocateVertexBuffer")
IF vBuf% <> MAGGIE_INVALID_HANDLE THEN
  MaggieUploadVertexBuffer(vBuf%, vtxMem, 0, 3)
  MaggieSetVertexBuffer(vBuf%)
END IF

PRINT "T4: index buffer"
iBuf% = MaggieAllocateIndexBuffer(3)
TkAssertTrue(iBuf% <> MAGGIE_INVALID_HANDLE, "MaggieAllocateIndexBuffer")
IF iBuf% <> MAGGIE_INVALID_HANDLE THEN
  MaggieUploadIndexBuffer(iBuf%, idxMem, 0, 3)
  MaggieSetIndexBuffer(iBuf%)
END IF

PRINT "T5: texture"
{* 32x32 RGB texture (log2 size 5), all white *}
texMem = ALLOC(32& * 32& * 3)
FOR i% = 0 TO 767
  POKEL texMem + CLNG(i%) * 4, &HFFFFFFFF
NEXT
tex% = MaggieAllocateTexture(5)
TkAssertTrue(tex% <> MAGGIE_INVALID_HANDLE, "MaggieAllocateTexture(5)")
IF tex% <> MAGGIE_INVALID_HANDLE THEN
  MaggieUploadTexture(tex%, 5, texMem, MAGGIE_TEXFMT_RGB)
END IF

PRINT "T6: scene lock"
MaggieBeginScene
MaggieSetDrawMode(MAGGIE_DRAWMODE_DEPTHBUFFER OR MAGGIE_DRAWMODE_BILINEAR)
MaggieEndScene
TkAssertTrue(1 = 1, "MaggieBeginScene/MaggieEndScene returned")

PRINT "T7: FPU-register wrappers"
MaggieSetLightType(1, MAGGIE_LIGHT_SPOT)
MaggieSetLightPosition(1, 1234.5, -6789.25, 4321.125)
MaggieSetLightDirection(1, 0.125, -0.375, 0.90625)
MaggieSetLightCone(1, 0.4375)
MaggieSetLightAttenuation(1, 777.75)
MaggieNormal(0.0, 0.0, -1.0)
MaggieTexCoord(0, 0.5, 0.25)
MaggieTexCoord3(0, 0.5, 0.25, 1.0)
TkAssertTrue(1 = 1, "light, normal and texcoord wrappers returned")

{* The library keeps the light state in its base structure. Find the
   values there to prove that fp0, fp1 and fp2 arrived in order. The
   base is larger than 64K, so lib_PosSize is no use as a limit: scan
   up to 1 MB for the position, then look near it for the rest.
   DECLARE ... LIBRARY exec calls go through the base that the LIBRARY
   statement stores, so exec has to be opened first. *}
LIBRARY "exec.library"
libBase = OpenLibrary(SADD("maggie.library"), 0)
TkAssertTrue(libBase <> 0, "library base for readback")
IF libBase <> 0 THEN
  lightAddr = 0
  ofs = 0
  WHILE lightAddr = 0 AND ofs < 1048576
    p = libBase + ofs
    IF PEEKL(p) = &H449A5000 THEN
      IF PEEKL(p + 4) = &HC5D42A00 AND PEEKL(p + 8) = &H45870900 THEN lightAddr = p
    END IF
    ofs = ofs + 2
  WEND
  TkAssertTrue(lightAddr <> 0, "MaggieSetLightPosition: x, y, z stored in order")
  IF lightAddr <> 0 THEN
    FOR ofs = -64 TO 64 STEP 2
      p = lightAddr + ofs
      IF PEEKL(p) = &H3E000000 THEN
        IF PEEKL(p + 4) = &HBEC00000 AND PEEKL(p + 8) = &H3F680000 THEN foundDir = -1
      END IF
      IF PEEKL(p) = &H3EE00000 THEN foundPhi = -1
      IF PEEKL(p) = &H44427000 THEN foundAtt = -1
    NEXT
    TkAssertTrue(foundDir, "MaggieSetLightDirection: x, y, z stored in order")
    TkAssertTrue(foundPhi, "MaggieSetLightCone: phi stored")
    TkAssertTrue(foundAtt, "MaggieSetLightAttenuation: value stored")
  END IF
  CloseLibrary(libBase)
END IF
MaggieSetLightType(1, MAGGIE_LIGHT_OFF)

{* The wrappers must leave the caller's variables intact. *}
TkAssertEq&(PEEKL(vtxMem), &H3F800000, "caller state intact after wrappers")
TkAssertTrue(vBuf% <> MAGGIE_INVALID_HANDLE, "handle variable intact after wrappers")

{* Buffers and textures are global to the library: free them. *}
IF tex%  <> MAGGIE_INVALID_HANDLE THEN MaggieFreeTexture(tex%)
IF iBuf% <> MAGGIE_INVALID_HANDLE THEN MaggieFreeIndexBuffer(iBuf%)
IF vBuf% <> MAGGIE_INVALID_HANDLE THEN MaggieFreeVertexBuffer(vBuf%)

LIBRARY CLOSE "maggie.library"
MaggieClose

done:
TkSummary
