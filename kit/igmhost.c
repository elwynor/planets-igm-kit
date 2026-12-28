/*****************************************************************************
 *   igmhost.c                                                                *
 *                                                                            *
 *   Planets: The Exploration of Space                               v2.10    *
 *   IGM kit - runs an IGM as a program of the Linux and Windows doors        *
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

/* igmhost: runs one IGM as a program of the native doors.   <igm> <node> [-dir <game directory>]
 *
 * It reads IGMX.<node>, takes over the caller's connection (standard input and output, or the socket the
 * door had), feeds the IGM one line at a time and ends when the IGM, the caller or the clock says so.
 * Exit code: 0 the visit is over, 126 it could not start. */
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <windows.h>
#include <io.h>
#include <direct.h>
#else
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <strings.h>
#include <sys/file.h>
#include <sys/socket.h>
#include <termios.h>
#include <unistd.h>
#endif
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "teosrul.h"

#define ROWS      23                        /* lines before a pause           */
#define IDLE_MS   180000                    /* three minutes, as the game     */
#define SEND_MS   15000                     /* a line that takes nothing is dead */
#define NTRADERS  200
#define NPLANETS  100

enum { UP, HUNGUP, TIMEUP, IDLE };

static struct {
    INT node, trader;
    long long handle;
    LONG seconds;
    GBOOL ansi, utf8, sock, locked;
    CHAR dir[512];
} cfg;

static INT line_state = UP;
static long long deadline;                  /* ms on our own clock            */
static struct t_user_rec base_rec;          /* the copy handed out last       */
static struct t_c1 items[40];
static CHAR errtext[96] = "";
static INT mails, newses;
static INT rows;                            /* shown since the last key       */

/* --- the system --------------------------------------------------------- */

static GBOOL
fail(const CHAR *why)
{
    snprintf(errtext, sizeof(errtext), "%s", why);
    return (FALSE);
}

#ifdef _WIN32

typedef HANDLE lock_t;
#define NOLOCK INVALID_HANDLE_VALUE

static HANDLE in_h, out_h;
static SOCKET sock_h;
static GBOOL in_console, out_console;
static DWORD in_mode, out_mode;
static UINT out_cp;

static long long
ticks(VOID)
{
    return ((long long)GetTickCount64());
}

static VOID
nap(INT ms)
{
    Sleep((DWORD)ms);
}

static const CHAR *
fixpath(const CHAR *name)
{
    return (name);
}

static lock_t
lock_alone(const CHAR *name)                /* as the door: nobody else can open it */
{
    return (CreateFileA(name, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_ALWAYS,
                        FILE_ATTRIBUTE_NORMAL, NULL));
}

static lock_t
lock_data(VOID)                             /* PORT.LCK: a lock on its first byte */
{
    HANDLE h;
    OVERLAPPED o;
    INT i;

    h = CreateFileA("PORT.LCK", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
                    NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) {
        return (h);
    }
    for (i = 0 ; i < 1500 ; i++) {
        memset(&o, 0, sizeof(o));
        if (LockFileEx(h, LOCKFILE_EXCLUSIVE_LOCK | LOCKFILE_FAIL_IMMEDIATELY, 0, 1, 0, &o)) {
            return (h);
        }
        Sleep(10);
    }
    CloseHandle(h);
    return (INVALID_HANDLE_VALUE);
}

static VOID
unlock(lock_t h)
{
    CloseHandle(h);
}

static GBOOL
con_open(VOID)
{
    if (cfg.sock) {
        WSADATA w;
        INT type, len = sizeof(type);

        sock_h = (SOCKET)cfg.handle;
        return ((GBOOL)(WSAStartup(MAKEWORD(2, 2), &w) == 0
                        && getsockopt(sock_h, SOL_SOCKET, SO_TYPE, (CHAR *)&type, &len) == 0));
    }
    in_h = GetStdHandle(STD_INPUT_HANDLE);
    out_h = GetStdHandle(STD_OUTPUT_HANDLE);
    if (GetConsoleMode(in_h, &in_mode)) {
        in_console = TRUE;
        SetConsoleMode(in_h, 0);
    }
    if (GetConsoleMode(out_h, &out_mode)) {
        out_console = TRUE;
        out_cp = GetConsoleOutputCP();
        SetConsoleOutputCP(cfg.utf8 ? 65001 : 437);
        SetConsoleMode(out_h, ENABLE_PROCESSED_OUTPUT | ENABLE_WRAP_AT_EOL_OUTPUT | 0x0004);
    }
    return ((GBOOL)(in_h != NULL && in_h != INVALID_HANDLE_VALUE
                    && out_h != NULL && out_h != INVALID_HANDLE_VALUE));
}

