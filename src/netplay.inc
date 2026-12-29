/* A match between two copies of the game (README "Play online"). The game's own online play does the work: once both have the same
 * agreement it exchanges the pads and nothing else, tick by tick, and each side runs the whole match. Xbox Live, which carried
 * the packets, is replaced here; the opponent comes from the server (live.inc), the connection between the two PCs is net_link.h.
 * ESPN NFL 2K5's src/netplay.inc is the same for that game: the functions here are the twins of those there. */
#include <stdarg.h>
#include "net_link.h"
#include "launcher.h"

#define NP_PROTOCOL 1u                  /* one more for every change that makes a match come out differently, or its packets */
#define NP_SOCKET   0x00994020u         /* the game's match socket */
#define LV_CHALLENGE 0x00AE4EF8u        /* its socket for challenges (live.inc) */
#define NP_PEER     0x00994620u         /* the other side's address, as far as the game knows; then its port */
#define NP_AGREED   0x00AE5A00u         /* the agreement: users, players, settings, seed (0xE6F50) */
#define NP_OWN      0x00994860u         /* our four users of 0x30 bytes: name, number, flags */
#define NP_OTHER    0x00994920u         /* the other side's */
#define NP_SLOTS    0x00AC8FA0u         /* everybody in the match, 8 of 0x3C bytes: in use, ours, which, name, number */
#define NP_IN_SLOTS 0x00AC9180u         /* how many */
#define NP_CONTEXT  0x00AC2A24u         /* the menus: a stack of screens, 8 bytes each, and at 0x100 how deep */
#define NP_STARTS   0x00994540u         /* 1: a match is about to start */
#define NP_SESSION  0x00994544u         /* 1, 2: the match is on */
#define NP_RNG      0x00CB5BE0u         /* the match's random numbers */
#define NP_SETTINGS 0x00CB64E0u         /* the game's settings (0x54A10): what is played, level, .. minutes a quarter at 0x6C */
#define NP_SETTINGS_BYTES 0x1D4u
#define NP_TRUCK    0x0DE0u             /* a created player of 24/7, as the two exchange them (0x1177C0) */

static struct {
    int on, side, lost, differ, kept, said_same;
    uint8_t own_settings[NP_SETTINGS_BYTES];
    int bad[NL_CHECKS];
    uint32_t tick, first[NL_CHECKS];
    struct { uint32_t tick; uint16_t v[NL_CHECKS]; } own[512];
    NlChecks batch;
    ULONGLONG told;
} s_np;
static NlPlayer s_np_me;
static const char *const np_names[NL_CHECKS] = {"random numbers", "clock and state", "players", "other bodies", "-", "-"};

static int live_on(void);
static int lv_socket(uint32_t s);
static uint32_t lv_tell(uint32_t to, const void *data, uint32_t bytes);
static uint32_t lv_told(uint32_t to, uint32_t room, uint32_t from, uint32_t port);
static void live_left(void);

/* Two copies' lines have the same clock (this PC's), in seconds. */
static void np_log(const char *format, ...)
{
    char text[1024];
    va_list v;
    va_start(v, format);
    vsnprintf(text, sizeof text, format, v);
    va_end(v);
    fprintf(stderr, "[NET] %.2f %s", GetTickCount64() % 10000000 / 1000.0, text);
}

static int np_on(void) { return s_np.on; }
void netplay_quit(void) { nl_close(); }

/* Calls a function of the game: arguments in ecx / edx (+ pushed ones), which it pops itself. */
static uint32_t np_call(void (*fn)(void), uint32_t ecx, uint32_t edx)
{
    g_ecx = ecx;
    g_edx = edx;
    PUSH32(g_esp, 0);
    fn();
    return g_eax;
}

static uint32_t np_hash(uint32_t h, uint32_t va, uint32_t bytes)
{
    uint32_t i;
    for (i = 0; i < bytes; i += 4) h = (h ^ MEM32(va + i)) * 16777619u;
    return h;
}

/* Is this a packet the game would send, and one it can take? It did not have to ask: Xbox Live let nobody else in. The first byte
 * is the kind; with 0x80 it wants an answer and a number follows, with 0x40 it is that answer (0xE3C80, 0xE58B0).
 * 1: pads: the tick, then records whose first byte says how long they are (0x63A10), or one byte that asks for them again.
 * 7: a hello. 8: a piece of the created player of 24/7: where it goes, how long it is, and it (0xE2260 copies it unasked).
 * Not let through: 4, who hears whom, and 5, the leagues'. */
