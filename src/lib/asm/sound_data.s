;
; Data/BSS references for sound.s.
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
;   Date: 3rd April 1994
;

	; constants

SIN_wave_length EQU 16


	; sound xdefs & routines
	xdef	_initialise_waveform_data
	xdef	_waveformaddr0
	xdef	_waveformaddr1
	xdef	_waveformaddr2
	xdef	_waveformaddr3
	xdef	_wavelen0
	xdef	_wavelen1
	xdef	_wavelen2
	xdef	_wavelen3
	xdef	_sinwavedata


	SECTION sound_data_code,CODE

;
; initialise waveforms and waveform lengths.
;
_initialise_waveform_data:
	lea	_sinwavedata,a0

	move.l	a0,_waveformaddr0
	move.l	a0,_waveformaddr1
	move.l	a0,_waveformaddr2
	move.l	a0,_waveformaddr3
	
	move.w	#SIN_wave_length,_wavelen0
	move.w	#SIN_wave_length,_wavelen1
	move.w	#SIN_wave_length,_wavelen2
	move.w	#SIN_wave_length,_wavelen3

	rts

; *************************

	SECTION wave_data,DATA,CHIP

_sinwavedata:	dc.b  -90,-127,-90,0,90,127,90,0,-90,-127,-90,0,90,127,90,0
		dc.b  -90,-127,-90,0,90,127,90,0,-90,-127,-90,0,90,127,90,0


	SECTION sound_data_mem,BSS

; * wave *
_waveformaddr0:		ds.l 1
_waveformaddr1:		ds.l 1
_waveformaddr2:		ds.l 1
_waveformaddr3:		ds.l 1
_wavelen0:		ds.w 1
_wavelen1:		ds.w 1
_wavelen2:		ds.w 1
_wavelen3:		ds.w 1

	END
