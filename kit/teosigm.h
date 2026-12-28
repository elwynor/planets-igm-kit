/*****************************************************************************
 *   teosigm.h                                                                *
 *                                                                            *
 *   Planets: The Exploration of Space                               v2.10    *
 *   IGM kit - the interface between Planets and an IGM                       *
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

/* One IGM source file builds as a native door program (compiled with -DTEOSIGM_DOOR and linked with
 * igmhost.c and teosrul.c) and as a Major BBS / Worldgroup module of its own that uses the functions
 * exported by the Planets module.  See igmkit.doc.
 *
 * Every function works on the current caller: the one program run by the door, or usrnum in the module.
 * Keep to C89 and never wait, sleep or read input yourself: return, and input() is called with the next line.
 */
#ifndef TEOSIGM_H
#define TEOSIGM_H

#ifdef TEOSIGM_DOOR                       /* the names the BBS SDK has      */

#include <stddef.h>

#ifdef _WIN32
typedef long           LONG;
#else
typedef int            LONG;              /* 32 bits here also              */
#endif
typedef short          SHORT;
typedef unsigned short USHORT;
typedef int            INT;
typedef char           CHAR;
typedef short          GBOOL;
#ifndef VOID
#define VOID           void
#endif
#ifndef TRUE
#define FALSE          0
#define TRUE           1
#endif
#define TEOSIGM_FN

#else                                     /* the module                     */

#include "gcomm.h"
#ifdef TEOSIGM_PROVIDER                   /* only the Planets module itself */
#define TEOSIGM_FN     EXPORT
#else
#define TEOSIGM_FN
#endif

#endif

#include "teosrec.h"                      /* the game's records             */

#ifdef __cplusplus
extern "C" {
#endif

#define TEOSIGM_API    1                  /* version of this interface      */

/* what enter() and input() return                                          */
#define TEOSIGM_LEAVE  0                  /* back to the game               */
#define TEOSIGM_STAY   1                  /* wait for the caller's next line */

/* limits                                                                   */
#define TEOSIGM_LINE   80                 /* longest input line, with the 0 */
#define TEOSIGM_MAILS  20                 /* letters in one visit           */
#define TEOSIGM_NEWSES 5                  /* news items in one visit        */
#define TEOSIGM_TEXT   2000               /* longest letter or news item    */

/* An IGM is one of these, named teosigm_game, with external linkage.       */
struct teosigm_def {
    INT apiver;                           /* TEOSIGM_API                    */
    const CHAR *name;                     /* sender of its mail, 1-25 chars */
    LONG memsize;                         /* bytes to keep for each visit   */
    INT (*enter)(VOID *mem);              /* a caller arrives, mem is zeroed */
    INT (*input)(VOID *mem, const CHAR *line);  /* he typed a line          */
    VOID (*gone)(VOID *mem);              /* once, however the visit ends: hang-up, time up, LEAVE.
                                             Only for freeing what mem points to: no teosigm_ calls.
                                             NULL if there is nothing to do */
};

extern struct teosigm_def teosigm_game;

/* another trader, as everybody may see him                                 */
struct teosigm_pub {
    CHAR  name[26];
    CHAR  ship[26];                       /* the ship's name                */
    LONG  exp;
    SHORT planet;                         /* 0 if he is cloaked             */
    SHORT org;                            /* 0 neutral, 1 Alliance, 2 Maraken */
    SHORT cartel;                         /* 0 none                         */
    SHORT male;
    SHORT on_now;
};

/* the caller's trader ---------------------------------------------------- */
INT TEOSIGM_FN          teosigm_me(VOID);                 /* his number, 1-200 */
GBOOL TEOSIGM_FN        teosigm_trader(struct t_user_rec *out);
                                          /* a fresh copy                   */
GBOOL TEOSIGM_FN        teosigm_save(const struct t_user_rec *in);
                                          /* stores what differs from the copy last handed out; all
                                             of it or, returning FALSE, nothing                    */
const CHAR * TEOSIGM_FN teosigm_error(VOID);              /* why a call returned FALSE         */
LONG TEOSIGM_FN         teosigm_room(const struct t_user_rec *u);  /* empty cargo holds        */

/* the galaxy, read only.  Numbers start at 1; FALSE = no such number ------ */
INT TEOSIGM_FN          teosigm_planets(VOID);            /* how many there are                */
INT TEOSIGM_FN          teosigm_traders(VOID);
GBOOL TEOSIGM_FN        teosigm_planet(INT n, struct t_plan_rec *out);
GBOOL TEOSIGM_FN        teosigm_other(INT n, struct teosigm_pub *out);
GBOOL TEOSIGM_FN        teosigm_item(INT n, struct t_c1 *out);        /* 1-40, matches cargo[n-1] */
GBOOL TEOSIGM_FN        teosigm_ship(INT n, struct t_ship_rec *out);

/* reaching others.  '\n' starts a new line; the colour codes work --------- */
GBOOL TEOSIGM_FN        teosigm_mail(INT to, const CHAR *text);
GBOOL TEOSIGM_FN        teosigm_news(const CHAR *text);

/* the caller's screen ----------------------------------------------------- */
VOID TEOSIGM_FN         teosigm_say(const CHAR *text);
VOID TEOSIGM_FN         teosigm_sayln(const CHAR *text);  /* the same and a new line           */

/* odds and ends ----------------------------------------------------------- */
LONG TEOSIGM_FN         teosigm_random(LONG n);           /* 0 to n-1                          */
LONG TEOSIGM_FN         teosigm_timeleft(VOID);           /* seconds                           */
CHAR * TEOSIGM_FN       teosigm_pget(CHAR *out, const UCHAR8 *field, INT outsize);
                                          /* a string of a record -> C string                      */
VOID TEOSIGM_FN         teosigm_pset(UCHAR8 *field, INT fieldsize, const CHAR *text);
                                          /* C string -> a string of a record; fieldsize = sizeof  */

#ifndef TEOSIGM_DOOR
/* Module only.  The adapter igmmod.c calls these; an IGM's own code does not. */
INT TEOSIGM_FN          teosigm_register(const CHAR *name, INT state, INT apiver);
                                          /* from init__; -1 = wrong version or no room            */
GBOOL TEOSIGM_FN        teosigm_enter(VOID);              /* did Planets send this caller?     */
VOID TEOSIGM_FN         teosigm_leave(VOID);              /* give him back; then return 1      */
#endif

#ifdef __cplusplus
}
#endif

#endif
