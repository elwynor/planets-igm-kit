/*****************************************************************************
 *   teosrec.h                                                               *
 *                                                                           *
 *   Planets: The Exploration of Space                               v2.10   *
 *   IGM kit - the records of the game, byte for byte as on the disk         *
 *                                                                           *
 *   Original developer: Robinson Technologies (RTS),                        *
 *   author Seth Able Robinson.                                              *
 *   (C) 2026 Elwynor Technologies                                           *
 *                                                                           *
 * This program is free software: you can redistribute it and/or modify      *
 * it under the terms of the GNU Affero General Public License as published  *
 * by the Free Software Foundation, either version 3 of the License, or      *
 * (at your option) any later version.                                       *
 *                                                                           *
 * This program is distributed in the hope that it will be useful,           *
 * but WITHOUT ANY WARRANTY; without even the implied warranty of            *
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the              *
 * GNU Affero General Public License for more details.                       *
 *                                                                           *
 * You should have received a copy of the GNU Affero General Public License  *
 * along with this program. If not, see <https://www.gnu.org/licenses/>.     *
 *****************************************************************************/

/* Made from the record types in the source of the game.  Do not edit: the layout has to match the files. */
#ifndef TEOSREC_H
#define TEOSREC_H

typedef signed char SCHAR8;
typedef unsigned char UCHAR8;

#pragma pack(1)

struct t_c1 {
    UCHAR8   name[26]; /* string */
    LONG     price;
    LONG     max;
};
#define SZ_C1 34

struct t_superset {
    LONG     gossip_trim;
    LONG     planet_odds;
    LONG     del_days;
    LONG     change;
    LONG     min;
    LONG     max;
    LONG     scan_level;
    LONG     g7;
    LONG     reg_number;
    LONG     upgrade;
    USHORT   log_date;
    LONG     pas3;
    UCHAR8   winner[147]; /* string */
    UCHAR8   multi_node;
    LONG     pas4;
    UCHAR8   bank_on;
    LONG     max_bank;
    LONG     start_gold;
    LONG     pas5;
    LONG     free_ship;
    UCHAR8   ansi_path[61]; /* string */
    UCHAR8   ascii_path[61]; /* string */
    UCHAR8   bbs_name[61]; /* string */
    SCHAR8   clean;
    LONG     start_ship;
    UCHAR8   reg_name[256]; /* string */
    SCHAR8   bank_per_day;
    struct t_c1 c[40];
};
#define SZ_SUPERSET 2020

struct t_all_p {
    UCHAR8   names[26]; /* string */
    LONG     exp;
    LONG     fighters;
    UCHAR8   sex_male;
    UCHAR8   deleted;
    UCHAR8   cloaked;
    SHORT    planet;
    SCHAR8   skillt;
    SCHAR8   skillw;
    SCHAR8   skillm;
    SCHAR8   org;
    SHORT    m_time;
    UCHAR8   on_now;
    SCHAR8   hour_on;
    SCHAR8   minute_on;
    SHORT    cartel;
    SHORT    who_cares;
    SHORT    v2;
    SHORT    king;
    UCHAR8   busy;
    SHORT    cloak_level;
    UCHAR8   ship_model[26]; /* string */
    UCHAR8   ship[26]; /* string */
    UCHAR8   ship_look[9]; /* string */
};
#define SZ_ALL_P 120

struct t_ship_rec {
    SHORT    ship_odds;
    UCHAR8   k1;
    UCHAR8   k2;
    UCHAR8   k3;
    UCHAR8   k4;
    UCHAR8   k5;
    UCHAR8   k6;
    UCHAR8   k7;
    UCHAR8   k8;
    UCHAR8   k9;
    SHORT    owner;
    SHORT    j2;
    SHORT    j3;
    SHORT    j4;
    SHORT    j5;
    SHORT    j6;
    SHORT    j7;
    SHORT    j8;
    SHORT    j9;
    UCHAR8   ship_model[31]; /* string */
    UCHAR8   ship_look[9]; /* string */
    LONG     akills;
    LONG     mkills;
    LONG     nkills;
    LONG     price;
    UCHAR8   ansi_name[9]; /* string */
    LONG     max_reactor;
    LONG     max_fighters;
    LONG     max_holds;
    LONG     max_shields;
    LONG     max_torp;
    LONG     fighters;
    LONG     shields;
    LONG     jumps_per_day;
    LONG     l1;
    LONG     l2;
    LONG     l3;
    LONG     l4;
    LONG     holds;
};
#define SZ_SHIP_REC 146

