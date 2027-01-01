;
; Data/BSS references for file.s.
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
;	  13th May 1994
;

MAXSTRINGSIZE equ 1024

	xdef	_file_handle_list
	xdef	_line_end
	xdef	_quote_mark
	xdef	_comma
	xdef	_space
	xdef	_tab

	xdef	_fileinpstring
	xdef	_filecharcount
	xdef	_tempfinp
	xdef	_fstrbuf
	xdef	_filenum
	xdef	_eofhandle
	xdef	_filesize
	xdef	_filehandle
	xdef	_oldfilepos
	xdef	_filespec_ptr

	SECTION file_data,DATA

; * files *
_file_handle_list:	dcb.l 	255,0
_line_end:		dc.b  	10
_quote_mark:		dc.b	'"'
_comma:			dc.b	','
_space:			dc.b	' '
_tab:			dc.b	9,9
	
;************************

	SECTION file_mem,BSS

; * files *
_fileinpstring:		ds.b MAXSTRINGSIZE*32
_filecharcount:		ds.w 1
_tempfinp:		ds.b 1
_fstrbuf:		ds.b 40
_filenum:		ds.l 1
_eofhandle:		ds.l 1
_filesize:		ds.l 1
_filehandle:		ds.l 1
_oldfilepos:		ds.l 1
_filespec_ptr:		ds.l 1

	END
