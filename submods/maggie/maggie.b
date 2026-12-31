{*
** maggie.b - Maggie 3D submodule for ACE BASIC
**
** Wrappers for the maggie.library functions that take parameters in
** FPU registers. ACE's LIBRARY call mechanism can only load d0-d7 and
** a0-a5, so these are SUBs that load fp0-fp2 in an ASSEM block and
** call the library by offset. They carry the library's own function
** names, so all of maggie.library reads the same in a program.
**
** The module holds its own library base: call MaggieOpen once before any
** wrapper and MaggieClose at the end. A wrapper called without an open
** library does nothing.
**
** It also provides 4x4 matrix helpers (MaggieMat...) for the world, view
** and perspective matrices.
**
** Requires: maggie.library, a CPU with FPU (Vampire 68080).
**
** Each wrapper passes its parameters through module-level variables
** (BSS names _modv__MAGGIE*), so the wrappers are not reentrant.
*}

{ ============== Types ============== }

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

{ ============== Module state ============== }

LONGINT _maggieBase         ' maggie.library base, 0 = not open

' ASSEM register transfer variables
LONGINT _maggieA0
LONGINT _maggieA1
LONGINT _maggieD0
LONGINT _maggieD1
SINGLE  _maggieF0
SINGLE  _maggieF1
SINGLE  _maggieF2

{ ============== Internal: exec library calls ============== }

SUB LONGINT _MaggieExecOpenLib(ADDRESS libName, LONGINT ver)
  SHARED _maggieA1, _maggieD0

  _maggieA1 = libName
  _maggieD0 = ver

  ASSEM
    movem.l d0-d1/a0-a1/a6,-(sp)
    move.l  _modv__MAGGIEA1,a1
    move.l  _modv__MAGGIED0,d0
    move.l  4,a6
    jsr     -552(a6)
    move.l  d0,_modv__MAGGIED0
    movem.l (sp)+,d0-d1/a0-a1/a6
  END ASSEM

  _MaggieExecOpenLib = _maggieD0
END SUB

SUB _MaggieExecCloseLib(ADDRESS libBase)
  SHARED _maggieA1

  _maggieA1 = libBase

  ASSEM
    movem.l d0-d1/a0-a1/a6,-(sp)
    move.l  _modv__MAGGIEA1,a1
    move.l  4,a6
    jsr     -414(a6)
    movem.l (sp)+,d0-d1/a0-a1/a6
  END ASSEM
END SUB

{ ============== Lifecycle ============== }

{* Open maggie.library for the wrappers. Returns -1 on success, 0 if
   the library is not available. Safe to call more than once. *}
SUB LONGINT MaggieOpen EXTERNAL
  SHARED _maggieBase

  IF _maggieBase = 0 THEN
    _maggieBase = _MaggieExecOpenLib(SADD("maggie.library" + CHR$(0)), 0&)
  END IF

  IF _maggieBase = 0 THEN
    MaggieOpen = 0
  ELSE
    MaggieOpen = -1
  END IF
END SUB

SUB MaggieClose EXTERNAL
  SHARED _maggieBase

  IF _maggieBase <> 0 THEN
    _MaggieExecCloseLib(_maggieBase)
    _maggieBase = 0
  END IF
END SUB

{ ============== FPU-register wrappers ============== }

SUB MaggieVertex(SINGLE x, SINGLE y, SINGLE z) EXTERNAL
  SHARED _maggieBase, _maggieF0, _maggieF1, _maggieF2

  IF _maggieBase = 0 THEN EXIT SUB

  _maggieF0 = x
  _maggieF1 = y
  _maggieF2 = z

  ASSEM
    machine 68040
    movem.l d0-d1/a0-a1/a6,-(sp)
    fmovem.x fp2,-(sp)
    fmove.s _modv__MAGGIEF0,fp0
    fmove.s _modv__MAGGIEF1,fp1
    fmove.s _modv__MAGGIEF2,fp2
    move.l  _modv__MAGGIEBASE,a6
    jsr     -216(a6)
    fmovem.x (sp)+,fp2
    movem.l (sp)+,d0-d1/a0-a1/a6
  END ASSEM