static VOID
con_close(VOID)
{
    if (in_console) {
        SetConsoleMode(in_h, in_mode);
    }
    if (out_console) {
        SetConsoleMode(out_h, out_mode);
        SetConsoleOutputCP(out_cp);
    }
}

static INT
con_read(unsigned char *buf, INT size, INT ms)  /* bytes, 0 = nothing yet, -1 = gone */
{
    long long end = ticks() + ms;
    DWORD n;

    if (cfg.sock) {
        fd_set f;
        struct timeval t;
        INT got;

        FD_ZERO(&f);
        FD_SET(sock_h, &f);
        t.tv_sec = ms / 1000;
        t.tv_usec = (ms % 1000) * 1000;
        got = select(0, &f, NULL, NULL, &t);
        if (got <= 0) {
            return (got == 0 ? 0 : -1);
        }
        got = recv(sock_h, (CHAR *)buf, size, 0);
        if (got > 0) {
            return (got);
        }
        return (got < 0 && WSAGetLastError() == WSAEWOULDBLOCK ? 0 : -1);
    }
    for (;;) {
        if (in_console) {
            INPUT_RECORD r;

            while (PeekConsoleInputA(in_h, &r, 1, &n) && n > 0) {
                ReadConsoleInputA(in_h, &r, 1, &n);
                if (r.EventType == KEY_EVENT && r.Event.KeyEvent.bKeyDown
                 && r.Event.KeyEvent.uChar.AsciiChar != 0) {
                    buf[0] = (unsigned char)r.Event.KeyEvent.uChar.AsciiChar;
                    return (1);
                }
            }
        }
        else if (GetFileType(in_h) == FILE_TYPE_PIPE) {
            DWORD there = 0;

            if (!PeekNamedPipe(in_h, NULL, 0, NULL, &there, NULL)) {
                return (-1);
            }
            if (there > 0) {
                return (ReadFile(in_h, buf, (DWORD)size, &n, NULL) && n > 0 ? (INT)n : -1);
            }
        }
        else {
            return (ReadFile(in_h, buf, (DWORD)size, &n, NULL) && n > 0 ? (INT)n : -1);
        }
        if (ticks() >= end) {
            return (0);
        }
        Sleep(10);
    }
}

static GBOOL
con_write(const CHAR *buf, INT len)
{
    long long end = ticks() + SEND_MS;
    DWORD n;

    while (len > 0) {
        if (cfg.sock) {
            INT k = send(sock_h, buf, len, 0);

            if (k == SOCKET_ERROR) {
                if (WSAGetLastError() != WSAEWOULDBLOCK || ticks() > end) {
                    return (FALSE);
                }
                Sleep(10);
                continue;
            }
            n = (DWORD)k;
        }
        else if (!WriteFile(out_h, buf, (DWORD)len, &n, NULL)) {
            return (FALSE);
        }
        else if (n == 0) {                  /* a full pipe that does not wait */
            if (ticks() > end) {
                return (FALSE);
            }
            Sleep(10);
        }
        buf += n;
        len -= (INT)n;
    }
    return (TRUE);
}

#else

typedef INT lock_t;
#define NOLOCK (-1)

static INT in_h = 0, out_h = 1;
static GBOOL in_console;
static struct termios in_mode;

static long long
ticks(VOID)
{
    struct timespec t;

    clock_gettime(CLOCK_MONOTONIC, &t);
    return ((long long)t.tv_sec * 1000 + t.tv_nsec / 1000000);
}

static VOID
nap(INT ms)
{
    usleep((useconds_t)ms * 1000);
}

/* The game's files may have been copied in under names in any letter case. */
static const CHAR *
fixpath(const CHAR *name)
{
    static CHAR out[2][512];
    static INT turn;
    CHAR *res = out[turn ^= 1], part[256];
    const CHAR *p = name, *e;
    DIR *d;
    struct dirent *de;
    size_t n;

    if (access(name, F_OK) == 0) {
        return (name);
    }
    res[0] = '\0';
    for (;;) {
        e = strchr(p, '/');
        n = e == NULL ? strlen(p) : (size_t)(e - p);
        if (n >= sizeof(part) || strlen(res) + n + 2 > sizeof(out[0])) {
            return (name);
        }
        memcpy(part, p, n);
        part[n] = '\0';
        if ((d = opendir(res[0] == '\0' ? "." : res)) != NULL) {
            while ((de = readdir(d)) != NULL) {
                if (strcasecmp(de->d_name, part) == 0) {
                    strcpy(part, de->d_name);
                    break;
                }
            }
            closedir(d);
        }
        strcat(res, part);
        if (e == NULL) {
            return (res);
        }
        strcat(res, "/");
        p = e + 1;
    }
}

