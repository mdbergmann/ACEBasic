;
; Data/BSS references for turtle.s.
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
;   Date: 19th March 1994
;

	xdef	_tg_initx
	xdef	_tg_inity
	xdef	_tg_xy_ratio

	xdef	_tg_degs
	xdef	_tg_tx
	xdef	_tg_ty
	xdef	_tg_pen
	xdef	_tg_distance
	xdef	_tg_theta
	xdef	_tg_temp
	xdef	_tg_x
	xdef	_tg_y

	SECTION turtle_data,DATA

; * turtle graphics *
_tg_initx:		dc.w 0
_tg_inity:		dc.w 0
_tg_xy_ratio:		dc.l $f0000141  ; 1.875 (hi-res, non-interlaced)

;************************

	SECTION turtle_mem,bss

; * turtle graphics *
_tg_degs:		ds.w 1
_tg_tx:			ds.w 1
_tg_ty:			ds.w 1
_tg_pen:		ds.b 1
_tg_distance:		ds.l 1
_tg_theta:		ds.l 1
_tg_temp:		ds.l 1
_tg_x:			ds.w 1
_tg_y:			ds.w 1

	END