END SUB

SUB MaggieNormal(SINGLE x, SINGLE y, SINGLE z) EXTERNAL
  SHARED _maggieBase, _maggieF0, _maggieF1, _maggieF2

  IF _maggieBase = 0 THEN EXIT SUB

  _maggieF0 = x
  _maggieF1 = y
  _maggieF2 = z

  ASSEM
    machine 68040
    movem.l d0-d1/a0-a1/a6,-(sp)
    fmovem.x fp2,-(sp)
    fmove.s _modv__MAGGIEF0,fp0
    fmove.s _modv__MAGGIEF1,fp1
    fmove.s _modv__MAGGIEF2,fp2
    move.l  _modv__MAGGIEBASE,a6
    jsr     -222(a6)
    fmovem.x (sp)+,fp2
    movem.l (sp)+,d0-d1/a0-a1/a6
  END ASSEM
END SUB

SUB MaggieTexCoord(LONGINT texReg, SINGLE u, SINGLE v) EXTERNAL
  SHARED _maggieBase, _maggieD0, _maggieF0, _maggieF1

  IF _maggieBase = 0 THEN EXIT SUB

  _maggieD0 = texReg
  _maggieF0 = u
  _maggieF1 = v

  ASSEM
    machine 68040
    movem.l d0-d1/a0-a1/a6,-(sp)
    move.l  _modv__MAGGIED0,d0
    fmove.s _modv__MAGGIEF0,fp0
    fmove.s _modv__MAGGIEF1,fp1
    move.l  _modv__MAGGIEBASE,a6
    jsr     -228(a6)
    movem.l (sp)+,d0-d1/a0-a1/a6
  END ASSEM
END SUB

SUB MaggieTexCoord3(LONGINT texReg, SINGLE u, SINGLE v, SINGLE w) EXTERNAL
  SHARED _maggieBase, _maggieD0, _maggieF0, _maggieF1, _maggieF2

  IF _maggieBase = 0 THEN EXIT SUB

  _maggieD0 = texReg
  _maggieF0 = u
  _maggieF1 = v
  _maggieF2 = w

  ASSEM
    machine 68040
    movem.l d0-d1/a0-a1/a6,-(sp)
    fmovem.x fp2,-(sp)
    move.l  _modv__MAGGIED0,d0
    fmove.s _modv__MAGGIEF0,fp0
    fmove.s _modv__MAGGIEF1,fp1
    fmove.s _modv__MAGGIEF2,fp2
    move.l  _modv__MAGGIEBASE,a6
    jsr     -234(a6)
    fmovem.x (sp)+,fp2
    movem.l (sp)+,d0-d1/a0-a1/a6
  END ASSEM
END SUB

SUB MaggieSetLightPosition(LONGINT light, SINGLE x, SINGLE y, SINGLE z) EXTERNAL
  SHARED _maggieBase, _maggieD0, _maggieF0, _maggieF1, _maggieF2

  IF _maggieBase = 0 THEN EXIT SUB

  _maggieD0 = light
  _maggieF0 = x
  _maggieF1 = y
  _maggieF2 = z

  ASSEM
    machine 68040
    movem.l d0-d1/a0-a1/a6,-(sp)
    fmovem.x fp2,-(sp)
    move.l  _modv__MAGGIED0,d0
    fmove.s _modv__MAGGIEF0,fp0
    fmove.s _modv__MAGGIEF1,fp1
    fmove.s _modv__MAGGIEF2,fp2
    move.l  _modv__MAGGIEBASE,a6
    jsr     -258(a6)
    fmovem.x (sp)+,fp2
    movem.l (sp)+,d0-d1/a0-a1/a6
  END ASSEM
END SUB