static lock_t
lock_alone(const CHAR *name)                /* as the door: flock             */
{
    INT fd = open(name, O_RDWR | O_CREAT | O_CLOEXEC, 0666);

    if (fd >= 0 && flock(fd, LOCK_EX | LOCK_NB) != 0) {
        close(fd);
        fd = -1;
    }
    return (fd);
}

static lock_t
lock_data(VOID)
{
    lock_t h;
    INT i;

    for (i = 0 ; i < 1500 ; i++) {
        if ((h = lock_alone("PORT.LCK")) != NOLOCK) {
            return (h);
        }
        nap(10);
    }
    return (NOLOCK);
}

static VOID
unlock(lock_t h)
{
    close(h);
}

static GBOOL
con_open(VOID)
{
    struct termios t;

    signal(SIGHUP, SIG_IGN);                /* seen as the end of the input   */
    signal(SIGPIPE, SIG_IGN);
    if (cfg.sock) {
        in_h = out_h = (INT)cfg.handle;
    }
    else if (tcgetattr(in_h, &in_mode) == 0) {
        in_console = TRUE;
        t = in_mode;
        cfmakeraw(&t);
        tcsetattr(in_h, TCSANOW, &t);
    }
    return ((GBOOL)(fcntl(in_h, F_GETFD) != -1 && fcntl(out_h, F_GETFD) != -1));
}

static VOID
con_close(VOID)
{
    if (in_console) {
        tcsetattr(in_h, TCSANOW, &in_mode);
    }
}

static INT
con_read(unsigned char *buf, INT size, INT ms)
{
    struct pollfd p;
    ssize_t n;

    p.fd = in_h;
    p.events = POLLIN;
    n = poll(&p, 1, ms);
    if (n <= 0) {
        return (n == 0 || errno == EINTR ? 0 : -1);
    }
    n = read(in_h, buf, (size_t)size);
    if (n > 0) {
        return ((INT)n);
    }
    return (n < 0 && (errno == EAGAIN || errno == EINTR) ? 0 : -1);
}

static GBOOL
con_write(const CHAR *buf, INT len)
{
    struct pollfd p;
    ssize_t n;

    while (len > 0) {
        p.fd = out_h;
        p.events = POLLOUT;
        if (poll(&p, 1, SEND_MS) <= 0) {    /* takes nothing: dead            */
            return (FALSE);
        }
        n = write(out_h, buf, (size_t)(len > 512 ? 512 : len));
        if (n < 0) {
            if (errno == EAGAIN || errno == EINTR) {
                nap(5);
                continue;
            }
            return (FALSE);
        }
        buf += n;
        len -= (INT)n;
    }
    return (TRUE);
}

#endif

/* --- the caller --------------------------------------------------------- */

static CHAR obuf[4096];
static INT olen;

static VOID
flush_out(VOID)
{
    if (olen > 0 && line_state != HUNGUP && !con_write(obuf, olen)) {
        line_state = HUNGUP;
    }
    olen = 0;
}

static VOID
put(unsigned char c)                        /* one CP437 character            */
{
    static const unsigned short uni[128] = {
        0x00C7,0x00FC,0x00E9,0x00E2,0x00E4,0x00E0,0x00E5,0x00E7,0x00EA,0x00EB,0x00E8,0x00EF,0x00EE,0x00EC,
        0x00C4,0x00C5,0x00C9,0x00E6,0x00C6,0x00F4,0x00F6,0x00F2,0x00FB,0x00F9,0x00FF,0x00D6,0x00DC,0x00A2,
        0x00A3,0x00A5,0x20A7,0x0192,0x00E1,0x00ED,0x00F3,0x00FA,0x00F1,0x00D1,0x00AA,0x00BA,0x00BF,0x2310,
        0x00AC,0x00BD,0x00BC,0x00A1,0x00AB,0x00BB,0x2591,0x2592,0x2593,0x2502,0x2524,0x2561,0x2562,0x2556,
        0x2555,0x2563,0x2551,0x2557,0x255D,0x255C,0x255B,0x2510,0x2514,0x2534,0x252C,0x251C,0x2500,0x253C,
        0x255E,0x255F,0x255A,0x2554,0x2569,0x2566,0x2560,0x2550,0x256C,0x2567,0x2568,0x2564,0x2565,0x2559,
        0x2558,0x2552,0x2553,0x256B,0x256A,0x2518,0x250C,0x2588,0x2584,0x258C,0x2590,0x2580,0x03B1,0x00DF,
        0x0393,0x03C0,0x03A3,0x03C3,0x00B5,0x03C4,0x03A6,0x0398,0x03A9,0x03B4,0x221E,0x03C6,0x03B5,0x2229,
        0x2261,0x00B1,0x2265,0x2264,0x2320,0x2321,0x00F7,0x2248,0x00B0,0x2219,0x00B7,0x221A,0x207F,0x00B2,
        0x25A0,0x00A0
    };
    unsigned u;

    if (olen > (INT)sizeof(obuf) - 4) {
        flush_out();
    }
    if (c < 128) {
        obuf[olen++] = (CHAR)c;
    }
    else if (cfg.utf8) {
        u = uni[c - 128];
        if (u < 0x800) {
            obuf[olen++] = (CHAR)(0xC0 | (u >> 6));
        }
        else {
            obuf[olen++] = (CHAR)(0xE0 | (u >> 12));
            obuf[olen++] = (CHAR)(0x80 | ((u >> 6) & 63));
        }
        obuf[olen++] = (CHAR)(0x80 | (u & 63));
    }
    else {
        obuf[olen++] = (CHAR)c;
        if (c == 255 && cfg.sock) {
            obuf[olen++] = (CHAR)c;         /* telnet: IAC IAC                */
        }
    }
}

