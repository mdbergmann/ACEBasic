;
; Data/BSS references for string.s.
; Copyright (C) 1998 David Benn
; 
; Licensed under the Apache License, Version 2.0 (the "License");
; you may not use this file except in compliance with the License.
; You may obtain a copy of the License at
;
;     http://www.apache.org/licenses/LICENSE-2.0
;
; Unless required by applicable law or agreed to in writing, software
; distributed under the License is distributed on an "AS IS" BASIS,
; WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
; See the License for the specific language governing permissions and
; limitations under the License.
;
; Originally released by David Benn under the GNU General Public License
; (version 2 or later). Relicensed under the Apache License 2.0 with the
; permission of David Benn. See the NOTICE file.
;
; Author: David J Benn
;   Date: 19th March 1994,
;	  12th July 1994
;

MAXSTRINGSIZE equ 1024

	xdef	_shorthexfmt
	xdef	_longhexfmt
	xdef	_zerostr
	xdef	_colonstr
	
	xdef	_tmpstring
	xdef	_deststraddr
	xdef	_count
	xdef	_negate
	xdef	_argstring
	xdef	_ucasestring
	xdef	_lcasestring
	xdef	_spacestraddress
	xdef	_stringstraddress
	xdef	_octdigit
	xdef	_bindigit
	xdef	_inkeybuf
	xdef	_rawinpbuf
	xdef	_rawinpaddr
	xdef	_instrposn
	xdef	_search_offset
	xdef	_targetch
	xdef	_x_string
	xdef	_y_string
	xdef	_x_strlen
	xdef	_y_strlen

	SECTION string_data,DATA

; * general *
_shorthexfmt: 	dc.b '%x',0
_longhexfmt:	dc.b '%lx',0
_zerostr:	dc.b '0',0
_colonstr:	dc.b ':',0

; *************************

	SECTION string_mem,BSS

; * general *
_tmpstring:    		ds.b MAXSTRINGSIZE
_deststraddr:		ds.l 1
_count:	      		ds.l 1
_negate:      		ds.b 1

; * arg *
_argstring:		ds.l 1	; see _argbuf in startup.s

; * ucase *
_ucasestring:		ds.l 1

; * lcase *
_lcasestring:		ds.l 1

; * spacestring *	
_spacestraddress:	ds.l 1

; * stringstr *	
_stringstraddress:	ds.l 1

; * octstr *
_octdigit:		ds.b 11

; * binstr *
_bindigit:		ds.b 32
 
; * inkey *
_inkeybuf:		ds.b 2

; * RAW: input *
_rawinpbuf:		ds.b 1
_rawinpaddr:		ds.l 1

; * instr *
_instrposn:		ds.l 1
_search_offset:		ds.l 1
_targetch:		ds.b 1
_x_string:		ds.l 1
_y_string:		ds.l 1
_x_strlen:		ds.l 1
_y_strlen:		ds.l 1

	END