SUB MaggieSetLightDirection(LONGINT light, SINGLE x, SINGLE y, SINGLE z) EXTERNAL
  SHARED _maggieBase, _maggieD0, _maggieF0, _maggieF1, _maggieF2

  IF _maggieBase = 0 THEN EXIT SUB

  _maggieD0 = light
  _maggieF0 = x
  _maggieF1 = y
  _maggieF2 = z

  ASSEM
    machine 68040
    movem.l d0-d1/a0-a1/a6,-(sp)
    fmovem.x fp2,-(sp)
    move.l  _modv__MAGGIED0,d0
    fmove.s _modv__MAGGIEF0,fp0
    fmove.s _modv__MAGGIEF1,fp1
    fmove.s _modv__MAGGIEF2,fp2
    move.l  _modv__MAGGIEBASE,a6
    jsr     -264(a6)
    fmovem.x (sp)+,fp2
    movem.l (sp)+,d0-d1/a0-a1/a6
  END ASSEM
END SUB

SUB MaggieSetLightCone(LONGINT light, SINGLE phi) EXTERNAL
  SHARED _maggieBase, _maggieD0, _maggieF0

  IF _maggieBase = 0 THEN EXIT SUB

  _maggieD0 = light
  _maggieF0 = phi

  ASSEM
    machine 68040
    movem.l d0-d1/a0-a1/a6,-(sp)
    move.l  _modv__MAGGIED0,d0
    fmove.s _modv__MAGGIEF0,fp0
    move.l  _modv__MAGGIEBASE,a6
    jsr     -270(a6)
    movem.l (sp)+,d0-d1/a0-a1/a6
  END ASSEM
END SUB

SUB MaggieSetLightAttenuation(LONGINT light, SINGLE attenuation) EXTERNAL
  SHARED _maggieBase, _maggieD0, _maggieF0

  IF _maggieBase = 0 THEN EXIT SUB

  _maggieD0 = light
  _maggieF0 = attenuation

  ASSEM
    machine 68040
    movem.l d0-d1/a0-a1/a6,-(sp)
    move.l  _modv__MAGGIED0,d0
    fmove.s _modv__MAGGIEF0,fp0
    move.l  _modv__MAGGIEBASE,a6
    jsr     -276(a6)
    movem.l (sp)+,d0-d1/a0-a1/a6
  END ASSEM
END SUB

SUB MaggieDrawSprites(LONGINT startVtx, LONGINT nSprites, SINGLE spriteSize) EXTERNAL
  SHARED _maggieBase, _maggieD0, _maggieD1, _maggieF0

  IF _maggieBase = 0 THEN EXIT SUB

  _maggieD0 = startVtx
  _maggieD1 = nSprites
  _maggieF0 = spriteSize

  ASSEM
    machine 68040
    movem.l d0-d1/a0-a1/a6,-(sp)
    move.l  _modv__MAGGIED0,d0
    move.l  _modv__MAGGIED1,d1
    fmove.s _modv__MAGGIEF0,fp0
    move.l  _modv__MAGGIEBASE,a6
    jsr     -306(a6)
    movem.l (sp)+,d0-d1/a0-a1/a6
  END ASSEM
END SUB

SUB MaggieDrawSpritesUP(ADDRESS vtx, LONGINT nSprites, SINGLE spriteSize) EXTERNAL
  SHARED _maggieBase, _maggieA0, _maggieD0, _maggieF0

  IF _maggieBase = 0 THEN EXIT SUB

  _maggieA0 = vtx
  _maggieD0 = nSprites
  _maggieF0 = spriteSize

  ASSEM
    machine 68040
    movem.l d0-d1/a0-a1/a6,-(sp)
    move.l  _modv__MAGGIEA0,a0
    move.l  _modv__MAGGIED0,d0
    fmove.s _modv__MAGGIEF0,fp0
    move.l  _modv__MAGGIEBASE,a6
    jsr     -312(a6)
    movem.l (sp)+,d0-d1/a0-a1/a6
  END ASSEM
END SUB

{ ============== Matrix helpers ============== }

{* A matrix is 16 SINGLEs, row i column j at index i*4+j: a
   DECLARE STRUCT MaggieMat4 variable, or the address of a 16 element
   SINGLE array. These follow maggie.library's maggie_vec.h, so the
   results are what MaggieSetWorldMatrix and friends expect. They need no
   MaggieOpen. *}

