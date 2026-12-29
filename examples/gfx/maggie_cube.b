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
SHORTINT vBuf%, iBuf%, tex%, i%, j%, k%, running%
SINGLE xAngle, yAngle, s, c, sum, t0, t1, fov, w, fx

{* 4x4 matrices, 16 SINGLEs each, row i column j at index i*4+j *}
DIM world!(15), view!(15), proj!(15), xRot!(15), yRot!(15), ident!(15)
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

{* --- Six quads, separated by MAG_POLY_END (-1) --- *}
DATA  0, 1, 2, 3,-1
DATA  4, 5, 6, 7,-1
DATA  8, 9,10,11,-1
DATA 12,13,14,15,-1
DATA 16,17,18,19,-1
DATA 20,21,22,23

maxFrames = 0
IF ARGCOUNT >= 1 THEN maxFrames = VAL(ARG$(1))

IF MagOpen = 0 THEN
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

vBuf% = magAllocateVertexBuffer(NVERTS)
iBuf% = magAllocateIndexBuffer(NINDX)
magUploadVertexBuffer(vBuf%, vtxMem, 0, NVERTS)
magUploadIndexBuffer(iBuf%, VARPTR(idx%(0)), 0, NINDX)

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
tex% = magAllocateTexture(TEXLOG2)
magUploadTexture(tex%, TEXLOG2, texMem, MAG_TEXFMT_RGB)

{* --- Static matrices --- *}
FOR i% = 0 TO 15
  view!(i%) = 0.0 : proj!(i%) = 0.0 : xRot!(i%) = 0.0 : yRot!(i%) = 0.0
  ident!(i%) = 0.0
NEXT
FOR i% = 0 TO 15 STEP 5
  view!(i%) = 1.0 : xRot!(i%) = 1.0 : yRot!(i%) = 1.0 : ident!(i%) = 1.0
NEXT

{* view: translate the cube 4 units into the screen *}
view!(14) = 4.0

{* perspective: 60 degrees, aspect = height / width, near 0.1, far 50 *}
fov = 60.0 * 0.5 * 3.1415927 / 180.0
w = COS(fov) / SIN(fov)
proj!(0)  = w
proj!(5)  = w / (CSNG(YRES) / CSNG(XRES))
proj!(10) = 50.0 / (50.0 - 0.1)
proj!(14) = -0.1 * 50.0 / (50.0 - 0.1)
proj!(11) = 1.0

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
  {* world = xRot * yRot *}
  s = SIN(xAngle) : c = COS(xAngle)
  xRot!(5) = c : xRot!(6) = s : xRot!(9) = -s : xRot!(10) = c
  s = SIN(yAngle) : c = COS(yAngle)
  yRot!(0) = c : yRot!(2) = -s : yRot!(8) = s : yRot!(10) = c
  FOR i% = 0 TO 3
    FOR j% = 0 TO 3
      sum = 0.0
      FOR k% = 0 TO 3
        sum = sum + xRot!(k% * 4 + j%) * yRot!(i% * 4 + k%)
      NEXT
      world!(i% * 4 + j%) = sum
    NEXT
  NEXT

  magBeginScene
  magSetDrawMode(MAG_DRAWMODE_32BIT OR MAG_DRAWMODE_BILINEAR OR MAG_DRAWMODE_LIGHTING)
  magSetScreenMemory(frameMem, XRES, YRES)
  {* Not black, so the triangle shows even when it is drawn black *}
  magClearColour(&H00203050)
  magClear(MAG_CLEAR_COLOUR)

  magSetWorldMatrix(VARPTR(world!(0)))
  magSetViewMatrix(VARPTR(view!(0)))
  magSetPerspectiveMatrix(VARPTR(proj!(0)))

  {* One point light in front of the cube, plus a little ambient *}
  magSetLightPosition(0, 0.0, 0.0, -10.0)
  magSetLightDirection(0, 0.0, 0.0, 1.0)
  magSetLightColour(0, &H00FFFFFF)
  magSetLightAttenuation(0, 90.0)
  magSetLightType(0, MAG_LIGHT_POINT)
  magSetLightColour(1, &H00101010)
  magSetLightType(1, MAG_LIGHT_AMBIENT)

  magSetTexture(0, tex%)
  magSetVertexBuffer(vBuf%)
  magSetIndexBuffer(iBuf%)
  magDrawIndexedPolygons(0, NVERTS, 0, NINDX)

  {* Immediate mode: one triangle in the corner, not rotating.
     Negative y is up. Triangles are culled by winding order. *}
  magSetWorldMatrix(VARPTR(ident!(0)))
  magBegin
  magColour(&H00FFFFFF)
  magNormal(0.0, 0.0, -1.0)
  magTexCoord(0, 0.0, 0.0) : magVertex(-2.2, -1.6, 0.0)
  magTexCoord(0, 0.0, 1.0) : magVertex(-2.2, -1.0, 0.0)
  magTexCoord(0, 1.0, 1.0) : magVertex(-1.6, -1.0, 0.0)
  magEnd

  {* Two sprites (camera-facing quads) on the right *}
  magDrawSpritesUP(sprMem, 2, 0.6)
  magEndScene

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

magFreeTexture(tex%)
magFreeIndexBuffer(iBuf%)
magFreeVertexBuffer(vBuf%)

WINDOW CLOSE 1
LIBRARY CLOSE "cybergraphics.library"
LIBRARY CLOSE "maggie.library"
MagClose

IF t1 > t0 THEN PRINT frame; "frames,"; CINT(frame / (t1 - t0)); "fps"