static int np_sound(const uint8_t *b, int n)
{
    const int kind = b[0] & 0x3F;
    int at = 2;
    if (n < 2) return 0;
    if (b[0] & 0x40) return n == 2;
    if (kind == 7) return n == 2;
    if (kind == 8) return (b[0] & 0x80) && n >= 6 && n == 6 + (b[4] | b[5] << 8) && (b[2] | b[3] << 8) + n - 6 <= (int)NP_TRUCK;
    if (b[0] != 1 || n > 0x301) return 0;
    while (at < n) at += (int)MEM32(0x490668 + 4 * (b[at] & 31));
    return n == 2 || at == n;
}

/* NBA_NET_CHECK=1: every packet that is not pads is written down. */
static void np_note(const char *what, const uint8_t *b, int n, int well)
{
    const char *e = getenv("NBA_NET_CHECK");
    if (e && *e == '1' && b[0] != 1)
        np_log("%s %02X, number %d, %d bytes (%02X%02X %02X%02X)%s; ours %d, theirs %d\n", what, b[0], n > 1 ? b[1] : -1, n, n > 3 ? b[3] : 0, n > 3 ? b[2] : 0,
               n > 5 ? b[5] : 0, n > 5 ? b[4] : 0, well ? "" : " NOT TAKEN", MEM8(0x994681), MEM8(0x994680));
}

/* The game's sockets: open (0x37A880, ecx = its five words; address, port, where to), close, send, receive. With a server there:
 * the one for challenges goes through it, the match socket is quiet until there is a match, the others do not open. */
static void np_open(void (*own)(void))
{
    const uint32_t s = g_ecx, ok = lv_socket(s);
    if (!live_on()) { own(); return; }
    MEM32(s) = ok ? 1 : 0xFFFFFFFF;
    MEM32(s + 4) = MEM32(s + 8) = MEM32(s + 12) = MEM32(s + 16) = 0;
    g_eax = ok;
    RET(3);
}
void sub_0037A880(void) { np_open(sub_0037A880_gen); }
void sub_0037A8E0(void) { np_open(sub_0037A8E0_gen); }
void sub_0037A940(void)
{
    if (!live_on()) { sub_0037A940_gen(); return; }
    MEM32(g_ecx) = 0xFFFFFFFF;
    RET(0);
}
void sub_0037A9C0(void)                 /* edx data; length, address, port */
{
    const uint32_t bytes = MEM32(g_esp + 4);
    if (!live_on()) { sub_0037A9C0_gen(); return; }
    if (g_ecx == LV_CHALLENGE) g_eax = lv_tell(MEM32(g_esp + 8), (const void *)XBOX_PTR(g_edx), bytes);
    else {
        g_eax = np_on() && g_ecx == NP_SOCKET && bytes <= 1024 && nl_send((const void *)XBOX_PTR(g_edx), (int)bytes) ? bytes : 0;
        if (g_ecx == NP_SOCKET && bytes) np_note("sent", (const uint8_t *)XBOX_PTR(g_edx), (int)bytes, g_eax != 0);
    }
    RET(3);
}

/* The packets with numbers (np_sound): each side sends one, waits for the other's with the same number and for the answer to its own
 * (0xE5AF0), then sends the next. When this PC was held up for a moment, the answer and the other side's next one are read together;
 * then the numbers are not the same again and both wait until they give up: "Unable to synchronize the consoles". So: the next one
 * waits here until we are there, and one from before, sent again because our answer was lost, only gets its answer.
 * 1 = the game may have it. NBA_NET_HITCH=<ms> (tests): before the game, packets are only read once in so long; NBA_NET_AS_WAS=1: without this. */
static struct { int n; uint8_t b[1100]; } s_np_next;
static int np_in_turn(const uint8_t *b, int n)
{
    const uint8_t ours = MEM8(0x994681);
    uint8_t answer[2];
    if (!(b[0] & 0x80) || b[1] == ours || getenv("NBA_NET_AS_WAS")) return 1;
    if (b[1] == (uint8_t)(ours + 1)) {
        memcpy(s_np_next.b, b, n);
        s_np_next.n = n;
        return 0;
    }
    answer[0] = (uint8_t)((b[0] & 0x3F) | 0x40);
    answer[1] = b[1];
    nl_send(answer, 2);
    return 0;
}
static int np_hitch(void)
{
    static int every = -1;
    if (every < 0) { const char *e = getenv("NBA_NET_HITCH"); every = e ? atoi(e) : 0; }
    return every > 20 && MEM32(NP_SESSION) == 1 && GetTickCount64() % every > 20;
}