SUB MaggieMatIdentity(ADDRESS res) EXTERNAL
  DECLARE STRUCT MaggieMat4 *r
  r = res
  r->m00 = 1.0 : r->m01 = 0.0 : r->m02 = 0.0 : r->m03 = 0.0
  r->m10 = 0.0 : r->m11 = 1.0 : r->m12 = 0.0 : r->m13 = 0.0
  r->m20 = 0.0 : r->m21 = 0.0 : r->m22 = 1.0 : r->m23 = 0.0
  r->m30 = 0.0 : r->m31 = 0.0 : r->m32 = 0.0 : r->m33 = 1.0
END SUB

{* Angles are in radians. *}
SUB MaggieMatRotateX(ADDRESS res, SINGLE angle) EXTERNAL
  DECLARE STRUCT MaggieMat4 *r
  SINGLE s, c
  r = res
  s = SIN(angle) : c = COS(angle)
  r->m00 = 1.0 : r->m01 = 0.0 : r->m02 = 0.0 : r->m03 = 0.0
  r->m10 = 0.0 : r->m11 = 1.0 : r->m12 = 0.0 : r->m13 = 0.0
  r->m20 = 0.0 : r->m21 = 0.0 : r->m22 = 1.0 : r->m23 = 0.0
  r->m30 = 0.0 : r->m31 = 0.0 : r->m32 = 0.0 : r->m33 = 1.0
  r->m11 = c : r->m12 = s
  r->m21 = -s : r->m22 = c
END SUB

SUB MaggieMatRotateY(ADDRESS res, SINGLE angle) EXTERNAL
  DECLARE STRUCT MaggieMat4 *r
  SINGLE s, c
  r = res
  s = SIN(angle) : c = COS(angle)
  r->m00 = 1.0 : r->m01 = 0.0 : r->m02 = 0.0 : r->m03 = 0.0
  r->m10 = 0.0 : r->m11 = 1.0 : r->m12 = 0.0 : r->m13 = 0.0
  r->m20 = 0.0 : r->m21 = 0.0 : r->m22 = 1.0 : r->m23 = 0.0
  r->m30 = 0.0 : r->m31 = 0.0 : r->m32 = 0.0 : r->m33 = 1.0
  r->m00 = c : r->m02 = -s
  r->m20 = s : r->m22 = c
END SUB

SUB MaggieMatRotateZ(ADDRESS res, SINGLE angle) EXTERNAL
  DECLARE STRUCT MaggieMat4 *r
  SINGLE s, c
  r = res
  s = SIN(angle) : c = COS(angle)
  r->m00 = 1.0 : r->m01 = 0.0 : r->m02 = 0.0 : r->m03 = 0.0
  r->m10 = 0.0 : r->m11 = 1.0 : r->m12 = 0.0 : r->m13 = 0.0
  r->m20 = 0.0 : r->m21 = 0.0 : r->m22 = 1.0 : r->m23 = 0.0
  r->m30 = 0.0 : r->m31 = 0.0 : r->m32 = 0.0 : r->m33 = 1.0
  r->m00 = c : r->m01 = -s
  r->m10 = s : r->m11 = c
END SUB

SUB MaggieMatTranslate(ADDRESS res, SINGLE x, SINGLE y, SINGLE z) EXTERNAL
  DECLARE STRUCT MaggieMat4 *r
  r = res
  r->m00 = 1.0 : r->m01 = 0.0 : r->m02 = 0.0 : r->m03 = 0.0
  r->m10 = 0.0 : r->m11 = 1.0 : r->m12 = 0.0 : r->m13 = 0.0
  r->m20 = 0.0 : r->m21 = 0.0 : r->m22 = 1.0 : r->m23 = 0.0
  r->m30 = 0.0 : r->m31 = 0.0 : r->m32 = 0.0 : r->m33 = 1.0
  r->m30 = x : r->m31 = y : r->m32 = z
END SUB

{* fov is the horizontal field of view in degrees, aspect is
   height / width of the render target. The library uses a 16 bit
   w-buffer, so keep zNear and zFar tight when depth buffering. *}