static VOID
puts_raw(const CHAR *s)
{
    while (*s != '\0') {
        put((unsigned char)*s++);
    }
}

static INT ink = 7, paper = 0;

static VOID
paint(VOID)
{
    static const INT pc[8] = { 0, 4, 2, 6, 1, 5, 3, 7 };
    CHAR s[32];

    if (cfg.ansi) {
        snprintf(s, sizeof(s), "\x1b[0;%s%s3%d;4%dm", (ink & 8) ? "1;" : "", (ink & 16) ? "5;" : "",
                 pc[ink & 7], pc[paper]);
        puts_raw(s);
    }
}

/* The next typed character, telnet negotiation taken out and line ends made one CR; 0 = none in ms,
 * -1 = the visit is over */
static INT
getch_ms(INT ms)
{
    static unsigned char buf[256];
    static INT have, at, tel;
    static GBOOL last_cr;
    long long now, end = ticks() + ms;
    INT c;

    flush_out();
    for (;;) {
        if (line_state != UP) {
            return (-1);
        }
        while (at < have) {
            c = buf[at++];
            if (cfg.sock) {
                switch (tel) {
                case 0:
                    if (c == 255) {
                        tel = 1;
                        continue;
                    }
                    break;
                case 1:
                    tel = c == 250 ? 3 : (c >= 251 && c <= 254) ? 2 : 0;
                    if (c != 255) {
                        continue;
                    }
                    break;
                case 2:
                    tel = 0;
                    continue;
                case 3:
                    if (c == 255) {
                        tel = 4;
                    }
                    continue;
                default:
                    tel = c == 240 ? 0 : 3;
                    continue;
                }
            }
            if (last_cr && (c == '\n' || c == 0)) {
                last_cr = FALSE;
                continue;
            }
            last_cr = (GBOOL)(c == '\r');
            if (c == '\n') {
                c = '\r';
            }
            if (c != 0) {
                return (c);
            }
        }
        now = ticks();
        if (now >= deadline) {
            line_state = TIMEUP;
            continue;
        }
        if (now >= end) {
            return (0);
        }
        at = have = 0;
        c = con_read(buf, sizeof(buf), (INT)(end - now < 200 ? end - now : 200));
        if (c < 0) {
            line_state = HUNGUP;
            continue;
        }
        have = c;
    }
}

static INT
getkey(VOID)                                /* waits; -1 = the visit is over  */
{
    INT c = getch_ms(IDLE_MS);

    if (c == 0) {
        line_state = IDLE;
        c = -1;
    }
    return (c);
}

static VOID
pause_(VOID)
{
    static const CHAR more[] = "  [MORE]";
    INT i;

    puts_raw(more);
    getkey();
    for (i = 0 ; more[i] != '\0' ; i++) {
        puts_raw("\b \b");
    }
    rows = 0;
}

static VOID
newline(VOID)
{
    puts_raw("\r\n");
    if (++rows >= ROWS) {
        pause_();
    }
}

static GBOOL
getline_(CHAR *out, INT size)               /* FALSE = the visit is over      */
{
    INT n = 0, c;

    for (;;) {
        if ((c = getkey()) < 0) {
            return (FALSE);
        }
        if (c == '\r') {
            break;
        }
        if (c == 8 || c == 127) {
            if (n > 0) {
                n--;
                puts_raw("\b \b");
            }
        }
        else if (c >= 32 && (c < 127 || !cfg.utf8) && n < size - 1) {
            out[n++] = (CHAR)c;
            put((unsigned char)c);
        }
    }
    out[n] = '\0';
    rows = 0;
    puts_raw("\r\n");
    return (TRUE);
}

