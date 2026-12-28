/*****************************************************************************
 *   salvage.c                                                                *
 *                                                                            *
 *   Planets: The Exploration of Space                               v2.10    *
 *   IGM kit - example: The Salvage Yard                                      *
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

/* The example IGM: sell one kind of cargo for credits, hear a rumour, leave.
 * It keeps what it needs between two lines in struct visit, not in globals: in the module many callers
 * are here at the same time. */
#include <stdlib.h>
#include <string.h>
#include "teosigm.h"

enum { MENU, WHAT, SURE };

struct visit {
    INT at;                                 /* which question is on the screen */
    INT item;                               /* what he wants to sell, 1-40    */
    LONG price;                             /* offered for one                */
};

/* Put texts together with these: the compilers of the three BBS targets and of the doors have no
 * bounded sprintf in common. */
static VOID
add(CHAR *out, INT size, const CHAR *text)  /* at the end, cut to size        */
{
    size_t have = strlen(out), n = strlen(text), room = (size_t)size - 1 - have;

    if (n > room) {
        n = room;
    }
    memcpy(out + have, text, n);
    out[have + n] = '\0';
}

static VOID
column(CHAR *out, INT size, const CHAR *text, INT width)   /* width < 0: to the right */
{
    INT n = (width < 0 ? -width : width) - (INT)strlen(text);

    if (width > 0) {
        add(out, size, text);
    }
    while (n-- > 0) {
        add(out, size, " ");
    }
    if (width < 0) {
        add(out, size, text);
    }
}

static CHAR *
number(CHAR *out, LONG n, GBOOL commas)     /* out[16]: 1234567 -> 1,234,567  */
{
    CHAR s[16];
    INT at = 15, k = 0;
    LONG left = n < 0 ? -n : n;

    s[at] = '\0';
    do {
        if (commas && k > 0 && k % 3 == 0) {
            s[--at] = ',';
        }
        s[--at] = (CHAR)('0' + (INT)(left % 10));
        left /= 10;
        k++;
    } while (left > 0);
    if (n < 0) {
        s[--at] = '-';
    }
    memcpy(out, s + at, (size_t)(16 - at));
    return (out);
}

static LONG
offer(INT item)                             /* the yard pays 60% of the price */
{
    struct t_c1 it;

    if (!teosigm_item(item, &it) || it.price < 2) {
        return (0);
    }
    return (it.price / 100 * 60 + it.price % 100 * 60 / 100);
}

static INT
menu(struct visit *v)
{
    v->at = MENU;
    teosigm_sayln("");
    teosigm_sayln("  `9(`!S`9)ell some cargo");
    teosigm_sayln("  `9(`!H`9)ear a rumour");
    teosigm_sayln("  `9(`!L`9)eave");
    teosigm_sayln("");
    teosigm_say("  `9Your choice? : `%");
    return (TEOSIGM_STAY);
}

static INT
enter(VOID *mem)
{
    teosigm_sayln("`c  `r1`%  THE SALVAGE YARD  `r0");
    teosigm_sayln("");
    teosigm_sayln("  `9Broken hulls lean on each other as far as you can see.  An old man in a");
    teosigm_sayln("  `9patched space suit looks up from a pile of reactor parts.");
    teosigm_sayln("");
    teosigm_sayln("  `0\"I buy anything.  One deal a day, I am not made of credits.\"");
    return (menu((struct visit *)mem));
}

static INT
sell_list(struct visit *v)
{
    struct t_user_rec me;
    struct t_c1 it;
    CHAR name[32], much[24], line[120];
    INT i, shown = 0;

    if (!teosigm_trader(&me)) {
        return (menu(v));
    }
    if (me.igm1 != 0) {                     /* the game clears it every day   */
        teosigm_sayln("");
        teosigm_sayln("  `0\"We had our deal today.  Come back tomorrow.\"");
        return (menu(v));
    }
    teosigm_sayln("");
    for (i = 1 ; i <= 40 ; i++) {
        if (me.cargo[i - 1] > 0 && offer(i) > 0 && teosigm_item(i, &it)) {
            line[0] = '\0';
            add(line, sizeof(line), "  `9(`!");
            column(line, sizeof(line), number(much, i, FALSE), -2);
            add(line, sizeof(line), "`9) `%");
            column(line, sizeof(line), teosigm_pget(name, it.name, sizeof(name)), 26);
            add(line, sizeof(line), " `9");
            column(line, sizeof(line), number(much, me.cargo[i - 1], FALSE), -6);
            add(line, sizeof(line), " at `$");
            add(line, sizeof(line), number(much, offer(i), TRUE));
            teosigm_sayln(line);
            shown++;
        }
    }
    if (shown == 0) {
        teosigm_sayln("  `0\"Your holds are empty, friend.\"");
        return (menu(v));
    }
    teosigm_sayln("");
    teosigm_say("  `9Sell all of which number? [`!none`9] : `%");
    v->at = WHAT;
    return (TEOSIGM_STAY);
}