SUB MaggieMatPerspective(ADDRESS res, SINGLE fov, SINGLE aspect, ~
                      SINGLE zNear, SINGLE zFar) EXTERNAL
  DECLARE STRUCT MaggieMat4 *r
  SINGLE half, w
  r = res
  half = fov * 0.5 * 3.1415927 / 180.0
  w = COS(half) / SIN(half)
  r->m00 = 1.0 : r->m01 = 0.0 : r->m02 = 0.0 : r->m03 = 0.0
  r->m10 = 0.0 : r->m11 = 1.0 : r->m12 = 0.0 : r->m13 = 0.0
  r->m20 = 0.0 : r->m21 = 0.0 : r->m22 = 1.0 : r->m23 = 0.0
  r->m30 = 0.0 : r->m31 = 0.0 : r->m32 = 0.0 : r->m33 = 1.0
  r->m00 = w
  r->m11 = w / aspect
  r->m22 = zFar / (zFar - zNear)
  r->m32 = -zNear * zFar / (zFar - zNear)
  r->m23 = 1.0
  r->m33 = 0.0
END SUB

{* Combines two transforms: res applies mb first, then ma.
   res may be ma or mb. *}
SUB MaggieMatMul(ADDRESS res, ADDRESS ma, ADDRESS mb) EXTERNAL
  DECLARE STRUCT MaggieMat4 *r
  DECLARE STRUCT MaggieMat4 *a
  DECLARE STRUCT MaggieMat4 *b
  DECLARE STRUCT MaggieMat4 t
  a = ma : b = mb
  t->m00 = a->m00 * b->m00 + a->m10 * b->m01 + a->m20 * b->m02 + a->m30 * b->m03
  t->m01 = a->m01 * b->m00 + a->m11 * b->m01 + a->m21 * b->m02 + a->m31 * b->m03
  t->m02 = a->m02 * b->m00 + a->m12 * b->m01 + a->m22 * b->m02 + a->m32 * b->m03
  t->m03 = a->m03 * b->m00 + a->m13 * b->m01 + a->m23 * b->m02 + a->m33 * b->m03
  t->m10 = a->m00 * b->m10 + a->m10 * b->m11 + a->m20 * b->m12 + a->m30 * b->m13
  t->m11 = a->m01 * b->m10 + a->m11 * b->m11 + a->m21 * b->m12 + a->m31 * b->m13
  t->m12 = a->m02 * b->m10 + a->m12 * b->m11 + a->m22 * b->m12 + a->m32 * b->m13
  t->m13 = a->m03 * b->m10 + a->m13 * b->m11 + a->m23 * b->m12 + a->m33 * b->m13
  t->m20 = a->m00 * b->m20 + a->m10 * b->m21 + a->m20 * b->m22 + a->m30 * b->m23
  t->m21 = a->m01 * b->m20 + a->m11 * b->m21 + a->m21 * b->m22 + a->m31 * b->m23
  t->m22 = a->m02 * b->m20 + a->m12 * b->m21 + a->m22 * b->m22 + a->m32 * b->m23
  t->m23 = a->m03 * b->m20 + a->m13 * b->m21 + a->m23 * b->m22 + a->m33 * b->m23
  t->m30 = a->m00 * b->m30 + a->m10 * b->m31 + a->m20 * b->m32 + a->m30 * b->m33
  t->m31 = a->m01 * b->m30 + a->m11 * b->m31 + a->m21 * b->m32 + a->m31 * b->m33
  t->m32 = a->m02 * b->m30 + a->m12 * b->m31 + a->m22 * b->m32 + a->m32 * b->m33
  t->m33 = a->m03 * b->m30 + a->m13 * b->m31 + a->m23 * b->m32 + a->m33 * b->m33
  r = res
  r->m00 = t->m00 : r->m01 = t->m01 : r->m02 = t->m02 : r->m03 = t->m03
  r->m10 = t->m10 : r->m11 = t->m11 : r->m12 = t->m12 : r->m13 = t->m13
  r->m20 = t->m20 : r->m21 = t->m21 : r->m22 = t->m22 : r->m23 = t->m23
  r->m30 = t->m30 : r->m31 = t->m31 : r->m32 = t->m32 : r->m33 = t->m33
END SUB
