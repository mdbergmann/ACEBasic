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
 * The 10 functions that take parameters in FPU registers (magVertex,
 * magNormal, magTexCoord, magTexCoord3, magSetLightPosition,
 * magSetLightDirection, magSetLightCone, magSetLightAttenuation,
 * magDrawSprites, magDrawSpritesUP) are SUBs in the maggie module,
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
 *     parentheses: "magBeginScene", "zbuf = magGetDepthBuffer".
 *   - SINGLE is IEEE 754, which is the float format Maggie expects.
 *   - Buffer and texture handles are SHORTINT. MAG_INVALID_HANDLE (-1)
 *     is returned when an allocation fails.
 *   - Older library versions (1.30) do not range-check handles or
 *     texture sizes. Only pass handles the library returned, and
 *     texture sizes 5 to 10.
 *   - magUploadVertexBuffer rewrites the vertex data it is given
 *     (1.30 scales u/v and replaces the colour). Refill the data
 *     before uploading it a second time.
 *   - Screen space: negative y is up. Triangles and polygons are
 *     culled by winding order (MAG_DRAWMODE_CULL_CCW inverts it).
 *   - Buffers and textures are global to the library. Free them before
 *     the program exits.
 *   - Nothing is drawn until a texture is bound with magSetTexture.
 *   - The default render target is 16 bit. Add MAG_DRAWMODE_32BIT for a
 *     32 bit target.
 *   - Matrices are 16 SINGLEs (4x4), passed by address.
 *}

{* --- Draw mode flags (magSetDrawMode), combine with OR --- *}
CONST MAG_DRAWMODE_NORMAL           = &H0000
CONST MAG_DRAWMODE_DEPTHBUFFER      = &H0001
CONST MAG_DRAWMODE_BILINEAR         = &H0002
CONST MAG_DRAWMODE_32BIT            = &H0004
CONST MAG_DRAWMODE_LIGHTING         = &H0008
CONST MAG_DRAWMODE_CULL_CCW         = &H0010
CONST MAG_DRAWMODE_MIPMAP           = &H0080
CONST MAG_DRAWMODE_AFFINE_MAPPING   = &H1000

{* Newer than maggie.library 1.30 (the version in SAGADriver 3.4).
   PERPIXEL needs the divide core in the FPGA. *}
CONST MAG_DRAWMODE_CLAMP            = &H0800
CONST MAG_DRAWMODE_PERPIXEL_MAPPING = &H0400
CONST MAG_DRAWMODE_DEPTH_MASK       = &H2000

CONST MAG_DRAWMODE_BLEND_REPLACE    = &H0000
CONST MAG_DRAWMODE_BLEND_ADD        = &H0100
CONST MAG_DRAWMODE_BLEND_MUL        = &H0200
CONST MAG_DRAWMODE_BLEND_MASK       = &H0300

CONST MAG_DRAWMODE_TEXGEN_UV        = &H0000
CONST MAG_DRAWMODE_TEXGEN_POS       = &H0020
CONST MAG_DRAWMODE_TEXGEN_NORMAL    = &H0040
CONST MAG_DRAWMODE_TEXGEN_REFLECT   = &H0060
CONST MAG_DRAWMODE_TEXGEN_MASK      = &H0060

{* --- Clear flags (magClear) --- *}
CONST MAG_CLEAR_COLOUR = &H0001
CONST MAG_CLEAR_DEPTH  = &H0002

{* --- Texture formats (magUploadTexture) --- *}
CONST MAG_TEXFMT_DXT1 = &H0000
CONST MAG_TEXFMT_RGB  = &H0001
CONST MAG_TEXFMT_RGBA = &H0002
CONST MAG_TEXFMT_MASK = &H00FF
CONST MAG_TEXCOMP_HQ  = 32768

{* --- Lights (magSetLightType) --- *}
CONST MAG_MAX_LIGHTS        = 8
CONST MAG_LIGHT_OFF         = 0
CONST MAG_LIGHT_POINT       = 1
CONST MAG_LIGHT_DIRECTIONAL = 2
CONST MAG_LIGHT_SPOT        = 3
CONST MAG_LIGHT_AMBIENT     = 4

