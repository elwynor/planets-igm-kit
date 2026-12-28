/*****************************************************************************
 *   igmname.h                                                                *
 *                                                                            *
 *   Planets: The Exploration of Space                               v2.10    *
 *   IGM kit - example: names of the Salvage Yard module                      *
 *                                                                            *
 *   Original developer: Robinson Technologies (RTS),                         *
 *   author Seth Able Robinson.                                               *
 *   (C) 2026 Elwynor Technologies                                            *
 *                                                                            *
 * This program is free software: you can redistribute it and/or modify       *
 * it under the terms of the GNU Affero General Public License as published   *
 * by the Free Software Foundation, either version 3 of the License, or       *
 * (at your option) any later version.                                        *
 *                                                                            *
 * This program is distributed in the hope that it will be useful,            *
 * but WITHOUT ANY WARRANTY; without even the implied warranty of             *
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the               *
 * GNU Affero General Public License for more details.                        *
 *                                                                            *
 * You should have received a copy of the GNU Affero General Public License   *
 * along with this program. If not, see <https://www.gnu.org/licenses/>.      *
 *****************************************************************************/

/* Everything about the module that is different for each IGM.  IGM_FILE is the name of the DLL, 8
 * characters at most, the same as in the .MDF, .MSG, .MAK, .DEF and .vcxproj files. */
#ifndef IGMNAME_H
#define IGMNAME_H

#define IGM_INIT    init__elwsalv           /* init__ and the DLL's name in lower case */
#define IGM_FILE    "ELWSALV"
#define IGM_MCV     "elwsalv.mcv"
#define IGM_TITLE   "The Salvage Yard v1.0, an IGM for Planets: TEOS"

#include "elwsalv.h"                        /* message numbers: IGMDIR       */

#endif
