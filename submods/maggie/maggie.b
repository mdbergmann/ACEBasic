{*
** maggie.b - Maggie 3D submodule for ACE BASIC
**
** Wrappers for the maggie.library functions that take parameters in
** FPU registers. ACE's LIBRARY call mechanism can only load d0-d7 and
** a0-a5, so these are SUBs that load fp0-fp2 in an ASSEM block and
** call the library by offset. They carry the library's own function
** names, so all of maggie.library reads the same in a program.
**
** The module holds its own library base: call MagOpen once before any
** wrapper and MagClose at the end. A wrapper called without an open
** library does nothing.
**
** Requires: maggie.library, a CPU with FPU (Vampire 68080).
**
** Each wrapper passes its parameters through module-level variables
** (BSS names _modv__MAG*), so the wrappers are not reentrant.
*}

{ ============== Module state ============== }

LONGINT _magBase         ' maggie.library base, 0 = not open

' ASSEM register transfer variables
LONGINT _magA0
LONGINT _magA1
LONGINT _magD0
LONGINT _magD1
SINGLE  _magF0
SINGLE  _magF1
SINGLE  _magF2

{ ============== Internal: exec library calls ============== }

SUB LONGINT _MagExecOpenLib(ADDRESS libName, LONGINT ver)
  SHARED _magA1, _magD0

  _magA1 = libName
  _magD0 = ver

  ASSEM
    movem.l d0-d1/a0-a1/a6,-(sp)
    move.l  _modv__MAGA1,a1
    move.l  _modv__MAGD0,d0
    move.l  4,a6
    jsr     -552(a6)
    move.l  d0,_modv__MAGD0
    movem.l (sp)+,d0-d1/a0-a1/a6
  END ASSEM

  _MagExecOpenLib = _magD0
END SUB

SUB _MagExecCloseLib(ADDRESS libBase)
  SHARED _magA1

  _magA1 = libBase

  ASSEM
    movem.l d0-d1/a0-a1/a6,-(sp)
    move.l  _modv__MAGA1,a1
    move.l  4,a6
    jsr     -414(a6)
    movem.l (sp)+,d0-d1/a0-a1/a6
  END ASSEM
END SUB

{ ============== Lifecycle ============== }

{* Open maggie.library for the wrappers. Returns -1 on success, 0 if
   the library is not available. Safe to call more than once. *}
SUB LONGINT MagOpen EXTERNAL
  SHARED _magBase

  IF _magBase = 0 THEN
    _magBase = _MagExecOpenLib(SADD("maggie.library" + CHR$(0)), 0&)
  END IF

  IF _magBase = 0 THEN
    MagOpen = 0
  ELSE
    MagOpen = -1
  END IF
END SUB

SUB MagClose EXTERNAL
  SHARED _magBase

  IF _magBase <> 0 THEN
    _MagExecCloseLib(_magBase)
    _magBase = 0
  END IF
END SUB

{ ============== FPU-register wrappers ============== }

SUB magVertex(SINGLE x, SINGLE y, SINGLE z) EXTERNAL
  SHARED _magBase, _magF0, _magF1, _magF2

  IF _magBase = 0 THEN EXIT SUB

  _magF0 = x
  _magF1 = y
  _magF2 = z

  ASSEM
    machine 68040
    movem.l d0-d1/a0-a1/a6,-(sp)
    fmovem.x fp2,-(sp)
    fmove.s _modv__MAGF0,fp0
    fmove.s _modv__MAGF1,fp1
    fmove.s _modv__MAGF2,fp2
    move.l  _modv__MAGBASE,a6
    jsr     -216(a6)
    fmovem.x (sp)+,fp2
    movem.l (sp)+,d0-d1/a0-a1/a6
  END ASSEM
END SUB

SUB magNormal(SINGLE x, SINGLE y, SINGLE z) EXTERNAL
  SHARED _magBase, _magF0, _magF1, _magF2

  IF _magBase = 0 THEN EXIT SUB

  _magF0 = x
  _magF1 = y
  _magF2 = z

  ASSEM
    machine 68040
    movem.l d0-d1/a0-a1/a6,-(sp)
    fmovem.x fp2,-(sp)
    fmove.s _modv__MAGF0,fp0
    fmove.s _modv__MAGF1,fp1
    fmove.s _modv__MAGF2,fp2
    move.l  _modv__MAGBASE,a6
    jsr     -222(a6)
    fmovem.x (sp)+,fp2
    movem.l (sp)+,d0-d1/a0-a1/a6
  END ASSEM
END SUB

SUB magTexCoord(LONGINT texReg, SINGLE u, SINGLE v) EXTERNAL
  SHARED _magBase, _magD0, _magF0, _magF1

  IF _magBase = 0 THEN EXIT SUB

  _magD0 = texReg
  _magF0 = u
  _magF1 = v

  ASSEM
    machine 68040
    movem.l d0-d1/a0-a1/a6,-(sp)
    move.l  _modv__MAGD0,d0
    fmove.s _modv__MAGF0,fp0
    fmove.s _modv__MAGF1,fp1
    move.l  _modv__MAGBASE,a6
    jsr     -228(a6)
    movem.l (sp)+,d0-d1/a0-a1/a6
  END ASSEM
END SUB

