/*****************************************************************************
 *   igmmod.c                                                                 *
 *                                                                            *
 *   Planets: The Exploration of Space                               v2.10    *
 *   IGM kit - turns an IGM into a Major BBS / Worldgroup module              *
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

/* The counterpart of igmhost.c: compile it together with your IGM and with igmname.h, which holds the
 * names of your module.  Players come here from the Planets module (RTSPTEOS), which sends them with
 * substt 0 and gets them back with teosigm_leave().  See igmkit.doc, section 9. */
#include "gcomm.h"
#include "majorbbs.h"
#include "teosigm.h"
#include "igmname.h"

VOID EXPORT IGM_INIT(VOID);

static GBOOL igm_input(VOID);
static VOID igm_status(VOID);
static VOID igm_hangup(VOID);
static VOID igm_finish(VOID);

static struct module igmmodule = {
    "",                                     /* name shown on menus (MDF)     */
    NULL,                                   /* logon                         */
    igm_input,                              /* input                         */
    igm_status,                             /* status                        */
    NULL,                                   /* injoth                        */
    NULL,                                   /* logoff                        */
    igm_hangup,                             /* hangup                        */
    NULL,                                   /* nightly cleanup               */
    NULL,                                   /* delete account                */
    igm_finish                              /* shutdown                      */
};

static VOID **visit;                        /* one block per channel, or NULL */
static HMCVFILE igmmb;

VOID EXPORT
IGM_INIT(VOID)
{
    CHAR who[16];
    INT state;

    stlcpy(who, IGM_FILE, sizeof(who));
    stzcpy(igmmodule.descrp, gmdnam(IGM_FILE ".MDF"), MNMSIZ);
    state = register_module(&igmmodule);
    visit = (VOID **)alczer((UINT)nterms * sizeof(VOID *));
    igmmb = opnmsg(IGM_MCV);
    shocst(who, "%s", IGM_TITLE);
    if (teosigm_register(teosigm_game.name, state, teosigm_game.apiver) < 0) {
        shocst(who, "%s", "Not accepted by Planets: name in use or wrong version");
    }
}

static VOID
end_visit(INT chan)                         /* gone() once, then the memory  */
{
    VOID *mem = visit[chan];

    if (mem != NULL) {
        visit[chan] = NULL;
        if (teosigm_game.gone != NULL) {
            (*teosigm_game.gone)(mem);
        }
        galfree(mem);
    }
}

static GBOOL
igm_input(VOID)
{
    CHAR line[TEOSIGM_LINE];
    INT what;

    if (usrptr->flags & (INJOIP | ABOIP)) { /* a message from the BBS was shown: no line */
        return (TRUE);
    }
    if (usrptr->substt == 0) {
        end_visit(usrnum);
    }
    if (!teosigm_enter()) {
        if (visit[usrnum] != NULL) {        /* the visit is over: too long idle */
            end_visit(usrnum);
            teosigm_leave();
            return (TRUE);
        }
        setmbk(igmmb);                      /* not sent by the game          */
        prfmsg(IGMDIR);
        rstmbk();
        outprf(usrnum);
        clrprf();
        return (FALSE);
    }
    if (visit[usrnum] == NULL) {
        visit[usrnum] = alczer(teosigm_game.memsize < 1L ? 1 : (UINT)teosigm_game.memsize);
        usrptr->substt = 1;
        what = (*teosigm_game.enter)(visit[usrnum]);
    }
    else {
        rstrin();
        stlcpy(line, input, sizeof(line));
        what = (*teosigm_game.input)(visit[usrnum], line);
    }
    if (what == TEOSIGM_LEAVE) {
        end_visit(usrnum);
        teosigm_leave();
    }
    return (TRUE);
}

static VOID
igm_status(VOID)
{
    if (status != CYCLE) {
        dfsthn();
    }
    else if (visit[usrnum] != NULL && !teosigm_enter()) {
        end_visit(usrnum);
        teosigm_leave();
    }
}

static VOID
igm_hangup(VOID)                            /* no teosigm_ calls: the game may be gone already */
{
    end_visit(usrnum);
}

static VOID
igm_finish(VOID)
{
    INT i;

    for (i = 0 ; i < nterms ; i++) {
        end_visit(i);
    }
    clsmsg(igmmb);
}
