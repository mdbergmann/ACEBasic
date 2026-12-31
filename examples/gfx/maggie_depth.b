REM #using ace:submods/maggie/maggie.o

{*
** maggie_depth.b - Two intersecting cubes with Maggie 3D's depth buffer.
**
** Like maggie_cube.b, but draws the cube twice per frame with different
** world matrices. The cubes cut through each other, which only looks
** right with MAGGIE_DRAWMODE_DEPTHBUFFER: the library keeps a 16 bit
** depth buffer of its own that is cleared with MAGGIE_CLEAR_DEPTH.
**
** Requires: Vampire with maggie.library, an RTG Workbench screen.
**
** Usage: maggie_depth [frames]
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

ADDRESS frameMem, vtxMem, texMem, win, rp, p
LONGINT maxFrames, frame, borderLeft, borderTop, tx, ty, drawMode
SHORTINT vBuf%, iBuf%, tex%, i%, running%
SINGLE angle, t0, t1, fx

DECLARE STRUCT MaggieMat4 world
DECLARE STRUCT MaggieMat4 view
DECLARE STRUCT MaggieMat4 proj
DECLARE STRUCT MaggieMat4 rotA
DECLARE STRUCT MaggieMat4 rotB
DECLARE STRUCT MaggieMat4 move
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

{* --- Static matrices. Near and far are kept tight: the depth
       buffer has only 16 bits. --- *}
MaggieMatTranslate(view, 0.0, 0.0, 5.0)
MaggieMatPerspective(proj, 60.0, CSNG(YRES) / CSNG(XRES), 1.0, 20.0)

drawMode = MAGGIE_DRAWMODE_32BIT OR MAGGIE_DRAWMODE_BILINEAR OR MAGGIE_DRAWMODE_LIGHTING
drawMode = drawMode OR MAGGIE_DRAWMODE_DEPTHBUFFER

{* --- Window and frame buffer --- *}
frameMem = ALLOC(CLNG(XRES) * CLNG(YRES) * 4&)

WINDOW 1,"Maggie 3D depth buffer",(100,60)-(100 + XRES + 24,60 + YRES + 36),30
win = WINDOW(7)
rp = WINDOW(8)
borderLeft = PEEK(win + 54)
borderTop = PEEK(win + 55)

angle = 0.0
frame = 0
running% = -1
t0 = TIMER

WHILE running%
  MaggieBeginScene
  MaggieSetDrawMode(drawMode)
  MaggieSetScreenMemory(frameMem, XRES, YRES)
  MaggieClearColour(&H00203050)
  MaggieClear(MAGGIE_CLEAR_COLOUR OR MAGGIE_CLEAR_DEPTH)

  MaggieSetViewMatrix(view)
  MaggieSetPerspectiveMatrix(proj)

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

  {* First cube: rotate, then move left. MaggieMatMul applies its last
     matrix first. *}
  MaggieMatRotateX(rotA, angle)
  MaggieMatRotateY(rotB, angle * 1.3)
  MaggieMatMul(world, rotA, rotB)
  MaggieMatTranslate(move, -0.7, 0.0, 0.0)
  MaggieMatMul(world, move, world)
  MaggieSetWorldMatrix(world)
  MaggieDrawIndexedPolygons(0, NVERTS, 0, NINDX)

  {* Second cube: the other way round, moved right, into the first *}
  MaggieMatRotateY(rotA, -angle)
  MaggieMatRotateZ(rotB, angle * 0.7)
  MaggieMatMul(world, rotA, rotB)
  MaggieMatTranslate(move, 0.7, 0.0, 0.0)
  MaggieMatMul(world, move, world)
  MaggieSetWorldMatrix(world)
  MaggieDrawIndexedPolygons(0, NVERTS, 0, NINDX)

  MaggieEndScene

  WritePixelArray(frameMem, 0, 0, CLNG(XRES) * 4&, rp, borderLeft, borderTop, ~
                  XRES, YRES, RECTFMT_ARGB)

  angle = angle + 0.02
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
