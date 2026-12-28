/*****************************************************************************
 *   teosrul.c                                                                *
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

#include <stddef.h>
#include <string.h>
#include "teosrul.h"

#define BIG    2000000000L

enum { K_STR, K_NUM };

struct rule {
    const CHAR *name;
    SHORT off;
    SHORT size;                           /* bytes; for K_STR the whole field */
    SHORT kind;
    LONG lo, hi;
};

#define NUM(f, lo, hi) { #f, (SHORT)offsetof(struct t_user_rec, f), \
                         (SHORT)sizeof(((struct t_user_rec *)0)->f), K_NUM, lo, hi }
#define STR(f)         { #f, (SHORT)offsetof(struct t_user_rec, f), \
                         (SHORT)sizeof(((struct t_user_rec *)0)->f), K_STR, 0, 0 }

/* What an IGM may change, and between which limits.  Everything else is protected. */
static const struct rule rules[] = {
    STR(man1), STR(man2), STR(man3), STR(ship_model), STR(ship_look),
    NUM(planet, 1, 100),
    NUM(gold, 0, BIG), NUM(bank, 0, BIG), NUM(exp, -999999999L, BIG),
    NUM(fighter, 0, BIG), NUM(shields, 0, BIG), NUM(holds, 0, BIG), NUM(torp, 0, 127),
    NUM(max_fighters, 0, 999999999L), NUM(max_shields, 0, 999999999L),
    NUM(max_holds, 0, 999999999L), NUM(max_torp, 0, 127), NUM(max_reactor, 0, 9999),
    NUM(power, 0, 9999), NUM(path, 0, 9999), NUM(jumps_per_day, 0, 999),
    NUM(ship_odds, 0, 99), NUM(akills, 0, 99), NUM(mkills, 0, 99), NUM(nkills, 0, 99),
    NUM(quest, 0, 10), NUM(org, 0, 2), NUM(male, 0, 1), NUM(nice, 0, 1), NUM(blacklisted, 0, 1),
    NUM(cloaked, 0, 1), NUM(cloak_level, 0, 1000), NUM(kicked_out, 0, 100),
    NUM(igm1, -32768L, 32767), NUM(igm2, -32768L, 32767), NUM(igm3, -32768L, 32767),
    NUM(igm4, -32768L, 32767), NUM(igm5, -32768L, 32767), NUM(igm6, -32768L, 32767),
    NUM(igm7, -32768L, 32767), NUM(igm9, -32768L, 32767)
};
#define NRULES ((INT)(sizeof(rules) / sizeof(rules[0])))

static LONG
getnum(const struct t_user_rec *u, const struct rule *r)
{
    const CHAR *p = (const CHAR *)u + r->off;
    LONG l;
    SHORT s;

    if (r->size == 4) {
        memcpy(&l, p, 4);
        return (l);
    }
    if (r->size == 2) {
        memcpy(&s, p, 2);
        return (s);
    }
    return ((LONG)*(const SCHAR8 *)p);
}

static GBOOL
samestr(const UCHAR8 *a, const UCHAR8 *b)   /* what follows the text does not count */
{
    return ((GBOOL)(a[0] == b[0] && memcmp(a + 1, b + 1, a[0]) == 0));
}

LONG
teosrul_room(const struct t_user_rec *u, const struct t_c1 *items)
{
    LONG n = 0;
    INT i;

    for (i = 0 ; i < 40 ; i++) {            /* as the game counts them        */
        if ((items[i].max == 0 || i == 14) && u->cargo[i] > 0) {
            n += u->cargo[i];
        }
    }
    return (n >= u->holds ? 0 : u->holds - n);
}

static LONG
stowed(const struct t_user_rec *u, const struct t_c1 *items)
{
    LONG n = 0;
    INT i;

    for (i = 0 ; i < 40 ; i++) {
        if ((items[i].max == 0 || i == 14) && u->cargo[i] > 0) {
            n += u->cargo[i];
        }
    }
    return (n);
}

static const CHAR *
refuse(const CHAR *text, const CHAR *field)
{
    static CHAR why[80];
    size_t n = strlen(text);

    memcpy(why, text, n);
    memcpy(why + n, field, strlen(field) + 1);
    return (why);
}

/* more than the ship can carry?  What was too much already may stay or shrink */
#define OVER(f, m)  (in->f != base->f && in->f > in->m && in->f > base->f)