VOID
teosigm_say(const CHAR *s)
{
    INT c;

    for ( ; *s != '\0' && line_state == UP ; s++) {
        if (*s != '`') {
            if (*s == '\n') {
                newline();
            }
            else if ((unsigned char)*s >= 32) {
                put((unsigned char)*s);
            }
            continue;
        }
        if (*++s == '\0') {
            break;
        }
        if ((c = teosrul_colour(*s)) >= 0) {
            ink = c;
            paint();
        }
        else if (*s == '\\') {
            newline();
        }
        else if (*s == 'r') {
            if (s[1] == '\0') {
                break;
            }
            s++;
            if (*s >= '0' && *s <= '7') {
                paper = *s - '0';
                paint();
            }
        }
        else if (*s == 'c') {
            puts_raw(cfg.ansi ? "\x1b[2J\x1b[H\r\n\r\n" : "\r\n\r\n");
            rows = 2;
        }
    }
}

VOID
teosigm_sayln(const CHAR *s)
{
    teosigm_say(s);
    if (line_state == UP) {
        newline();
    }
}

/* --- the game's files --------------------------------------------------- */

/* GAME.LCK is held across a read and its write, PORT.LCK while a file is open, always in this order */
static lock_t
game_lock(VOID)
{
    long long end = ticks() + 60000;
    lock_t h;

    while ((h = lock_alone("GAME.LCK")) == NOLOCK && ticks() < end) {
        nap(10);
    }
    return (h);
}

static GBOOL
rec_at(const CHAR *name, INT n, INT size, VOID *out)     /* PORT.LCK is held */
{
    FILE *f = fopen(fixpath(name), "rb");
    GBOOL ok;

    if (f == NULL) {
        return (FALSE);
    }
    ok = (GBOOL)(n > 0 && fseek(f, (long)(n - 1) * size, SEEK_SET) == 0
                 && fread(out, (size_t)size, 1, f) == 1);
    fclose(f);
    return (ok);
}

static GBOOL
rec_read(const CHAR *name, INT n, INT size, VOID *out)
{
    lock_t d = lock_data();
    GBOOL ok;

    if (d == NOLOCK) {
        return (fail("the game's files are busy"));
    }
    ok = rec_at(name, n, size, out);
    unlock(d);
    return (ok ? TRUE : fail("no such record"));
}

static INT
rec_count(const CHAR *name, INT size, INT most)
{
    lock_t d = lock_data();
    FILE *f;
    long n = 0;

    if (d == NOLOCK) {
        return (0);
    }
    if ((f = fopen(fixpath(name), "rb")) != NULL) {
        if (fseek(f, 0, SEEK_END) == 0) {
            n = ftell(f) / size;
        }
        fclose(f);
    }
    unlock(d);
    return (n > most ? most : (INT)n);
}

/* --- teosigm.h ----------------------------------------------------------- */

const CHAR *
teosigm_error(VOID)
{
    return (errtext);
}

INT
teosigm_me(VOID)
{
    return (cfg.trader);
}

LONG
teosigm_room(const struct t_user_rec *u)
{
    return (teosrul_room(u, items));
}

GBOOL
teosigm_trader(struct t_user_rec *out)
{
    if (!rec_read("TRADER.DAT", cfg.trader, SZ_USER_REC, out)) {
        return (FALSE);
    }
    base_rec = *out;
    return (TRUE);
}

GBOOL
teosigm_save(const struct t_user_rec *in)
{
    struct t_user_rec live;
    struct teosrul_env env;
    struct t_plan_rec *pl;
    const CHAR *why = NULL;
    lock_t g, d;
    FILE *f;

    env.items = items;
    env.planets = teosigm_planets();
    env.planet_ok = TRUE;
    if (in->planet != base_rec.planet) {
        pl = malloc(sizeof(*pl));
        env.planet_ok = (GBOOL)(pl != NULL && teosigm_planet((INT)in->planet, pl));
        free(pl);
    }
    if ((g = game_lock()) == NOLOCK) {
        return (fail("the game's files are busy"));
    }
    if ((d = lock_data()) == NOLOCK) {
        unlock(g);
        return (fail("the game's files are busy"));
    }
    f = fopen(fixpath("TRADER.DAT"), "r+b");
    if (f == NULL) {
        why = "TRADER.DAT cannot be opened";
    }
    else {
        if (fseek(f, (long)(cfg.trader - 1) * SZ_USER_REC, SEEK_SET) != 0
         || fread(&live, SZ_USER_REC, 1, f) != 1) {
            why = "TRADER.DAT cannot be read";
        }
        else if (memcmp(live.names, base_rec.names, sizeof(live.names)) != 0 || live.deleted) {
            why = "the trader is no longer there";
        }
        else if ((why = teosrul_merge(&live, &base_rec, in, &env)) == NULL) {
            if (fseek(f, (long)(cfg.trader - 1) * SZ_USER_REC, SEEK_SET) != 0
             || fwrite(&live, SZ_USER_REC, 1, f) != 1 || fflush(f) != 0) {
                why = "TRADER.DAT cannot be written";
            }
        }
        if (fclose(f) != 0 && why == NULL) {
            why = "TRADER.DAT cannot be written";
        }
    }
    unlock(d);
    unlock(g);
    if (why != NULL) {
        return (fail(why));
    }
    base_rec = *in;                         /* further changes count from here */
    return (TRUE);
}