static INT
sell_ask(struct visit *v, const CHAR *line)
{
    struct t_user_rec me;
    struct t_c1 it;
    CHAR name[32], much[24], text[120];
    LONG many = strtol(line, NULL, 10);
    INT n = many < 1 || many > 40 ? 0 : (INT)many;

    if (n == 0 || !teosigm_trader(&me) || me.cargo[n - 1] < 1
     || offer(n) < 1 || !teosigm_item(n, &it)) {
        return (menu(v));
    }
    v->item = n;
    v->price = offer(n);
    text[0] = '\0';
    add(text, sizeof(text), "  `9Sell `!");
    add(text, sizeof(text), number(much, me.cargo[n - 1], FALSE));
    add(text, sizeof(text), " ");
    add(text, sizeof(text), teosigm_pget(name, it.name, sizeof(name)));
    add(text, sizeof(text), "`9? [`!Y`9] : `%");
    teosigm_say(text);
    v->at = SURE;
    return (TEOSIGM_STAY);
}

static INT
sell_do(struct visit *v)
{
    struct t_user_rec me;
    struct teosigm_pub pub;
    CHAR much[24], text[160];
    LONG gold;

    if (!teosigm_trader(&me) || me.cargo[v->item - 1] < 1) {
        return (menu(v));
    }
    gold = me.cargo[v->item - 1];
    gold = v->price > (2000000000L - me.gold) / gold ? 2000000000L - me.gold : gold * v->price;
    me.cargo[v->item - 1] = 0;
    me.gold += gold;
    me.igm1 = 1;
    if (!teosigm_save(&me)) {               /* nothing was changed            */
        teosigm_say("  `0\"The scales are broken.\"  `8(");
        teosigm_say(teosigm_error());
        teosigm_sayln(")");
        return (menu(v));
    }
    teosigm_say("  `9He counts out `$");
    teosigm_say(number(much, gold, TRUE));
    teosigm_sayln(" `9credits.");
    if (gold >= 100000L && teosigm_other(teosigm_me(), &pub)) {
        text[0] = '\0';
        add(text, sizeof(text), "`!");
        add(text, sizeof(text), pub.name);
        add(text, sizeof(text), " `9cleans out the holds at the `%Salvage Yard`9.");
        teosigm_news(text);
    }
    return (menu(v));
}

static INT
rumour(struct visit *v)
{
    static const CHAR *const talk[] = {
        "Buy low where nobody wants to live.  Sell high where nobody can leave.",
        "The Alliance pays for a clean conscience.  I pay for scrap.",
        "A ship that is too heavy to turn is a ship I will own next week."
    };
    struct teosigm_pub him;
    struct t_plan_rec there;
    CHAR name[52];
    INT n;

    n = teosigm_traders();
    if (n > 1) {
        n = (INT)teosigm_random(n) + 1;
        if (n != teosigm_me() && teosigm_other(n, &him) && him.planet > 0
         && teosigm_planet(him.planet, &there)) {
            teosigm_sayln("");
            teosigm_say("  `0\"They saw `!");
            teosigm_say(him.name);
            teosigm_say(" `0near `%");
            teosigm_say(teosigm_pget(name, there.name, sizeof(name)));
            teosigm_sayln("`0.\"");
            return (menu(v));
        }
    }
    teosigm_sayln("");
    teosigm_say("  `0\"");
    teosigm_say(talk[(INT)teosigm_random(sizeof(talk) / sizeof(talk[0]))]);
    teosigm_sayln("\"");
    return (menu(v));
}

static INT
input(VOID *mem, const CHAR *line)
{
    struct visit *v = (struct visit *)mem;
    CHAR c = line[0];

    switch (v->at) {
    case WHAT:
        return (sell_ask(v, line));
    case SURE:
        return (c == 'n' || c == 'N' ? menu(v) : sell_do(v));
    default:
        if (c == 's' || c == 'S') {
            return (sell_list(v));
        }
        if (c == 'h' || c == 'H') {
            return (rumour(v));
        }
        if (c == 'l' || c == 'L' || c == 'q' || c == 'Q') {
            teosigm_sayln("");
            teosigm_sayln("  `0\"Mind the plating on your way out.\"");
            return (TEOSIGM_LEAVE);
        }
        return (menu(v));
    }
}

struct teosigm_def teosigm_game = {
    TEOSIGM_API, "The Salvage Yard", sizeof(struct visit), enter, input, NULL
};