const CHAR *
teosrul_merge(struct t_user_rec *live, const struct t_user_rec *base, const struct t_user_rec *in,
              const struct teosrul_env *env)
{
    struct t_user_rec now, rest_in, rest_base;
    const struct rule *r;
    const UCHAR8 *p;
    LONG v;
    INT i, j;

    now = *live;
    rest_in = *in;
    rest_base = *base;
    for (i = 0 ; i < NRULES ; i++) {
        const CHAR *f_in, *f_base;
        CHAR *f_now;

        r = &rules[i];
        f_in = (const CHAR *)in + r->off;
        f_base = (const CHAR *)base + r->off;
        f_now = (CHAR *)&now + r->off;
        memset((CHAR *)&rest_in + r->off, 0, (size_t)r->size);
        memset((CHAR *)&rest_base + r->off, 0, (size_t)r->size);
        if (r->kind == K_STR) {
            p = (const UCHAR8 *)f_in;
            if (p[0] < r->size && samestr(p, (const UCHAR8 *)f_base)) {
                continue;
            }
            if (p[0] >= r->size) {
                return (refuse("too long: ", r->name));
            }
            if (!samestr((const UCHAR8 *)f_now, (const UCHAR8 *)f_base)) {
                return (refuse("changed by the game meanwhile: ", r->name));
            }
            for (j = 1 ; j <= p[0] ; j++) {
                if (p[j] < 32 || p[j] == 127 || p[j] == '|' || p[j] == '`') {
                    return (refuse("characters not allowed in: ", r->name));
                }
            }
            memcpy(f_now, p, (size_t)p[0] + 1);
            continue;
        }
        if (memcmp(f_in, f_base, (size_t)r->size) == 0) {
            continue;
        }
        v = getnum(in, r);
        if (v < r->lo || v > r->hi) {
            return (refuse("out of range: ", r->name));
        }
        if (memcmp(f_now, f_base, (size_t)r->size) != 0) {
            return (refuse("changed by the game meanwhile: ", r->name));
        }
        memcpy(f_now, f_in, (size_t)r->size);
    }
    for (i = 0 ; i < 40 ; i++) {
        if (in->cargo[i] != base->cargo[i]) {
            if (in->cargo[i] < 0 || (env->items[i].max > 0 && in->cargo[i] > env->items[i].max
                                     && in->cargo[i] > base->cargo[i])) {
                return ("out of range: cargo");
            }
            if (now.cargo[i] != base->cargo[i]) {
                return ("changed by the game meanwhile: cargo");
            }
            now.cargo[i] = in->cargo[i];
        }
    }
    memset(rest_in.cargo, 0, sizeof(rest_in.cargo));
    memset(rest_base.cargo, 0, sizeof(rest_base.cargo));
    if (memcmp(&rest_in, &rest_base, sizeof(rest_in)) != 0) {
        return ("a protected field was changed");
    }
    if (in->planet != base->planet) {
        if (in->planet > env->planets || !env->planet_ok) {
            return ("out of range: planet");
        }
        now.flight[0] = 0;                  /* the course started elsewhere   */
    }
    if (OVER(fighter, max_fighters)) {
        return ("more than the ship holds: fighter");
    }
    if (OVER(shields, max_shields)) {
        return ("more than the ship holds: shields");
    }
    if (OVER(holds, max_holds)) {
        return ("more than the ship holds: holds");
    }
    if (OVER(torp, max_torp)) {
        return ("more than the ship holds: torp");
    }
    if (OVER(power, max_reactor)) {
        return ("more than the ship holds: power");
    }
    if (stowed(in, env->items) > in->holds
     && (stowed(in, env->items) > stowed(base, env->items) || in->holds < base->holds)) {
        return ("more than the ship holds: cargo");
    }
    *live = now;
    return (NULL);
}

INT
teosrul_colour(CHAR c)
{
    static const CHAR codes[] = "*1234567890!@#$%";
    const CHAR *p;

    if (c == 'b') {
        return (20);
    }
    if (c == '\0' || (p = strchr(codes, c)) == NULL) {
        return (-1);
    }
    return ((INT)(p - codes));
}

GBOOL
teosrul_clean(CHAR *out, INT outsize, const CHAR *text)
{
    INT n = 0;
    GBOOL any = FALSE;
    unsigned char c;

    for ( ; *text != '\0' ; text++) {
        if (n + 4 > outsize) {
            return (FALSE);
        }
        c = (unsigned char)*text;
        if (c == '`') {
            c = (unsigned char)text[1];
            if (c == '\0') {
                break;
            }
            text++;
            if (c == '\\') {
                out[n++] = '\n';
            }
            else if (teosrul_colour((CHAR)c) >= 0) {
                out[n++] = '`';
                out[n++] = (CHAR)c;
            }
            else if (c == 'r' && text[1] >= '0' && text[1] <= '7') {
                out[n++] = '`';
                out[n++] = 'r';
                out[n++] = *++text;
            }
        }
        else if (c == '\n' || (c >= 32 && c != 127)) {
            out[n++] = (CHAR)c;
            if (c > 32) {
                any = TRUE;
            }
        }
    }
    out[n] = '\0';
    return (any);
}

static INT
codelen(const CHAR *s)                      /* of the colour code at s, 0 = none */
{
    if (s[0] != '`' || s[1] == '\0') {
        return (0);
    }
    return (s[1] == 'r' && s[2] != '\0' ? 3 : 2);
}

INT
teosrul_visible(const CHAR *s)
{
    INT n = 0, k;

    while (*s != '\0') {
        if ((k = codelen(s)) != 0) {
            s += k;
        }
        else {
            s++;
            n++;
        }
    }
    return (n);
}

const CHAR *
teosrul_line(CHAR *out, INT outsize, const CHAR *text, INT width)
{
    const CHAR *p = text, *space = NULL;
    INT seen = 0, len, k;

    if (text == NULL || *text == '\0') {
        return (NULL);
    }
    while (*p != '\0' && *p != '\n' && (INT)(p - text) < outsize - 4) {
        if ((k = codelen(p)) != 0) {
            p += k;
            continue;
        }
        if (seen == width) {
            break;
        }
        if (*p == ' ') {
            space = p;
        }
        seen++;
        p++;
    }
    if (*p != '\0' && *p != '\n' && *p != ' ' && space != NULL && space > text) {
        p = space;
    }
    len = (INT)(p - text);
    memcpy(out, text, (size_t)len);
    out[len] = '\0';
    if (*p == '\n') {
        p++;
    }
    else {
        while (*p == ' ') {
            p++;
        }
    }
    return (p);
}
