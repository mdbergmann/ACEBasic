/*
** ACE library (db.lib) module: Exponentiation.
** Copyright (C) 1998 David Benn
**
** Licensed under the Apache License, Version 2.0 (the "License");
** you may not use this file except in compliance with the License.
** You may obtain a copy of the License at
**
**     http://www.apache.org/licenses/LICENSE-2.0
**
** Unless required by applicable law or agreed to in writing, software
** distributed under the License is distributed on an "AS IS" BASIS,
** WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
** See the License for the specific language governing permissions and
** limitations under the License.
**
** Originally released by David Benn under the GNU General Public License
** (version 2 or later). Relicensed under the Apache License 2.0 with the
** permission of David Benn. See the NOTICE file.
**
** Author: David J Benn
**   Date: 5th November 1995
** Modified: 2026 — native float types (IEEE 754)
*/

/* IEEESPPow takes/returns raw 32-bit IEEE values */
extern long IEEESPPow();

/* Exponentiation: returns x raised to the power of y.
** Uses IEEESPPow() from mathieeesingtrans.library via type-punning.
*/
float power(float y, float x)
{
	union { float f; long l; } uy, ux, ur;
	uy.f = y;
	ux.f = x;
	ur.l = IEEESPPow(uy.l, ux.l);
	return ur.f;
}