void sub_0037AA50(void)                 /* edx room; its size, where the sender's address and port go */
{
    const uint32_t room = MEM32(g_esp + 4), from = MEM32(g_esp + 8), port = MEM32(g_esp + 12);
    uint8_t b[1100];
    int n = 0;
    if (!live_on()) { sub_0037AA50_gen(); return; }
    if (g_ecx == LV_CHALLENGE) { g_eax = lv_told(g_edx, room, from, port); RET(3); return; }
    if (np_on() && g_ecx == NP_SOCKET && s_np_next.n && s_np_next.b[1] == MEM8(0x994681)) {
        memcpy(b, s_np_next.b, n = s_np_next.n);
        s_np_next.n = 0;
    } else if (np_on() && g_ecx == NP_SOCKET && !np_hitch())
        while ((n = nl_recv(b, sizeof b)) > 0) {
            const int well = (uint32_t)n <= room && np_sound(b, n);
            np_note("came", b, n, well);
            if (well && np_in_turn(b, n)) break;
        }
    if (n > 0) {
        memcpy((void *)XBOX_PTR(g_edx), b, n);
        if (from) MEM32(from) = MEM32(NP_PEER);
        if (port) MEM16(port) = 32000;
    }
    g_eax = n > 0 ? n : 0;
    RET(3);
}

/* Is the cable in: yes. */
void sub_00047720(void) { if (!live_on()) { sub_00047720_gen(); return; } MEM32(0x95E310) = 1; RET(0); }

/* Somebody leaves the table of players (ecx), without the voice chat. */
void sub_00212030(void)
{
    const uint32_t at = NP_SLOTS + 0x3C * (g_ecx & 7);
    if (!np_on()) { sub_00212030_gen(); return; }
    if (MEM32(at)) --MEM32(NP_IN_SLOTS);
    memset((void *)XBOX_PTR(at), 0, 0x3C);
    RET(0);
}

/* The table of players from both sides' four users (ecx = our side): a side's four pads follow each other. */
void sub_000E3100(void)
{
    int side, i;
    if (!np_on()) { sub_000E3100_gen(); return; }
    memset((void *)XBOX_PTR(NP_SLOTS), 0, 8 * 0x3C);
    MEM32(NP_IN_SLOTS) = 0;
    for (side = 0; side < 2; ++side)
        for (i = 0; i < 4; ++i) {
            const uint32_t from = (side == s_np.side ? NP_OWN : NP_OTHER) + 0x30 * i, at = NP_SLOTS + 0x3C * (4 * side + i);
            if (!MEM16(from)) continue;
            MEM32(at) = 1;
            MEM32(at + 4) = side == s_np.side;
            MEM32(at + 8) = i;
            memcpy((void *)XBOX_PTR(at + 0x10), (const void *)XBOX_PTR(from), 0x20);
            memcpy((void *)XBOX_PTR(at + 0x30), (const void *)XBOX_PTR(from + 0x20), 12);
            ++MEM32(NP_IN_SLOTS);
        }
    RET(0);
}

/* The pads of a tick are not both there (ecx = 1): the game's wait, at once over when the other side has left. */
void sub_000E8E10(void); void sub_00063D10(void);
void sub_000E98F0(void)
{
    if (np_on() && g_ecx == 1 && nl_gone() && !s_np.lost) {
        s_np.lost = 1;
        np_log("tick %u: the other side has left\n", s_np.tick);
        np_call(sub_000E8E10, 1, 0);    /* "Connection with opponent lost" */
        g_ecx = 1;
    }
    sub_000E98F0_gen();
}

/* ---- the start ---- */

/* NBA_NET_SCRAMBLE=1 (tests, one side): other settings than usual, all those the agreement does not carry. */
static void np_scramble(void)
{
    const char *e = getenv("NBA_NET_SCRAMBLE");
    uint32_t at, n = 0;
    if (!e || *e != '1') return;
    for (at = NP_SETTINGS + 4; at < NP_SETTINGS + NP_SETTINGS_BYTES; at += 4) {
        const uint32_t v = MEM32(at);
        if (v < 2) MEM32(at) = !v;
        else if (v >= 0x3D000000u && v <= 0x3F800000u) MEMF(at) = MEMF(at) > 0.5f ? 0.2f : 0.9f;
        else continue;
        ++n;
    }
    np_log("%u settings changed for the test\n", n);
}

