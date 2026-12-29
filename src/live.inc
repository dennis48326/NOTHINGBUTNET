/* ESPN NBA 2K5 on the server that takes Xbox Live's place: what is this game's own. Xbox Live's library is live_xbox.inc in the shared
 * folder (../../../2K/nfl2k5/live, LIVE_HOME in CMakeLists.txt), for every game; at the end of this file is which of this game's functions
 * are which of the library's. Then the game's own code where it needs a change: news, errors, challenges, the way from a challenge to
 * the match (netplay.inc). NBA and NFL 2K5 have the same online code; the functions are the twins of those in NFL 2K5's src/live.inc. */
#define live_log np_log
#define LIVE_SEARCH_IDS {1, 2, 3, 4, 7, 8, 9, 10, 11}
#define LIVE_SEARCH_SESSION 4
#define LIVE_LETTER_PORT 0xE4B
#include "live_xbox.inc"

const LiveGame live_game = {0x53450031u, "ESPN NBA 2K5", "NBA", "NothingButNet_online.key", 1};    /* the title id is default.xbe's */

#define LV_WAIT_FN   0x000ED555u        /* our function's address: padding between two functions of the game */

static void live_game_play(uint32_t play[3])   /* (in live_link.c's thread) */
{
    NlPlayer me;
    np_identity(&me, s_lv.name);
    s_np_me = me;
    play[0] = me.protocol;
    play[1] = me.game;
    play[2] = me.data;
}
static int live_game_playing(void) { return np_on(); }
static void live_game_named(const char *name)
{
    int k;
    for (k = 0; k < 16; ++k) s_np_me.name[k] = (uint8_t)name[k];
}
static void live_game_records(void)     /* (NBA_LIVE_TRACE) */
{
    np_log("result: ours %u, theirs %u; side %u; points %u, %u\n", MEM32(0x994650), MEM32(0x994654), MEM32(0x99460C), MEM32(0x994658), MEM32(0x99465C));
}

/* The latest news. The game had them as a file of ESPN's (0x2D6D30) and shows them on a page of its own. */
#define LV_PAPER 0x00B1C700u            /* room for 2498 letters; how many: */
#define LV_PAPER_LETTERS 0x00B1DA88u
static void live_game_news(void) { MEM32(LV_PAPER_LETTERS) = lv_paper(LV_PAPER, 2498, 98, 2760); }
void sub_002D6D30(void)                 /* "Checking Latest News", on the way into Xbox Live */
{
    sub_002D6D30_gen();
    if (live_on()) live_game_news();
}

void sub_000E2DA0(void)                 /* an error in words (ecx) */
{
    char text[256];
    if (!live_on() || g_ecx != LV_SAY_WRONG) { sub_000E2DA0_gen(); return; }
    ll_explain(text, sizeof text);
    LV_DONE(lv_text(text), 0);
}

/* The game's own servers for news, leagues and rosters (ESPN's): there are none, and nothing is missing without them. */
void sub_000E6200(void) { if (!live_on()) { sub_000E6200_gen(); return; } MEM32(0x994548) = 0; LV_DONE(1, 0); }
void sub_00210E50(void) { if (!live_on()) { sub_00210E50_gen(); return; } LV_DONE(1, 0); }
void sub_00220EE0(void) { if (!live_on()) { sub_00220EE0_gen(); return; } MEM32(0xAE7670) = 1; RET(1); }

/* To the console's own menu, to manage accounts and the network: that is the launcher's ONLINE page. XLaunchNewImage does not come back. */
void nba_to_launcher(int online);       /* main.c */
static void lv_dashboard(uint32_t why)
{
    np_log("to the console's menu, reason %u\n", why);
    nba_to_launcher(1);
    for (;;) Sleep(1000);
}
void sub_00211F40(void) { if (!live_on()) { sub_00211F40_gen(); return; } lv_dashboard(1); }
void sub_00213380(void) { if (!live_on()) { sub_00213380_gen(); return; } lv_dashboard(2); }
void sub_0001BA67(void)                 /* XLaunchNewImage(which program, data): none = the console's menu */
{
    if (!live_on() || LV_ARG(0)) { sub_0001BA67_gen(); return; }
    lv_dashboard(LV_ARG(1) ? MEM32(LV_ARG(1)) : 0);
}

/* While "Sending Message." is shown: does it go on? The game takes the end of our failed task for "sent". 2 = failed: it says so. */
void sub_0021C0A0(void);
void sub_002D7030(void)
{
    if (!live_on()) { sub_002D7030_gen(); return; }
    MEM32(0xB1DD2C) = 2;
    np_call(sub_0021C0A0, MEM32(0xB1DD30), 0);
    LV_DONE(0, 1);
}

