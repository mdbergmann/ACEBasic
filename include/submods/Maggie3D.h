#ifndef MAGGIE3D_H
#define MAGGIE3D_H 1

{*
 * Maggie3D.h - Vampire Maggie 3D (maggie.library) for ACE BASIC
 *
 * Declares the maggie.library functions that take all their parameters
 * in data/address registers, plus the flag constants and vertex structs.
 *
 * Requires: maggie.library in LIBS: (Vampire V4: hardware renderer,
 *           V2: software renderer inside the library).
 *           https://github.com/RMortenB/MaggieLibrary
 *
 * Usage:
 *   #include <submods/Maggie3D.h>
 *   LIBRARY "maggie.library"
 *   ...
 *   LIBRARY CLOSE "maggie.library"
 *
 * LIBRARY exits the program if the library can't be opened. Probe with
 * exec's OpenLibrary first if the program should survive without it
 * (see submods/maggie/test_maggie.b).
 *
 * The 10 functions that take parameters in FPU registers (MaggieVertex,
 * MaggieNormal, MaggieTexCoord, MaggieTexCoord3, MaggieSetLightPosition,
 * MaggieSetLightDirection, MaggieSetLightCone, MaggieSetLightAttenuation,
 * MaggieDrawSprites, MaggieDrawSpritesUP) are SUBs in the maggie module,
 * because ACE's LIBRARY call mechanism can only load d0-d7/a0-a5.
 * To use them, link the module and open it as well:
 *
 *   REM #using ace:submods/maggie/maggie.o
 *   ...
 *   IF MaggieOpen THEN          ' 0 if maggie.library is missing
 *     LIBRARY "maggie.library"
 *     ...
 *     LIBRARY CLOSE "maggie.library"
 *     MaggieClose
 *   END IF
 *
 * MaggieOpen does not exit the program when the library is missing, so it
 * also serves as the availability check before LIBRARY.
 *
 * Notes:
 *   - Library functions without parameters are called without
 *     parentheses: "MaggieBeginScene", "zbuf = MaggieGetDepthBuffer".
 *   - SINGLE is IEEE 754, which is the float format Maggie expects.
 *   - Buffer and texture handles are SHORTINT. MAGGIE_INVALID_HANDLE (-1)
 *     is returned when an allocation fails.
 *   - Older library versions (1.30) do not range-check handles or
 *     texture sizes. Only pass handles the library returned, and
 *     texture sizes 5 to 10.
 *   - MaggieUploadVertexBuffer rewrites the vertex data it is given
 *     (1.30 scales u/v and replaces the colour). Refill the data
 *     before uploading it a second time.
 *   - Screen space: negative y is up. Triangles and polygons are
 *     culled by winding order (MAGGIE_DRAWMODE_CULL_CCW inverts it).
 *   - Buffers and textures are global to the library. Free them before
 *     the program exits.
 *   - Nothing is drawn until a texture is bound with MaggieSetTexture.
 *   - The default render target is 16 bit. Add MAGGIE_DRAWMODE_32BIT for a
 *     32 bit target.
 *   - Matrices are 16 SINGLEs (4x4), passed by address.
 *}

{* --- Draw mode flags (MaggieSetDrawMode), combine with OR --- *}
CONST MAGGIE_DRAWMODE_NORMAL           = &H0000
CONST MAGGIE_DRAWMODE_DEPTHBUFFER      = &H0001
CONST MAGGIE_DRAWMODE_BILINEAR         = &H0002
CONST MAGGIE_DRAWMODE_32BIT            = &H0004
CONST MAGGIE_DRAWMODE_LIGHTING         = &H0008
CONST MAGGIE_DRAWMODE_CULL_CCW         = &H0010
CONST MAGGIE_DRAWMODE_MIPMAP           = &H0080
CONST MAGGIE_DRAWMODE_AFFINE_MAPPING   = &H1000

{* Newer than maggie.library 1.30 (the version in SAGADriver 3.4).
   PERPIXEL needs the divide core in the FPGA. *}
CONST MAGGIE_DRAWMODE_CLAMP            = &H0800
CONST MAGGIE_DRAWMODE_PERPIXEL_MAPPING = &H0400
CONST MAGGIE_DRAWMODE_DEPTH_MASK       = &H2000