void sub_000A45A0(void);
static void np_start(int side)
{
    if (!s_np.kept) memcpy(s_np.own_settings, (const void *)XBOX_PTR(NP_SETTINGS), sizeof s_np.own_settings);
    s_np.kept = 1;
    np_scramble();
    s_np.side = side;
    s_np.on = 1;
    s_np.lost = s_np.differ = 0;
    s_np.tick = 0;
    s_np_next.n = 0;
    memset(s_np.bad, 0, sizeof s_np.bad);
    memset(s_np.own, 0xFF, sizeof s_np.own);
    np_call(sub_000A45A0, MEM32(NP_CONTEXT), 0);                /* both with the rosters of the disc */
}

static void np_report(void)
{
    char text[256];
    int i;
    nl_stats(text, sizeof text);
    np_log("the online match is over after %u ticks; %s\n", s_np.tick, text);
    for (i = 0; i < (int)NL_CHECKS; ++i)
        if (s_np.bad[i]) np_log("  %s: %d differ, first at tick %u\n", np_names[i], s_np.bad[i], s_np.first[i]);
    if (!s_np.differ) np_log("  the two matches were the same\n");
}

/* After every picture: is the match over, and are its screens gone? Then the online menus go on. */
void netplay_frame(void)
{
    static int idle;
    static uint32_t shown;
    uint32_t menus, depth, i;
    int over;
    if (!live_on() || !(menus = MEM32(NP_CONTEXT)) || (depth = MEM32(menus + 0x100)) > 31) return;
    if (MEM32(menus + 8 * depth) != shown) {
        shown = MEM32(menus + 8 * depth);
        if (np_on() || getenv("NBA_LIVE_TRACE")) np_log("screen %X (%u deep), session %u\n", shown, depth, MEM32(NP_SESSION));
    }
    over = np_on() && !MEM32(NP_SESSION) && !MEM32(NP_STARTS);
    for (i = 0; over && i <= depth; ++i) {
        const uint32_t s = MEM32(menus + 8 * i);
        over = s != 0x4AF44Cu && s != 0x4DCF4Cu && s != 0x4DDB2Cu;      /* (what a match runs under: 0x209F30) */
    }
    idle = over ? idle + 1 : 0;
    if (idle < 30) return;
    np_report();
    nl_close();
    if (s_np.kept) memcpy((void *)XBOX_PTR(NP_SETTINGS), s_np.own_settings, sizeof s_np.own_settings);
    s_np.kept = s_np.on = 0;
    live_left();
}

/* What has to be the same on both PCs: this port's part of a match, the game, and its data: 64 pieces of each file and its size, so
 * another release or a changed file is noticed, a small change not always; the checksums during the match notice that. */
static uint32_t np_file(uint32_t h, const char *path, int pieces)
{
    static uint8_t b[1 << 16];
    HANDLE f = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    LARGE_INTEGER size, at;
    DWORD n, i;
    int k;
    if (f == INVALID_HANDLE_VALUE || !GetFileSizeEx(f, &size)) { if (f != INVALID_HANDLE_VALUE) CloseHandle(f); return h * 16777619u ^ 1; }
    h = (h ^ (uint32_t)size.QuadPart) * 16777619u;
    for (k = 0; !pieces || k < pieces; ++k) {
        if (pieces) {
            at.QuadPart = size.QuadPart / pieces * k & ~(LONGLONG)4095;
            SetFilePointerEx(f, at, NULL, FILE_BEGIN);
        }
        if (!ReadFile(f, b, pieces ? 4096 : sizeof b, &n, NULL) || !n) break;
        for (i = 0; i < n; ++i) h = (h ^ b[i]) * 16777619u;
    }
    CloseHandle(f);
    return h;
}
const char *nba_game_files(void);       /* main.c */
static void np_identity(NlPlayer *me, const char *name)
{
    char path[1200];
    int i;
    memset(me, 0, sizeof *me);
    me->protocol = NP_PROTOCOL;
    snprintf(path, sizeof path, "%s\\default.xbe", nba_game_files());
    me->game = np_file(2166136261u, path, 0);
    me->data = 2166136261u;
    for (i = 0; i < 16; ++i) {
        snprintf(path, sizeof path, "%s\\vc_53450031\\%X", nba_game_files(), i);
        me->data = np_file(me->data, path, 64);
    }
    for (i = 0; i < 15 && name[i]; ++i) me->name[i] = (uint8_t)name[i];
}