/* Voice: the game asks whether there is a headset, and there is none. The voice library is not started, and its functions,
 * which the game calls all the same, do nothing. */
void sub_002164B0(void) { if (!live_on()) { sub_002164B0_gen(); return; } LV_DONE(1, 0); }

/* Which of the game's sockets open (netplay.inc). */
static int lv_socket(uint32_t s) { return s == LV_CHALLENGE || s == NP_SOCKET; }

/* One found: how many fields, their types and sizes, where to: its attributes. Unlike NFL 2K5's search (lv_XOnlineMatchSearchParse), which
 * has them by their numbers, this one's results are (0x217AF0, 0x2179B0): four numbers, the host's name, four more numbers (the last
 * two: 24/7, and its player's level), then number 6, the 100 bytes with the settings; 7 is only searched for. */
static void lv_NbaMatchParse(void)
{
    static const uint8_t ids[10] = {1, 2, 3, 4, 5, 8, 9, 10, 11, 6};
    const LvHit *h = lv_hit((const void *)XBOX_PTR(LV_ARG(0) + 4));
    uint32_t i, to = LV_ARG(3);
    for (i = 0; h && i < LV_ARG(1) && i < sizeof ids; ++i) {
        const uint32_t type = MEM32(LV_ARG(2) + 8 * i), room = type ? MEM32(LV_ARG(2) + 8 * i + 4) : 8;
        uint32_t bytes = 0;
        int at = 0;
        LvAttr a;
        if (type == 0x200000) to += 2;
        for (; at + (int)sizeof a <= h->bytes; at += a.bytes) {
            memcpy(&a, h->body + at, sizeof a);
            at += sizeof a;
            if (at + a.bytes > h->bytes) break;
            if (a.id != ids[i]) continue;
            bytes = min(a.bytes, type == 0x100000 ? room - 2 : room);
            memcpy((void *)XBOX_PTR(to), h->body + at, bytes);
            break;
        }
        if (type == 0x200000) MEM16(to - 2) = (uint16_t)bytes;
        to += room;
    }
    LV_DONE(h ? 0 : LV_E_FAIL, 4);
}

/* A box with words (edx) and buttons. "Your online roster has not been verified by the ESPN VIDEOGAMES service": it never will be again,
 * and both sides play with the disc's (np_start). */
void sub_000ED4F0(void)
{
    if (live_on() && g_edx == 0x4AADD8) { LV_DONE(1, 6); return; }
    sub_000ED4F0_gen();
}

/* ---- from a challenge to the match ---- */

static void live_wait(void)             /* under the box "Contacting ...": 1 = keep it */
{
    g_eax = lv_meeting(!s_np.side, &s_np_me);
    RET(1);
}
recomp_func_t live_lookup(uint32_t va) { return va == LV_WAIT_FN ? live_wait : (recomp_func_t)0; }

static void lv_box(const char *text, uint32_t buttons, uint32_t wait)
{
    const uint32_t words = lv_text(text);
    PUSH32(g_esp, 0);
    PUSH32(g_esp, 0xFFFFFFFFu);
    PUSH32(g_esp, 0);
    PUSH32(g_esp, 0);
    PUSH32(g_esp, wait);
    PUSH32(g_esp, buttons);
    np_call(sub_000ED4F0, 0xCA6780, words);
}

/* The two are agreed (ecx: 0 = the one who was challenged, whose match it is): on to the match. */
void sub_000E4610(void)
{
    const uint32_t side = g_ecx;
    const uint32_t with = MEM32(NP_PEER) >> 8;
    const char *minutes = getenv("NBA_LIVE_QUARTER");
    char name[16], text[512], why[256];
    int i;
    if (!live_on()) { sub_000E4610_gen(); return; }
    for (i = 0; i < 15; ++i) name[i] = (char)MEM16(0x994628 + 2 * i);
    name[15] = 0;
    np_log("a match with %s, as side %u; settings %08X %08X, seed %08X, flags %08X\n", name, side,
           MEM32(NP_AGREED + 0x1D8), MEM32(NP_AGREED + 0x1DC), MEM32(NP_AGREED + 0x1E0), MEM32(NP_AGREED + 0x1E8));
    s_np.side = (int)side;
    lv_meet(with, 25000);
    snprintf(text, sizeof text, "Contacting %s.", name);
    lv_box(text, 0, LV_WAIT_FN);
    if (nl_state() != NL_AGREED) {
        nl_explain(why, sizeof why);
        np_log("no way to %s: state %d, %s\n", name, nl_state(), why);
        nl_close();
        snprintf(text, sizeof text, "%s could not be reached. %s", name, nl_reason(NULL) == NL_NO_ANSWER ? "" : why);
        lv_box(text, 0x4AB274, 0);
        if (side) MEM32(0xAE4F24) = 7;  /* "This game session is no longer available": and back to the menu */
        RET(0);
        return;
    }
    if (minutes)                        /* (tests; the same on both sides) */
        MEM32(NP_AGREED + 0x1D8) = (MEM32(NP_AGREED + 0x1D8) & ~0x3FC000u) | (strtoul(minutes, NULL, 0) & 255) << 14;
    np_start((int)side);
    lv_session_shown(0);
    g_ecx = side;
    sub_000E4610_gen();
}