CONST MAGGIE_DRAWMODE_BLEND_REPLACE    = &H0000
CONST MAGGIE_DRAWMODE_BLEND_ADD        = &H0100
CONST MAGGIE_DRAWMODE_BLEND_MUL        = &H0200
CONST MAGGIE_DRAWMODE_BLEND_MASK       = &H0300

CONST MAGGIE_DRAWMODE_TEXGEN_UV        = &H0000
CONST MAGGIE_DRAWMODE_TEXGEN_POS       = &H0020
CONST MAGGIE_DRAWMODE_TEXGEN_NORMAL    = &H0040
CONST MAGGIE_DRAWMODE_TEXGEN_REFLECT   = &H0060
CONST MAGGIE_DRAWMODE_TEXGEN_MASK      = &H0060

{* --- Clear flags (MaggieClear) --- *}
CONST MAGGIE_CLEAR_COLOUR = &H0001
CONST MAGGIE_CLEAR_DEPTH  = &H0002

{* --- Texture formats (MaggieUploadTexture) --- *}
CONST MAGGIE_TEXFMT_DXT1 = &H0000
CONST MAGGIE_TEXFMT_RGB  = &H0001
CONST MAGGIE_TEXFMT_RGBA = &H0002
CONST MAGGIE_TEXFMT_MASK = &H00FF
CONST MAGGIE_TEXCOMP_HQ  = 32768

{* --- Lights (MaggieSetLightType) --- *}
CONST MAGGIE_MAX_LIGHTS        = 8
CONST MAGGIE_LIGHT_OFF         = 0
CONST MAGGIE_LIGHT_POINT       = 1
CONST MAGGIE_LIGHT_DIRECTIONAL = 2
CONST MAGGIE_LIGHT_SPOT        = 3
CONST MAGGIE_LIGHT_AMBIENT     = 4

{* --- Limits --- *}
CONST MAGGIE_MAX_POLYSIZE   = 256
CONST MAGGIE_INVALID_HANDLE = -1

{* Polygon separator in index buffers for the DrawIndexedPolygons calls.
   As a SHORTINT this is -1 (bit pattern $FFFF). *}
CONST MAGGIE_POLY_END = -1

{* --- Vertex formats --- *}

{* 40 bytes. Used by the vertex buffer upload and the UP draw calls. *}
STRUCT MaggieVertex
  SINGLE  x
  SINGLE  y
  SINGLE  z
  SINGLE  nx
  SINGLE  ny
  SINGLE  nz
  SINGLE  u
  SINGLE  v
  SINGLE  w
  LONGINT colour
END STRUCT

{* 16 bytes. Used by the sprite draw calls. *}
STRUCT MaggieSpriteVertex
  SINGLE  x
  SINGLE  y
  SINGLE  z
  LONGINT colour
END STRUCT

{* 4x4 matrix, 64 bytes: row i, column j is member m<i><j>. Pass a
   DECLARE STRUCT MaggieMat4 variable itself where an ADDRESS is wanted. *}
STRUCT MaggieMat4
  SINGLE m00
  SINGLE m01
  SINGLE m02
  SINGLE m03
  SINGLE m10
  SINGLE m11
  SINGLE m12
  SINGLE m13
  SINGLE m20
  SINGLE m21
  SINGLE m22
  SINGLE m23
  SINGLE m30
  SINGLE m31
  SINGLE m32
  SINGLE m33
END STRUCT

{* --- Screen and drawing setup --- *}
DECLARE FUNCTION MaggieSetScreenMemory( ADDRESS pixels, LONGINT xres, LONGINT yres ) LIBRARY maggie
DECLARE FUNCTION MaggieSetTexture( LONGINT unit, LONGINT txtr ) LIBRARY maggie
DECLARE FUNCTION MaggieSetDrawMode( LONGINT mode ) LIBRARY maggie
DECLARE FUNCTION MaggieSetRGB( LONGINT rgb ) LIBRARY maggie
DECLARE FUNCTION MaggieScissor( LONGINT x0, LONGINT y0, LONGINT x1, LONGINT y1 ) LIBRARY maggie

{* --- Depth buffer (live 16 bit w-buffer, owned by the library) --- *}
DECLARE FUNCTION ADDRESS MaggieGetDepthBuffer() LIBRARY maggie