{* --- Limits --- *}
CONST MAG_MAX_POLYSIZE   = 256
CONST MAG_INVALID_HANDLE = -1

{* Polygon separator in index buffers for the DrawIndexedPolygons calls.
   As a SHORTINT this is -1 (bit pattern $FFFF). *}
CONST MAG_POLY_END = -1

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
DECLARE FUNCTION magSetScreenMemory( ADDRESS pixels, LONGINT xres, LONGINT yres ) LIBRARY maggie
DECLARE FUNCTION magSetTexture( LONGINT unit, LONGINT txtr ) LIBRARY maggie
DECLARE FUNCTION magSetDrawMode( LONGINT mode ) LIBRARY maggie
DECLARE FUNCTION magSetRGB( LONGINT rgb ) LIBRARY maggie
DECLARE FUNCTION magScissor( LONGINT x0, LONGINT y0, LONGINT x1, LONGINT y1 ) LIBRARY maggie

{* --- Depth buffer (live 16 bit w-buffer, owned by the library) --- *}
DECLARE FUNCTION ADDRESS magGetDepthBuffer() LIBRARY maggie

{* --- Matrices: address of 16 SINGLEs --- *}
DECLARE FUNCTION magSetWorldMatrix( ADDRESS matrix ) LIBRARY maggie
DECLARE FUNCTION magSetViewMatrix( ADDRESS matrix ) LIBRARY maggie
DECLARE FUNCTION magSetPerspectiveMatrix( ADDRESS matrix ) LIBRARY maggie

{* --- Scene (library lock) --- *}
DECLARE FUNCTION magBeginScene() LIBRARY maggie
DECLARE FUNCTION magEndScene() LIBRARY maggie

{* --- Clearing --- *}
DECLARE FUNCTION magClear( LONGINT buffers ) LIBRARY maggie
DECLARE FUNCTION magClearColour( LONGINT colour ) LIBRARY maggie
DECLARE FUNCTION magClearDepth( LONGINT depth ) LIBRARY maggie

{* --- Vertex buffers --- *}
DECLARE FUNCTION SHORTINT magAllocateVertexBuffer( LONGINT nVerts ) LIBRARY maggie
DECLARE FUNCTION magUploadVertexBuffer( LONGINT vBuffer, ADDRESS vtx, LONGINT startVtx, LONGINT nVerts ) LIBRARY maggie
DECLARE FUNCTION magFreeVertexBuffer( LONGINT vBuffer ) LIBRARY maggie
DECLARE FUNCTION magSetVertexBuffer( LONGINT vBuffer ) LIBRARY maggie

{* Single attribute uploads: positions/normals are 3 SINGLEs per vertex,
   colours 1 LONGINT per vertex. *}
DECLARE FUNCTION magUploadVertexPositions( LONGINT vBuffer, ADDRESS positions, LONGINT startVtx, LONGINT nVerts ) LIBRARY maggie
DECLARE FUNCTION magUploadVertexNormals( LONGINT vBuffer, ADDRESS normals, LONGINT startVtx, LONGINT nVerts ) LIBRARY maggie
DECLARE FUNCTION magUploadVertexTexCoords2( LONGINT vBuffer, ADDRESS uvs, LONGINT startVtx, LONGINT nVerts ) LIBRARY maggie
DECLARE FUNCTION magUploadVertexTexCoords3( LONGINT vBuffer, ADDRESS uvs, LONGINT startVtx, LONGINT nVerts ) LIBRARY maggie
DECLARE FUNCTION magUploadVertexColours( LONGINT vBuffer, ADDRESS colours, LONGINT startVtx, LONGINT nVerts ) LIBRARY maggie

{* --- Index buffers: SHORTINT (16 bit) entries --- *}
DECLARE FUNCTION SHORTINT magAllocateIndexBuffer( LONGINT nIndx ) LIBRARY maggie
DECLARE FUNCTION magUploadIndexBuffer( LONGINT iBuffer, ADDRESS indx, LONGINT startIndx, LONGINT nIndx ) LIBRARY maggie
DECLARE FUNCTION magFreeIndexBuffer( LONGINT iBuffer ) LIBRARY maggie
DECLARE FUNCTION magSetIndexBuffer( LONGINT iBuffer ) LIBRARY maggie