SUB magTexCoord3(LONGINT texReg, SINGLE u, SINGLE v, SINGLE w) EXTERNAL
  SHARED _magBase, _magD0, _magF0, _magF1, _magF2

  IF _magBase = 0 THEN EXIT SUB

  _magD0 = texReg
  _magF0 = u
  _magF1 = v
  _magF2 = w

  ASSEM
    machine 68040
    movem.l d0-d1/a0-a1/a6,-(sp)
    fmovem.x fp2,-(sp)
    move.l  _modv__MAGD0,d0
    fmove.s _modv__MAGF0,fp0
    fmove.s _modv__MAGF1,fp1
    fmove.s _modv__MAGF2,fp2
    move.l  _modv__MAGBASE,a6
    jsr     -234(a6)
    fmovem.x (sp)+,fp2
    movem.l (sp)+,d0-d1/a0-a1/a6
  END ASSEM
END SUB

SUB magSetLightPosition(LONGINT light, SINGLE x, SINGLE y, SINGLE z) EXTERNAL
  SHARED _magBase, _magD0, _magF0, _magF1, _magF2

  IF _magBase = 0 THEN EXIT SUB

  _magD0 = light
  _magF0 = x
  _magF1 = y
  _magF2 = z

  ASSEM
    machine 68040
    movem.l d0-d1/a0-a1/a6,-(sp)
    fmovem.x fp2,-(sp)
    move.l  _modv__MAGD0,d0
    fmove.s _modv__MAGF0,fp0
    fmove.s _modv__MAGF1,fp1
    fmove.s _modv__MAGF2,fp2
    move.l  _modv__MAGBASE,a6
    jsr     -258(a6)
    fmovem.x (sp)+,fp2
    movem.l (sp)+,d0-d1/a0-a1/a6
  END ASSEM
END SUB

SUB magSetLightDirection(LONGINT light, SINGLE x, SINGLE y, SINGLE z) EXTERNAL
  SHARED _magBase, _magD0, _magF0, _magF1, _magF2

  IF _magBase = 0 THEN EXIT SUB

  _magD0 = light
  _magF0 = x
  _magF1 = y
  _magF2 = z

  ASSEM
    machine 68040
    movem.l d0-d1/a0-a1/a6,-(sp)
    fmovem.x fp2,-(sp)
    move.l  _modv__MAGD0,d0
    fmove.s _modv__MAGF0,fp0
    fmove.s _modv__MAGF1,fp1
    fmove.s _modv__MAGF2,fp2
    move.l  _modv__MAGBASE,a6
    jsr     -264(a6)
    fmovem.x (sp)+,fp2
    movem.l (sp)+,d0-d1/a0-a1/a6
  END ASSEM
END SUB

SUB magSetLightCone(LONGINT light, SINGLE phi) EXTERNAL
  SHARED _magBase, _magD0, _magF0

  IF _magBase = 0 THEN EXIT SUB

  _magD0 = light
  _magF0 = phi

  ASSEM
    machine 68040
    movem.l d0-d1/a0-a1/a6,-(sp)
    move.l  _modv__MAGD0,d0
    fmove.s _modv__MAGF0,fp0
    move.l  _modv__MAGBASE,a6
    jsr     -270(a6)
    movem.l (sp)+,d0-d1/a0-a1/a6
  END ASSEM
END SUB

SUB magSetLightAttenuation(LONGINT light, SINGLE attenuation) EXTERNAL
  SHARED _magBase, _magD0, _magF0

  IF _magBase = 0 THEN EXIT SUB

  _magD0 = light
  _magF0 = attenuation

  ASSEM
    machine 68040
    movem.l d0-d1/a0-a1/a6,-(sp)
    move.l  _modv__MAGD0,d0
    fmove.s _modv__MAGF0,fp0
    move.l  _modv__MAGBASE,a6
    jsr     -276(a6)
    movem.l (sp)+,d0-d1/a0-a1/a6
  END ASSEM
END SUB

SUB magDrawSprites(LONGINT startVtx, LONGINT nSprites, SINGLE spriteSize) EXTERNAL
  SHARED _magBase, _magD0, _magD1, _magF0

  IF _magBase = 0 THEN EXIT SUB

  _magD0 = startVtx
  _magD1 = nSprites
  _magF0 = spriteSize

  ASSEM
    machine 68040
    movem.l d0-d1/a0-a1/a6,-(sp)
    move.l  _modv__MAGD0,d0
    move.l  _modv__MAGD1,d1
    fmove.s _modv__MAGF0,fp0
    move.l  _modv__MAGBASE,a6
    jsr     -306(a6)
    movem.l (sp)+,d0-d1/a0-a1/a6
  END ASSEM
END SUB

SUB magDrawSpritesUP(ADDRESS vtx, LONGINT nSprites, SINGLE spriteSize) EXTERNAL
  SHARED _magBase, _magA0, _magD0, _magF0

  IF _magBase = 0 THEN EXIT SUB

  _magA0 = vtx
  _magD0 = nSprites
  _magF0 = spriteSize

  ASSEM
    machine 68040
    movem.l d0-d1/a0-a1/a6,-(sp)
    move.l  _modv__MAGA0,a0
    move.l  _modv__MAGD0,d0
    fmove.s _modv__MAGF0,fp0
    move.l  _modv__MAGBASE,a6
    jsr     -312(a6)
    movem.l (sp)+,d0-d1/a0-a1/a6
  END ASSEM
END SUB