INT
teosigm_planets(VOID)
{
    return (rec_count("PLANETS.DAT", SZ_PLAN_REC, NPLANETS));
}

INT
teosigm_traders(VOID)
{
    return (rec_count("TRADER.DAT", SZ_USER_REC, NTRADERS));
}

GBOOL
teosigm_planet(INT n, struct t_plan_rec *out)
{
    if (n < 1 || n > NPLANETS || !rec_read("PLANETS.DAT", n, SZ_PLAN_REC, out)) {
        return (fail("no such planet"));
    }
    return (out->more[3] ? fail("no such planet") : TRUE);      /* deleted    */
}

GBOOL
teosigm_ship(INT n, struct t_ship_rec *out)
{
    return (n > 0 && rec_read("SHIP.DAT", n, SZ_SHIP_REC, out) ? TRUE : fail("no such ship"));
}

GBOOL
teosigm_item(INT n, struct t_c1 *out)
{
    if (n < 1 || n > 40 || items[n - 1].name[0] == 0) {
        return (fail("no such item"));
    }
    *out = items[n - 1];
    return (TRUE);
}

GBOOL
teosigm_other(INT n, struct teosigm_pub *out)
{
    struct t_user_rec u;

    if (n < 1 || n > NTRADERS || !rec_read("TRADER.DAT", n, SZ_USER_REC, &u) || u.deleted
     || u.names[0] == 0 || (u.names[0] == 1 && u.names[1] == 'X')) {
        return (fail("no such trader"));
    }
    memset(out, 0, sizeof(*out));
    teosigm_pget(out->name, u.names, sizeof(out->name));
    teosigm_pget(out->ship, u.man1, sizeof(out->ship));
    out->exp = u.exp;
    out->planet = (SHORT)(u.cloaked ? 0 : u.planet);
    out->org = u.org;
    out->cartel = u.cartel;
    out->male = u.male;
    out->on_now = u.on_now;
    return (TRUE);
}

LONG
teosigm_random(LONG n)
{
    return (n < 1 ? 0 : (LONG)((double)rand() / ((double)RAND_MAX + 1.0) * n));
}

LONG
teosigm_timeleft(VOID)
{
    long long left = (deadline - ticks()) / 1000;

    return (left < 0 ? 0 : (LONG)left);
}

CHAR *
teosigm_pget(CHAR *out, const UCHAR8 *p, INT size)
{
    INT n = p[0] < size - 1 ? p[0] : size - 1;

    memcpy(out, p + 1, (size_t)n);
    out[n] = '\0';
    return (out);
}

VOID
teosigm_pset(UCHAR8 *p, INT size, const CHAR *s)
{
    size_t n = strlen(s);

    if (n > (size_t)size - 1) {
        n = (size_t)size - 1;
    }
    if (n > 255) {
        n = 255;
    }
    p[0] = (UCHAR8)n;
    memcpy(p + 1, s, n);
}

/* a text file of the game, locked, with something added to its end */
static GBOOL
append(const CHAR *name, const CHAR *heading, const CHAR *text)
{
    lock_t g, d;
    FILE *f;
    GBOOL ok = FALSE;

    if ((g = game_lock()) == NOLOCK) {
        return (fail("the game's files are busy"));
    }
    if ((d = lock_data()) == NOLOCK) {
        unlock(g);
        return (fail("the game's files are busy"));
    }
    if ((f = fopen(fixpath(name), "a")) != NULL) {
        fseek(f, 0, SEEK_END);
        if (ftell(f) == 0) {
            fputs(heading, f);
        }
        fputs(text, f);
        ok = (GBOOL)(fflush(f) == 0 && !ferror(f));
        if (fclose(f) != 0) {
            ok = FALSE;
        }
    }
    unlock(d);
    unlock(g);
    return (ok ? TRUE : fail("the file cannot be written"));
}