{* --- Textures: square, size is log2 of the edge (5=32 .. 10=1024) --- *}
DECLARE FUNCTION SHORTINT magAllocateTexture( LONGINT texSize ) LIBRARY maggie
DECLARE FUNCTION magUploadTexture( LONGINT txtr, LONGINT mipmap, ADDRESS texData, LONGINT format ) LIBRARY maggie
DECLARE FUNCTION magFreeTexture( LONGINT txtr ) LIBRARY maggie

{* --- Drawing from bound buffers --- *}
DECLARE FUNCTION magDrawTriangles( LONGINT startVtx, LONGINT nVtx ) LIBRARY maggie
DECLARE FUNCTION magDrawIndexedTriangles( LONGINT firstVtx, LONGINT nVtx, LONGINT startIndx, LONGINT nIndx ) LIBRARY maggie
DECLARE FUNCTION magDrawIndexedPolygons( LONGINT firstVtx, LONGINT nVtx, LONGINT startIndx, LONGINT nIndx ) LIBRARY maggie

{* --- Drawing from user memory (slower than uploaded buffers) --- *}
DECLARE FUNCTION magDrawTrianglesUP( ADDRESS vtx, LONGINT nVerts ) LIBRARY maggie
DECLARE FUNCTION magDrawIndexedTrianglesUP( ADDRESS vtx, LONGINT nVtx, ADDRESS indx, LONGINT nIndx ) LIBRARY maggie
DECLARE FUNCTION magDrawIndexedPolygonsUP( ADDRESS vtx, LONGINT nVtx, ADDRESS indx, LONGINT nIndx ) LIBRARY maggie

{* --- Span drawing (currently no-ops in the library) --- *}
DECLARE FUNCTION magDrawLinearSpan( ADDRESS spanStart, ADDRESS spanEnd ) LIBRARY maggie
DECLARE FUNCTION magDrawSpan( ADDRESS spanStart, ADDRESS spanEnd ) LIBRARY maggie

{* --- Immediate mode (triangles only, slow) --- *}
DECLARE FUNCTION magBegin() LIBRARY maggie
DECLARE FUNCTION magEnd() LIBRARY maggie
DECLARE FUNCTION magColour( LONGINT col ) LIBRARY maggie

{* --- Lights --- *}
DECLARE FUNCTION magSetLightType( LONGINT light, LONGINT lightType ) LIBRARY maggie
DECLARE FUNCTION magSetLightColour( LONGINT light, LONGINT colour ) LIBRARY maggie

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

{* Immediate mode: magVertex submits a vertex with the current normal,
   texture coordinate and colour. texReg must be 0. *}
DECLARE SUB magVertex(SINGLE x, SINGLE y, SINGLE z) EXTERNAL
DECLARE SUB magNormal(SINGLE x, SINGLE y, SINGLE z) EXTERNAL
DECLARE SUB magTexCoord(LONGINT texReg, SINGLE u, SINGLE v) EXTERNAL
DECLARE SUB magTexCoord3(LONGINT texReg, SINGLE u, SINGLE v, SINGLE w) EXTERNAL

{* Lights *}
DECLARE SUB magSetLightPosition(LONGINT light, SINGLE x, SINGLE y, SINGLE z) EXTERNAL
DECLARE SUB magSetLightDirection(LONGINT light, SINGLE x, SINGLE y, SINGLE z) EXTERNAL
DECLARE SUB magSetLightCone(LONGINT light, SINGLE phi) EXTERNAL
DECLARE SUB magSetLightAttenuation(LONGINT light, SINGLE attenuation) EXTERNAL

{* Sprites: vtx points to MaggieSpriteVertex entries *}
DECLARE SUB magDrawSprites(LONGINT startVtx, LONGINT nSprites, SINGLE spriteSize) EXTERNAL
DECLARE SUB magDrawSpritesUP(ADDRESS vtx, LONGINT nSprites, SINGLE spriteSize) EXTERNAL

#endif
