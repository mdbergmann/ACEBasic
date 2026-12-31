REM #using ace:submods/maggie/maggie.o

{*
** maggie_cube.b - Spinning textured, lit cube with Maggie 3D.
**
** Renders with maggie.library into an off-screen 32 bit buffer and
** copies each frame into a window with cybergraphics' WritePixelArray.
** No hardware registers are touched, so it runs on the Workbench
** screen next to everything else.
**
** Draws three things, to show all three ways of drawing:
**   - the cube, from an uploaded vertex and index buffer
**   - a triangle in the top left corner, in immediate mode
**   - two sprites on the right
**
** Requires: Vampire with maggie.library, an RTG Workbench screen.
**
** With maggie.library 1.30 (SAGADriver 3.4) the immediate mode
** triangle comes out black, and in some runs the texture shows a
** zigzag. Both are in the library, see submods/maggie/README.txt.
**
** Usage: maggie_cube [frames]
**   Without an argument it runs until a key or the left mouse button
**   is pressed (click into the window first). With an argument it also
**   stops after that many frames.
*}

#include <submods/Maggie3D.h>

DECLARE FUNCTION LONGINT WritePixelArray( ADDRESS srcRect, LONGINT srcX, ~
        LONGINT srcY, LONGINT srcMod, ADDRESS rp, LONGINT destX, ~
        LONGINT destY, LONGINT sizeX, LONGINT sizeY, ~
        LONGINT srcFormat ) LIBRARY cybergraphics

CONST XRES = 320
CONST YRES = 240
CONST RECTFMT_ARGB = 2
CONST NVERTS = 24
CONST NINDX = 29
CONST TEXLOG2 = 6

DECLARE STRUCT MaggieVertex *vp
DECLARE STRUCT MaggieSpriteVertex *sp

ADDRESS frameMem, vtxMem, sprMem, texMem, win, rp, p
LONGINT maxFrames, frame, borderLeft, borderTop, tx, ty
SHORTINT vBuf%, iBuf%, tex%, i%, running%
SINGLE xAngle, yAngle, t0, t1, fx

DECLARE STRUCT MaggieMat4 world
DECLARE STRUCT MaggieMat4 view
DECLARE STRUCT MaggieMat4 proj
DECLARE STRUCT MaggieMat4 xRot
DECLARE STRUCT MaggieMat4 yRot
DECLARE STRUCT MaggieMat4 ident
DIM idx%(28)

{* --- Cube: 6 faces, 4 vertices each: x,y,z, nx,ny,nz, u,v --- *}
DATA -1,-1,-1,  0, 0,-1,  1,1
DATA -1, 1,-1,  0, 0,-1,  1,0
DATA  1, 1,-1,  0, 0,-1,  0,0
DATA  1,-1,-1,  0, 0,-1,  0,1

DATA -1,-1, 1,  0, 0, 1,  0,1
DATA  1,-1, 1,  0, 0, 1,  1,1
DATA  1, 1, 1,  0, 0, 1,  1,0
DATA -1, 1, 1,  0, 0, 1,  0,0

DATA -1,-1,-1,  0,-1, 0,  0,1
DATA  1,-1,-1,  0,-1, 0,  1,1
DATA  1,-1, 1,  0,-1, 0,  1,0
DATA -1,-1, 1,  0,-1, 0,  0,0

DATA -1, 1,-1,  0, 1, 0,  1,1
DATA -1, 1, 1,  0, 1, 0,  1,0
DATA  1, 1, 1,  0, 1, 0,  0,0
DATA  1, 1,-1,  0, 1, 0,  0,1

DATA -1,-1,-1, -1, 0, 0,  1,0
DATA -1,-1, 1, -1, 0, 0,  0,0
DATA -1, 1, 1, -1, 0, 0,  0,1
DATA -1, 1,-1, -1, 0, 0,  1,1

DATA  1,-1,-1,  1, 0, 0,  1,1
DATA  1, 1,-1,  1, 0, 0,  1,0
DATA  1, 1, 1,  1, 0, 0,  0,0
DATA  1,-1, 1,  1, 0, 0,  0,1

{* --- Six quads, separated by MAGGIE_POLY_END (-1) --- *}
DATA  0, 1, 2, 3,-1
DATA  4, 5, 6, 7,-1
DATA  8, 9,10,11,-1
DATA 12,13,14,15,-1
DATA 16,17,18,19,-1
DATA 20,21,22,23

maxFrames = 0
IF ARGCOUNT >= 1 THEN maxFrames = VAL(ARG$(1))

IF MaggieOpen = 0 THEN
  PRINT "maggie.library not available."
  STOP
END IF
LIBRARY "maggie.library"
LIBRARY "cybergraphics.library"

{* --- Vertex and index data --- *}
vtxMem = ALLOC(CLNG(NVERTS) * SIZEOF(MaggieVertex))
FOR i% = 0 TO NVERTS - 1
  vp = vtxMem + CLNG(i%) * SIZEOF(MaggieVertex)
  READ fx : vp->x = fx
  READ fx : vp->y = fx
  READ fx : vp->z = fx
  READ fx : vp->nx = fx
  READ fx : vp->ny = fx
  READ fx : vp->nz = fx
  READ fx : vp->u = fx
  READ fx : vp->v = fx
  vp->w = 1.0
  vp->colour = &H00FFFFFF
NEXT
FOR i% = 0 TO NINDX - 1
  READ idx%(i%)
NEXT