struct t_enemy_rec {
    UCHAR8   name[31]; /* string */
    UCHAR8   ship[31]; /* string */
    UCHAR8   boast[161]; /* string */
    UCHAR8   friend[161]; /* string */
    SHORT    cargo[40];
    UCHAR8   mad[161]; /* string */
    UCHAR8   run[161]; /* string */
    UCHAR8   win[161]; /* string */
    LONG     exp;
    LONG     fighters;
    LONG     torp;
    LONG     gold;
    SCHAR8   org;
    LONG     shields;
    SCHAR8   like[200];
    LONG     holds;
    LONG     power;
    LONG     att;
    LONG     brain;
    LONG     planet;
    LONG     l6;
    LONG     l7;
    LONG     l8;
    LONG     l9;
    UCHAR8   male;
    UCHAR8   blown_up;
    UCHAR8   k3;
    UCHAR8   k4;
    UCHAR8   k5;
    UCHAR8   k6;
    UCHAR8   k7;
    UCHAR8   k8;
    UCHAR8   k9;
    SHORT    gift;
    SHORT    j2;
    SHORT    j3;
    SHORT    j4;
    SHORT    j5;
    SHORT    j6;
    SHORT    j7;
    SHORT    j8;
    SHORT    j9;
    SHORT    ship_odds;
    UCHAR8   ship_model[31]; /* string */
    UCHAR8   ship_look[9]; /* string */
    LONG     akills;
    LONG     mkills;
    LONG     nkills;
    LONG     max_reactor;
    LONG     max_fighters;
    LONG     max_holds;
    LONG     max_shields;
    LONG     max_torp;
    LONG     jumps_per_day;
};
#define SZ_ENEMY_REC 1309

struct t_user_rec {
    UCHAR8   names[26]; /* string */
    UCHAR8   real_names[26]; /* string */
    UCHAR8   man1[26]; /* string */
    UCHAR8   man2[26]; /* string */
    UCHAR8   man3[26]; /* string */
    UCHAR8   flight[256]; /* string */
    LONG     bad;
    LONG     shields;
    LONG     planet;
    LONG     fighter;
    LONG     holds;
    LONG     power;
    LONG     path;
    LONG     quest;
    SCHAR8   rate;
    SCHAR8   expert;
    SCHAR8   why;
    SCHAR8   tip;
    UCHAR8   cloaked;
    UCHAR8   male;
    LONG     gold;
    LONG     bank;
    LONG     exp;
    SHORT    last_day_on;
    LONG     o1;
    LONG     o2;
    LONG     o3;
    LONG     o4;
    LONG     o5;
    LONG     o6;
    SHORT    ship_odds;
    UCHAR8   ship_model[31]; /* string */
    LONG     max_fighters;
    LONG     max_holds;
    SHORT    cargo[40];
    UCHAR8   on_now;
    SCHAR8   hour_on;
    SCHAR8   minute_on;
    LONG     cloak_level;
    LONG     l2;
    LONG     l3;
    LONG     l4;
    LONG     l5;
    LONG     l6;
    SHORT    cartel;
    SHORT    igm1;
    SHORT    igm2;
    SHORT    igm3;
    SHORT    igm4;
    SHORT    igm5;
    SHORT    igm6;
    SHORT    igm7;
    SHORT    igm9;
    LONG     jumps_per_day;
    LONG     max_shields;
    UCHAR8   ship_look[9]; /* string */
    LONG     akills;
    LONG     mkills;
    LONG     nkills;
    LONG     max_reactor;
    LONG     max_torp;
    SCHAR8   org;
    SCHAR8   l1;
    SCHAR8   kicked_out;
    SCHAR8   torp;
    SCHAR8   d5;
    SCHAR8   d6;
    UCHAR8   dead;
    UCHAR8   busy;
    UCHAR8   deleted;
    UCHAR8   nice;
    UCHAR8   blacklisted;
    UCHAR8   e6;
    SHORT    t[6];
};
#define SZ_USER_REC 689

struct t_plan_rec {
    UCHAR8   name[51]; /* string */
    UCHAR8   desc[5][131];
    UCHAR8   village_name[41]; /* string */
    UCHAR8   trader_look[121]; /* string */
    UCHAR8   trader_name[41]; /* string */
    UCHAR8   trader_desc[2][101];
    SHORT    rate[40];
    UCHAR8   shop[20];
    SHORT    setting[20];
    UCHAR8   name_of_shop[20][31];
    UCHAR8   more[40];
    SHORT    owner;
    LONG     pop;
    LONG     power;
    LONG     graph;
    LONG     gold;
    LONG     income;
    LONG     number_of_trades;
    SCHAR8   mode;
    SCHAR8   nuke;
    SCHAR8   c3;
    SCHAR8   c4;
    UCHAR8   custom_place[4][61];
    UCHAR8   custom_place_name[4][21];
};
#define SZ_PLAN_REC 2269

struct t_cartel_rec {
    UCHAR8   deleted;
    UCHAR8   name[26]; /* string */
    UCHAR8   password[11]; /* string */
    SHORT    ceo;
    SHORT    members[10];
    SHORT    hate_list[20];
    SHORT    friend_list[20];
    LONG     a1;
    LONG     a2;
    LONG     a3;
    LONG     a4;
    LONG     a5;
    LONG     a6;
    LONG     a7;
    LONG     a8;
    LONG     a9;
    LONG     b1;
    LONG     b2;
    LONG     b3;
    LONG     b4;
    LONG     b5;
    LONG     b6;
    LONG     b7;
    LONG     b8;
    LONG     b9;
};
#define SZ_CARTEL_REC 212

#pragma pack()

#endif