/* ---- are the two matches the same? ---- */

/* NBA_NET_DUMP=<file>:<tick>,<tick>,...  writes the game's variables on these ticks, to compare two copies. */
static void np_dump(uint32_t at)
{
    const char *e = getenv("NBA_NET_DUMP"), *t = e ? strrchr(e, ':') : NULL;
    if (!t) return;
    for (++t; *t; t += strcspn(t, ","), t += *t == ',')
        if (strtoul(t, NULL, 0) == at) {
            char name[300];
            FILE *f;
            snprintf(name, sizeof name, "%.*s.%u", (int)(strrchr(e, ':') - e), e, at);
            f = fopen(name, "wb");
            if (f) { fwrite((const void *)XBOX_PTR(0x48D000), 1, 0x893000, f); fclose(f); }     /* .rdata to the end of .data */
        }
}

/* The random numbers always: everything that happens on the court uses them, so they part soon after anything else does. On
 * both sides with NBA_NET_CHECK=1 (tests) also what else was seen to be the same in both: more memory than is worth it for everybody,
 * and in the first seconds it may be what an earlier match left; so a difference there is only written down. */
static int s_np_more = -1;
static void np_look(uint32_t sum[NL_CHECKS])
{
    memset(sum, 0, NL_CHECKS * sizeof *sum);
    sum[0] = np_hash(2166136261u, NP_RNG, 0x1C0);
    if (s_np_more < 0) { const char *e = getenv("NBA_NET_CHECK"); s_np_more = e && *e == '1'; }
    if (!s_np_more || MEM32(NP_SESSION) != 2) return;
    sum[1] = np_hash(np_hash(2166136261u, 0xCB5DA0, 0x740), 0x97E000, 0x1800);
    sum[2] = np_hash(2166136261u, 0x982000, 0xE000);
    sum[3] = np_hash(2166136261u, 0xABC000, 0x5000);
}

/* The game's reading of the pads (0x70A40 calls it once a tick), then: the game compares one byte of the random numbers a tick, which
 * does not notice a ball that lies elsewhere; so both sides send short checksums of what matters as well. */
void sub_00064500(void)
{
    uint32_t sum[NL_CHECKS], i, k, at;
    static NlChecks c;
    static int have;
    sub_00064500_gen();
    if (!np_on() || !np_call(sub_00063D10, 0, 0)) return;
    at = MEM32(0x974FA0) - MEM32(0x974FA8);     /* the tick now played: pads are sent so many ahead */
    if (!s_np.tick) { have = 0; np_log("exchanging pads, %u ticks ahead\n", MEM32(0x974FA8)); }
    ++s_np.tick;
    np_look(sum);
    np_dump(at);
    s_np.own[at % 512].tick = at;
    if (at % NL_BATCH == 0) s_np.batch.tick = at;
    for (i = 0; i < NL_CHECKS; ++i) s_np.batch.v[at % NL_BATCH][i] = s_np.own[at % 512].v[i] = (uint16_t)(sum[i] ^ sum[i] >> 16);
    if (at % NL_BATCH == NL_BATCH - 1 && s_np.batch.tick == at - (NL_BATCH - 1)) nl_send_checks(&s_np.batch);
    while (have || (have = nl_recv_checks(&c)) != 0) {
        if ((int)(c.tick + NL_BATCH - 1 - at) > 0) break;   /* the other side is ahead: later */
        have = 0;
        for (k = 0; k < NL_BATCH; ++k) {
            const uint32_t t = c.tick + k, o = t % 512;
            if (s_np.own[o].tick != t) continue;            /* (long ago) */
            for (i = 0; i < NL_CHECKS; ++i)
                if (s_np.own[o].v[i] != c.v[k][i] && !s_np.bad[i]++) {
                    s_np.first[i] = t;
                    if (!i) s_np.differ = 1;
                    np_log("tick %u: %s differ\n", t, np_names[i]);
                }
        }
    }
    if (s_np.differ && !getenv("NBA_NET_KEEP")) MEM32(0x977878) = 1;    /* the game's own "a network problem has been encountered" */
    if (GetTickCount64() - s_np.told > 10000) {
        char text[256];
        s_np.told = GetTickCount64();
        nl_stats(text, sizeof text);
        np_log("tick %u (%u ahead)%s; %s\n", at, MEM32(0x974FA8), s_np.differ ? " NOT THE SAME" : "", text);
    }
}