{* Sprite positions (world space) *}
sprMem = ALLOC(2 * SIZEOF(MaggieSpriteVertex))
sp = sprMem
sp->x = 1.8 : sp->y = -1.2 : sp->z = 0.0 : sp->colour = &H00FFFFFF
sp = sprMem + SIZEOF(MaggieSpriteVertex)
sp->x = 1.8 : sp->y = 1.2 : sp->z = 0.0 : sp->colour = &H00FFFFFF

vBuf% = MaggieAllocateVertexBuffer(NVERTS)
iBuf% = MaggieAllocateIndexBuffer(NINDX)
MaggieUploadVertexBuffer(vBuf%, vtxMem, 0, NVERTS)
MaggieUploadIndexBuffer(iBuf%, VARPTR(idx%(0)), 0, NINDX)

{* --- 64x64 RGB checker texture. The library compresses it. --- *}
texMem = ALLOC(64& * 64& * 3&)
p = texMem
FOR ty = 0 TO 63
  FOR tx = 0 TO 63
    IF ((tx \ 8) + (ty \ 8)) MOD 2 = 0 THEN
      POKE p, 255 : POKE p + 1, 160 : POKE p + 2, 32
    ELSE
      POKE p, 32 : POKE p + 1, 64 : POKE p + 2, 200
    END IF
    p = p + 3
  NEXT
NEXT
tex% = MaggieAllocateTexture(TEXLOG2)
MaggieUploadTexture(tex%, TEXLOG2, texMem, MAGGIE_TEXFMT_RGB)

{* --- Static matrices --- *}
MaggieMatIdentity(ident)

{* view: move the cube 4 units into the screen *}
MaggieMatTranslate(view, 0.0, 0.0, 4.0)

{* 60 degrees field of view, aspect = height / width, near 0.1, far 50 *}
MaggieMatPerspective(proj, 60.0, CSNG(YRES) / CSNG(XRES), 0.1, 50.0)

{* --- Window and frame buffer --- *}
frameMem = ALLOC(CLNG(XRES) * CLNG(YRES) * 4&)

WINDOW 1,"Maggie 3D - ACE BASIC",(100,60)-(100 + XRES + 24,60 + YRES + 36),30
win = WINDOW(7)
rp = WINDOW(8)
borderLeft = PEEK(win + 54)
borderTop = PEEK(win + 55)

xAngle = 0.0
yAngle = 0.0
frame = 0
running% = -1
t0 = TIMER

WHILE running%
  {* world: rotate around y first, then around x *}
  MaggieMatRotateX(xRot, xAngle)
  MaggieMatRotateY(yRot, yAngle)
  MaggieMatMul(world, xRot, yRot)

  MaggieBeginScene
  MaggieSetDrawMode(MAGGIE_DRAWMODE_32BIT OR MAGGIE_DRAWMODE_BILINEAR OR MAGGIE_DRAWMODE_LIGHTING)
  MaggieSetScreenMemory(frameMem, XRES, YRES)
  {* Not black, so the triangle shows even when it is drawn black *}
  MaggieClearColour(&H00203050)
  MaggieClear(MAGGIE_CLEAR_COLOUR)

  MaggieSetWorldMatrix(world)
  MaggieSetViewMatrix(view)
  MaggieSetPerspectiveMatrix(proj)

  {* One point light in front of the cube, plus a little ambient *}
  MaggieSetLightPosition(0, 0.0, 0.0, -10.0)
  MaggieSetLightDirection(0, 0.0, 0.0, 1.0)
  MaggieSetLightColour(0, &H00FFFFFF)
  MaggieSetLightAttenuation(0, 90.0)
  MaggieSetLightType(0, MAGGIE_LIGHT_POINT)
  MaggieSetLightColour(1, &H00101010)
  MaggieSetLightType(1, MAGGIE_LIGHT_AMBIENT)

  MaggieSetTexture(0, tex%)
  MaggieSetVertexBuffer(vBuf%)
  MaggieSetIndexBuffer(iBuf%)
  MaggieDrawIndexedPolygons(0, NVERTS, 0, NINDX)

  {* Immediate mode: one triangle in the corner, not rotating.
     Negative y is up. Triangles are culled by winding order. *}
  MaggieSetWorldMatrix(ident)
  MaggieBegin
  MaggieColour(&H00FFFFFF)
  MaggieNormal(0.0, 0.0, -1.0)
  MaggieTexCoord(0, 0.0, 0.0) : MaggieVertex(-2.2, -1.6, 0.0)
  MaggieTexCoord(0, 0.0, 1.0) : MaggieVertex(-2.2, -1.0, 0.0)
  MaggieTexCoord(0, 1.0, 1.0) : MaggieVertex(-1.6, -1.0, 0.0)
  MaggieEnd

  {* Two sprites (camera-facing quads) on the right *}
  MaggieDrawSpritesUP(sprMem, 2, 0.6)
  MaggieEndScene

  WritePixelArray(frameMem, 0, 0, CLNG(XRES) * 4&, rp, borderLeft, borderTop, ~
                  XRES, YRES, RECTFMT_ARGB)

  xAngle = xAngle + 0.02
  yAngle = yAngle + 0.0246
  frame = frame + 1

  IF INKEY$ <> "" THEN running% = 0
  IF MOUSE(0) THEN running% = 0
  IF maxFrames > 0 AND frame >= maxFrames THEN running% = 0
WEND

t1 = TIMER

MaggieFreeTexture(tex%)
MaggieFreeIndexBuffer(iBuf%)
MaggieFreeVertexBuffer(vBuf%)

WINDOW CLOSE 1
LIBRARY CLOSE "cybergraphics.library"
LIBRARY CLOSE "maggie.library"
MaggieClose

IF t1 > t0 THEN PRINT frame; "frames,"; CINT(frame / (t1 - t0)); "fps"
