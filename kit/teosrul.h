/*****************************************************************************
 *   teosrul.h                                                                *
 *                                                                            *
 *   Planets: The Exploration of Space                               v2.10    *
 *   IGM kit - what an IGM may change, shared by door and module              *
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

/* Used by igmhost.c and by the Planets module; IGMs do not include this. */
#ifndef TEOSRUL_H
#define TEOSRUL_H

#include "teosigm.h"

struct teosrul_env {
    const struct t_c1 *items;             /* the 40 items of GAME.DAT       */
    INT planets;                          /* how many planets there are     */
    GBOOL planet_ok;                      /* the planet in "in" can be flown to */
};

/* Put the changes an IGM made into the stored record: "base" is the copy it was given, "in" what it hands
 * back, "live" the record as stored now.  NULL = done; else the reason, and live is untouched. */
const CHAR *teosrul_merge(struct t_user_rec *live, const struct t_user_rec *base,
                          const struct t_user_rec *in, const struct teosrul_env *env);
LONG teosrul_room(const struct t_user_rec *u, const struct t_c1 *items);

/* Copy text with only printable characters, line ends and known colour codes; FALSE = too long or empty */
GBOOL teosrul_clean(CHAR *out, INT outsize, const CHAR *text);
/* The next line of cleaned text, at most width visible characters; NULL at the end */
const CHAR *teosrul_line(CHAR *out, INT outsize, const CHAR *text, INT width);
INT teosrul_visible(const CHAR *s);       /* length without the colour codes */
INT teosrul_colour(CHAR c);               /* 0-31, or -1 = not a colour code */

#endif