/* cleaned text as lines of the game's files; FALSE = nothing usable */
static GBOOL
as_lines(CHAR *out, INT size, const CHAR *text, const CHAR *indent, INT width)
{
    CHAR clean[TEOSIGM_TEXT + 8], part[256];
    const CHAR *p = clean;
    INT n = 0;

    if (strlen(text) > TEOSIGM_TEXT || !teosrul_clean(clean, sizeof(clean), text)) {
        return (fail("the text is empty or too long"));
    }
    out[0] = '\0';
    while ((p = teosrul_line(part, sizeof(part), p, width)) != NULL) {
        if (n + (INT)strlen(part) + 8 > size) {
            return (fail("the text is empty or too long"));
        }
        n += sprintf(out + n, "%s%s\n", indent, part);
    }
    return (TRUE);
}

GBOOL
teosigm_mail(INT to, const CHAR *text)
{
    static CHAR body[3 * TEOSIGM_TEXT], all[sizeof(body) + 80];
    struct teosigm_pub who;
    CHAR name[40];

    if (mails >= TEOSIGM_MAILS) {
        return (fail("no more letters in this visit"));
    }
    if (!teosigm_other(to, &who) || !as_lines(body, sizeof(body), text, "  ", 76)) {
        return (FALSE);                     /* two spaces: no line can start with @ */
    }
    snprintf(name, sizeof(name), "MAIL/MAIL%d.DAT", to);
    snprintf(all, sizeof(all), "@MESSAGE `%%%.25s\n%s@DONE\n", teosigm_game.name, body);
    if (!append(name, "", all)) {
        return (FALSE);
    }
    mails++;
    return (TRUE);
}

static VOID
centre(CHAR *out, const CHAR *text, INT width)          /* as the game does   */
{
    INT pad = (width - teosrul_visible(text)) / 2;

    sprintf(out, "%*s%s%*s", pad, "", text, pad, "");
}

GBOOL
teosigm_news(const CHAR *text)
{
    static CHAR body[3 * TEOSIGM_TEXT], all[sizeof(body) + 128];
    CHAR head[160], mid[120], date[48];
    time_t t = time(NULL);

    if (newses >= TEOSIGM_NEWSES) {
        return (fail("no more news in this visit"));
    }
    if (!as_lines(body, sizeof(body), text, "", 78)) {
        return (FALSE);
    }
    strftime(date, sizeof(date), "Todays Galaxy News For %m/%d/%Y", localtime(&t));
    centre(mid, date, 78);
    snprintf(head, sizeof(head), "`%%`r1%s`r0`\\\n", mid);
    centre(mid, "`1\xC4`!\xC4`%\xC4`!\xC4`1\xC4", 76);
    snprintf(all, sizeof(all), "%s%s\n", body, mid);
    if (!append("LOGNOW.TXT", head, all)) {
        return (FALSE);
    }
    newses++;
    return (TRUE);
}

/* --- the visit ----------------------------------------------------------- */

static GBOOL
number(const CHAR *s, long long lo, long long hi, long long *out)
{
    CHAR *e;
    long long v = strtoll(s, &e, 10);

    if (e == s || *e != '\0' || v < lo || v > hi) {
        return (FALSE);
    }
    *out = v;
    return (TRUE);
}