{* --- Matrices: address of 16 SINGLEs --- *}
DECLARE FUNCTION MaggieSetWorldMatrix( ADDRESS matrix ) LIBRARY maggie
DECLARE FUNCTION MaggieSetViewMatrix( ADDRESS matrix ) LIBRARY maggie
DECLARE FUNCTION MaggieSetPerspectiveMatrix( ADDRESS matrix ) LIBRARY maggie

{* --- Scene (library lock) --- *}
DECLARE FUNCTION MaggieBeginScene() LIBRARY maggie
DECLARE FUNCTION MaggieEndScene() LIBRARY maggie

{* --- Clearing --- *}
DECLARE FUNCTION MaggieClear( LONGINT buffers ) LIBRARY maggie
DECLARE FUNCTION MaggieClearColour( LONGINT colour ) LIBRARY maggie
DECLARE FUNCTION MaggieClearDepth( LONGINT depth ) LIBRARY maggie

{* --- Vertex buffers --- *}
DECLARE FUNCTION SHORTINT MaggieAllocateVertexBuffer( LONGINT nVerts ) LIBRARY maggie
DECLARE FUNCTION MaggieUploadVertexBuffer( LONGINT vBuffer, ADDRESS vtx, LONGINT startVtx, LONGINT nVerts ) LIBRARY maggie
DECLARE FUNCTION MaggieFreeVertexBuffer( LONGINT vBuffer ) LIBRARY maggie
DECLARE FUNCTION MaggieSetVertexBuffer( LONGINT vBuffer ) LIBRARY maggie

{* Single attribute uploads: positions/normals are 3 SINGLEs per vertex,
   colours 1 LONGINT per vertex. *}
DECLARE FUNCTION MaggieUploadVertexPositions( LONGINT vBuffer, ADDRESS positions, LONGINT startVtx, LONGINT nVerts ) LIBRARY maggie
DECLARE FUNCTION MaggieUploadVertexNormals( LONGINT vBuffer, ADDRESS normals, LONGINT startVtx, LONGINT nVerts ) LIBRARY maggie
DECLARE FUNCTION MaggieUploadVertexTexCoords2( LONGINT vBuffer, ADDRESS uvs, LONGINT startVtx, LONGINT nVerts ) LIBRARY maggie
DECLARE FUNCTION MaggieUploadVertexTexCoords3( LONGINT vBuffer, ADDRESS uvs, LONGINT startVtx, LONGINT nVerts ) LIBRARY maggie
DECLARE FUNCTION MaggieUploadVertexColours( LONGINT vBuffer, ADDRESS colours, LONGINT startVtx, LONGINT nVerts ) LIBRARY maggie

{* --- Index buffers: SHORTINT (16 bit) entries --- *}
DECLARE FUNCTION SHORTINT MaggieAllocateIndexBuffer( LONGINT nIndx ) LIBRARY maggie
DECLARE FUNCTION MaggieUploadIndexBuffer( LONGINT iBuffer, ADDRESS indx, LONGINT startIndx, LONGINT nIndx ) LIBRARY maggie
DECLARE FUNCTION MaggieFreeIndexBuffer( LONGINT iBuffer ) LIBRARY maggie
DECLARE FUNCTION MaggieSetIndexBuffer( LONGINT iBuffer ) LIBRARY maggie

{* --- Textures: square, size is log2 of the edge (5=32 .. 10=1024) --- *}
DECLARE FUNCTION SHORTINT MaggieAllocateTexture( LONGINT texSize ) LIBRARY maggie
DECLARE FUNCTION MaggieUploadTexture( LONGINT txtr, LONGINT mipmap, ADDRESS texData, LONGINT format ) LIBRARY maggie
DECLARE FUNCTION MaggieFreeTexture( LONGINT txtr ) LIBRARY maggie

{* --- Drawing from bound buffers --- *}
DECLARE FUNCTION MaggieDrawTriangles( LONGINT startVtx, LONGINT nVtx ) LIBRARY maggie
DECLARE FUNCTION MaggieDrawIndexedTriangles( LONGINT firstVtx, LONGINT nVtx, LONGINT startIndx, LONGINT nIndx ) LIBRARY maggie
DECLARE FUNCTION MaggieDrawIndexedPolygons( LONGINT firstVtx, LONGINT nVtx, LONGINT startIndx, LONGINT nIndx ) LIBRARY maggie