/* It is over (netplay_frame): back in the online menus, where another one may follow. */
static void live_left(void) { lv_session_shown(1); }

/* ---- which function is which ---- */

LIVE_GIVES(sub_00324001, LV_E_FAIL, 2)
LIVE_GIVES(sub_00324006, LV_E_FAIL, 3)
LIVE_GIVES(sub_0032400B, LV_E_FAIL, 3)
LIVE_GIVES(sub_00324010, LV_E_FAIL, 3)
LIVE_GIVES(sub_00324015, LV_E_FAIL, 3)
LIVE_GIVES(sub_0032401A, LV_E_FAIL, 4)
LIVE_GIVES(sub_00324036, LV_E_FAIL, 4)
LIVE_GIVES(sub_00324057, LV_E_FAIL, 6)
LIVE_GIVES(sub_0032407B, LV_E_FAIL, 4)
LIVE_GIVES(sub_003240DB, LV_E_FAIL, 6)
LIVE_GIVES(sub_0032410E, LV_E_FAIL, 5)
LIVE_GIVES(sub_00324117, LV_E_FAIL, 5)
LIVE_GIVES(sub_00324120, LV_E_FAIL, 2)
LIVE_GIVES(sub_003241B4, LV_E_FAIL, 1)
LIVE_GIVES(sub_0042E359, 0, 2)
LIVE_GIVES(sub_0042E364, 0, 1)
LIVE_FUNCTION(sub_0042E36F, XNetXnAddrToInAddr)
LIVE_GIVES(sub_0042E386, LV_E_FAIL, 4)
LIVE_GIVES(sub_0042E3D5, 0, 5)
LIVE_FUNCTION(sub_0042E3E4, XNetQosLookup)
LIVE_GIVES(sub_0042E400, 0, 1)
LIVE_FUNCTION(sub_00443280, XOnlineTaskContinue)
LIVE_FUNCTION(sub_0044328B, XOnlineTaskClose)
LIVE_FUNCTION(sub_00443296, XOnlineGetUsers)
LIVE_FUNCTION(sub_004432A1, XOnlineLogon)
LIVE_GIVES(sub_004432B0, 0x1510F0u, 1)     /* XOnlineLogonTaskGetResults: well */
LIVE_FUNCTION(sub_004432BB, XOnlineChangeLogonUsers)
LIVE_FUNCTION(sub_004432D1, XOnlineGetLogonUsers)
LIVE_GIVES(sub_004432DC, LV_E_FAIL, 2)     /* XOnlineGetServiceInfo */
LIVE_GIVES(sub_0044336B, LV_E_FAIL, 9)
LIVE_GIVES(sub_00443398, LV_E_FAIL, 2)
LIVE_GIVES(sub_004433E5, LV_E_FAIL, 6)
LIVE_GIVES(sub_004433F4, LV_E_FAIL, 4)
LIVE_GIVES(sub_004433FF, LV_E_FAIL, 2)
LIVE_GIVES(sub_0044340A, LV_E_FAIL, 4)
LIVE_GIVES(sub_0044345B, LV_E_FAIL, 4)
LIVE_FUNCTION(sub_0044347C, XOnlineMatchSessionCreate)
LIVE_FUNCTION(sub_0044348B, XOnlineMatchSessionUpdate)
LIVE_FUNCTION(sub_004434BB, XOnlineMatchSessionGetInfo)
LIVE_FUNCTION(sub_004434C6, XOnlineMatchSessionDelete)
LIVE_FUNCTION(sub_0044351D, XOnlineMatchSearch)
LIVE_FUNCTION(sub_0044352C, XOnlineMatchSearchGetResults)
LIVE_FUNCTION(sub_00443537, NbaMatchParse)
LIVE_FUNCTION(sub_00443542, XOnlineMatchSearchResultsLen)
LIVE_FUNCTION(sub_00443579, XOnlineTitleIdIsSameTitle)
LIVE_FUNCTION(sub_0044358F, XOnlineNotificationSetState)
LIVE_FUNCTION(sub_004435B3, XOnlineNotificationIsPending)
LIVE_GIVES(sub_004435BE, 0, 3)
LIVE_FUNCTION(sub_004435C9, OwnAddressAndKey)
LIVE_GIVES(sub_004435D4, LV_E_FAIL, 7)
LIVE_TASK(sub_00443601, LT_START, 0, 1, 2)     /* XOnlineFriendsStartup */
LIVE_FUNCTION(sub_0044360C, XOnlineFriendsEnumerate)
LIVE_FUNCTION(sub_00443617, XOnlineFriendsEnumerateFinish)
LIVE_FUNCTION(sub_00443622, XOnlineFriendsGetLatest)
LIVE_FUNCTION(sub_0044366F, XOnlineFriendsGetTitleName)
LIVE_FUNCTION(sub_0044367A, XOnlineFriendsRemove)
LIVE_FUNCTION(sub_00443685, XOnlineFriendsRequest)
LIVE_FUNCTION(sub_004436B2, XOnlineFriendsGameInvite)
LIVE_FUNCTION(sub_004436D3, XOnlineFriendsRevokeGameInvite)
LIVE_FUNCTION(sub_004436F4, XOnlineFriendsAnswerRequest)
LIVE_FUNCTION(sub_004436FF, XOnlineFriendsAnswerGameInvite)
LIVE_GIVES(sub_0044370A, 0, 2)
LIVE_GIVES(sub_00443715, 1, 1)     /* no invitation accepted in another game */
LIVE_FUNCTION(sub_00443720, XOnlineMutelistGet)
LIVE_TASK(sub_0044372F, LT_START, 0, 1, 2)     /* whom we do not want to hear: there is no voice */
LIVE_GIVES(sub_0044373A, 0, 4)
LIVE_GIVES(sub_0044375C, 0, 4)
LIVE_GIVES(sub_0044377E, 0, 8)
LIVE_FUNCTION(sub_0044388E, XOnlineStatRead)
LIVE_FUNCTION(sub_00443899, XOnlineStatReadGetResult)
LIVE_FUNCTION(sub_004438A8, XOnlineStatLeaderEnumerate)
LIVE_FUNCTION(sub_004438B7, XOnlineStatLeaderEnumerateGetResults)
LIVE_GIVES(sub_00444B26, 0, 1)
LIVE_GIVES(sub_00445A0F, LV_E_FAIL, 4)
LIVE_GIVES(sub_00445A1A, LV_E_FAIL, 1)
LIVE_GIVES(sub_00446104, LV_E_FAIL, 1)
LIVE_GIVES(sub_0044610F, LV_E_FAIL, 4)
LIVE_GIVES(sub_0044763C, LV_E_FAIL, 3)
LIVE_GIVES(sub_00447647, LV_E_FAIL, 9)
LIVE_GIVES(sub_0044969C, LV_E_FAIL, 6)
LIVE_GIVES(sub_004496AB, LV_E_FAIL, 6)
LIVE_GIVES(sub_004496BA, LV_E_FAIL, 4)
LIVE_GIVES(sub_004496DF, LV_E_FAIL, 8)
LIVE_GIVES(sub_00449709, LV_E_FAIL, 1)
LIVE_GIVES(sub_00449714, LV_E_FAIL, 5)
LIVE_GIVES(sub_0044972E, LV_E_FAIL, 2)
LIVE_GIVES(sub_00449D63, 0, 2)
LIVE_GIVES(sub_00449D6E, 0, 1)
LIVE_GIVES(sub_0044AEBD, LV_E_FAIL, 3)
LIVE_GIVES(sub_0044AEC8, LV_E_FAIL, 3)
LIVE_GIVES(sub_0044AEE2, LV_E_FAIL, 3)
LIVE_GIVES(sub_0044AEED, LV_E_FAIL, 6)
LIVE_GIVES(sub_0044B142, LV_E_FAIL, 6)
LIVE_FUNCTION(sub_0044BE5B, ServerTime)
LIVE_TASK(sub_0044C53A, LT_DONE, 1, 4, 5)     /* a ranked match begins */
LIVE_TASK(sub_0044C549, LT_DONE, 1, 3, 4)
LIVE_FUNCTION(sub_0044C579, XOnlineArbitrationReport)
LIVE_GIVES(sub_0044D668, LV_E_FAIL, 10)
LIVE_GIVES(sub_0044D677, LV_E_FAIL, 5)
LIVE_FUNCTION(sub_0044DC50, XOnlineStringVerifyGetResults)
LIVE_TASK(sub_0044DF53, LT_DONE, 1, 4, 5)     /* XOnlineStringVerify: are these words decent */
LIVE_FUNCTION(sub_0044FEBC, XOnlineStatWrite)