static const CHAR *
read_igmx(VOID)                             /* NULL = good, else what is wrong */
{
    CHAR name[32], s[600], *v;
    GBOOL ver = FALSE, node = FALSE, trader = FALSE, secs = FALSE, tran = FALSE, locks = FALSE;
    long long n;
    FILE *f;

    cfg.handle = -1;
    snprintf(name, sizeof(name), "IGMX.%d", cfg.node);
    if ((f = fopen(fixpath(name), "r")) == NULL) {
        return ("there is no IGMX file: this program is started by the game");
    }
    while (fgets(s, sizeof(s), f) != NULL) {
        s[strcspn(s, "\r\n")] = '\0';
        if ((v = strchr(s, '=')) == NULL) {
            continue;
        }
        *v++ = '\0';
        if (strcmp(s, "version") == 0) {
            ver = (GBOOL)(strcmp(v, "2") == 0);
        }
        else if (strcmp(s, "node") == 0) {
            node = (GBOOL)(number(v, 0, 32767, &n) && n == cfg.node);
        }
        else if (strcmp(s, "trader") == 0 && (trader = number(v, 1, NTRADERS, &n)) != 0) {
            cfg.trader = (INT)n;
        }
        else if (strcmp(s, "seconds_left") == 0 && (secs = number(v, -86400, 604800, &n)) != 0) {
            cfg.seconds = (LONG)n;
        }
        else if (strcmp(s, "ansi") == 0) {
            cfg.ansi = (GBOOL)(strcmp(v, "1") == 0);
        }
        else if (strcmp(s, "charset") == 0) {
            cfg.utf8 = (GBOOL)(strcmp(v, "utf8") == 0);
        }
        else if (strcmp(s, "transport") == 0) {
            cfg.sock = (GBOOL)(strcmp(v, "socket") == 0);
            tran = (GBOOL)(cfg.sock || strcmp(v, "stdio") == 0);
        }
        else if (strcmp(s, "handle") == 0 && number(v, 0, 0x7FFFFFFFFFFFLL, &n)) {
            cfg.handle = n;
        }
        else if (strcmp(s, "locks") == 0) {
            locks = (GBOOL)(strcmp(v, "glock1") == 0);
        }
        else if (strcmp(s, "session_locked") == 0) {
            cfg.locked = (GBOOL)(strcmp(v, "1") == 0);
        }
    }
    fclose(f);
    if (!ver || !locks) {
        return ("the IGMX file is damaged or for another version");
    }
    if (!node || !trader || !secs || !tran || (cfg.sock && cfg.handle < 0)) {
        return ("the IGMX file is damaged");
    }
    return (NULL);
}

static INT
refuse(const CHAR *why)
{
    fprintf(stderr, "%s: %s\n", teosigm_game.name, why);
    return (126);
}

INT
main(INT argc, CHAR *argv[])
{
    static struct t_superset game;
    struct t_user_rec me;
    CHAR line[TEOSIGM_LINE], name[32];
    const CHAR *why;
    VOID *mem;
    INT i, rc;
    long long n;

    cfg.node = -1;
    for (i = 1 ; i < argc ; i++) {
        if (strcmp(argv[i], "-dir") == 0 && i + 1 < argc) {
            if (chdir(argv[++i]) != 0) {
                return (refuse("the game directory cannot be opened"));
            }
        }
        else if (number(argv[i], 0, 32767, &n)) {
            cfg.node = (INT)n;
        }
    }
    if (teosigm_game.apiver != TEOSIGM_API) {
        return (refuse("built for another version of teosigm.h"));
    }
    if (cfg.node < 0) {
        return (refuse("which node?  Install it in PLANCFG as:  <this program> *"));
    }
    if ((why = read_igmx()) != NULL) {
        return (refuse(why));
    }
    if (!cfg.locked) {                      /* else igmrun holds it           */
        snprintf(name, sizeof(name), "ON%d.LCK", cfg.trader);
        if (lock_alone(name) == NOLOCK) {
            return (refuse("the trader is in use on another node"));
        }
    }
    if (!rec_read("GAME.DAT", 1, SZ_SUPERSET, &game)) {
        return (refuse("GAME.DAT cannot be read"));
    }
    memcpy(items, game.c, sizeof(items));
    if (!teosigm_trader(&me) || me.deleted) {
        return (refuse("the trader cannot be read"));
    }
    if (!con_open()) {
        return (refuse("the caller's connection was not handed over"));
    }
    if ((mem = calloc(1, (size_t)(teosigm_game.memsize > 0 ? teosigm_game.memsize : 1))) == NULL) {
        con_close();
        return (refuse("no memory"));
    }
    srand((unsigned)time(NULL) ^ ((unsigned)cfg.trader << 16) ^ (unsigned)ticks());
    deadline = ticks() + (long long)cfg.seconds * 1000;

    puts_raw("\r\n");
    paint();
    rc = teosigm_game.enter(mem);
    while (rc != TEOSIGM_LEAVE && line_state == UP && getline_(line, sizeof(line))) {
        rc = teosigm_game.input(mem, line);
    }
    if (rc == TEOSIGM_LEAVE && line_state == UP && rows > 0) {
        pause_();                           /* the game clears the screen     */
    }
    if (teosigm_game.gone != NULL) {
        teosigm_game.gone(mem);
    }
    free(mem);
    if (line_state == TIMEUP || line_state == IDLE) {
        puts_raw(line_state == TIMEUP ? "\r\n\r\n  Your time is up.\r\n"
                                      : "\r\n\r\n  Are you still there?  Back to your ship.\r\n");
    }
    else if (line_state == UP) {
        getch_ms(50);                       /* the LF some send after CR is not the game's */
    }
    ink = 7;
    paper = 0;
    paint();
    flush_out();
    con_close();
    return (0);
}