{* --- Drawing from user memory (slower than uploaded buffers) --- *}
DECLARE FUNCTION MaggieDrawTrianglesUP( ADDRESS vtx, LONGINT nVerts ) LIBRARY maggie
DECLARE FUNCTION MaggieDrawIndexedTrianglesUP( ADDRESS vtx, LONGINT nVtx, ADDRESS indx, LONGINT nIndx ) LIBRARY maggie
DECLARE FUNCTION MaggieDrawIndexedPolygonsUP( ADDRESS vtx, LONGINT nVtx, ADDRESS indx, LONGINT nIndx ) LIBRARY maggie

{* --- Span drawing (currently no-ops in the library) --- *}
DECLARE FUNCTION MaggieDrawLinearSpan( ADDRESS spanStart, ADDRESS spanEnd ) LIBRARY maggie
DECLARE FUNCTION MaggieDrawSpan( ADDRESS spanStart, ADDRESS spanEnd ) LIBRARY maggie

{* --- Immediate mode (triangles only, slow) --- *}
DECLARE FUNCTION MaggieBegin() LIBRARY maggie
DECLARE FUNCTION MaggieEnd() LIBRARY maggie
DECLARE FUNCTION MaggieColour( LONGINT col ) LIBRARY maggie

{* --- Lights --- *}
DECLARE FUNCTION MaggieSetLightType( LONGINT light, LONGINT lightType ) LIBRARY maggie
DECLARE FUNCTION MaggieSetLightColour( LONGINT light, LONGINT colour ) LIBRARY maggie

{* --- maggie module (submods/maggie/maggie.o) --- *}

{* Matrix helpers, after maggie.library's maggie_vec.h. They need no
   MaggieOpen, but ACE 3.0.1 or later. Angles in radians. MaggieMatPerspective: fov is the horizontal
   field of view in degrees, aspect is height / width of the target.
   MaggieMatMul: res applies mb first, then ma; res may be ma or mb. *}
DECLARE SUB MaggieMatIdentity(ADDRESS res) EXTERNAL
DECLARE SUB MaggieMatRotateX(ADDRESS res, SINGLE angle) EXTERNAL
DECLARE SUB MaggieMatRotateY(ADDRESS res, SINGLE angle) EXTERNAL
DECLARE SUB MaggieMatRotateZ(ADDRESS res, SINGLE angle) EXTERNAL
DECLARE SUB MaggieMatTranslate(ADDRESS res, SINGLE x, SINGLE y, SINGLE z) EXTERNAL
DECLARE SUB MaggieMatPerspective(ADDRESS res, SINGLE fov, SINGLE aspect, ~
                              SINGLE zNear, SINGLE zFar) EXTERNAL
DECLARE SUB MaggieMatMul(ADDRESS res, ADDRESS ma, ADDRESS mb) EXTERNAL

{* Opens maggie.library for the SUBs below. Returns -1, or 0 if the
   library is not available. *}
DECLARE SUB LONGINT MaggieOpen EXTERNAL
DECLARE SUB MaggieClose EXTERNAL

{* Immediate mode: MaggieVertex submits a vertex with the current normal,
   texture coordinate and colour. texReg must be 0. *}
DECLARE SUB MaggieVertex(SINGLE x, SINGLE y, SINGLE z) EXTERNAL
DECLARE SUB MaggieNormal(SINGLE x, SINGLE y, SINGLE z) EXTERNAL
DECLARE SUB MaggieTexCoord(LONGINT texReg, SINGLE u, SINGLE v) EXTERNAL
DECLARE SUB MaggieTexCoord3(LONGINT texReg, SINGLE u, SINGLE v, SINGLE w) EXTERNAL

{* Lights *}
DECLARE SUB MaggieSetLightPosition(LONGINT light, SINGLE x, SINGLE y, SINGLE z) EXTERNAL
DECLARE SUB MaggieSetLightDirection(LONGINT light, SINGLE x, SINGLE y, SINGLE z) EXTERNAL
DECLARE SUB MaggieSetLightCone(LONGINT light, SINGLE phi) EXTERNAL
DECLARE SUB MaggieSetLightAttenuation(LONGINT light, SINGLE attenuation) EXTERNAL

{* Sprites: vtx points to MaggieSpriteVertex entries *}
DECLARE SUB MaggieDrawSprites(LONGINT startVtx, LONGINT nSprites, SINGLE spriteSize) EXTERNAL
DECLARE SUB MaggieDrawSpritesUP(ADDRESS vtx, LONGINT nSprites, SINGLE spriteSize) EXTERNAL

#endif
