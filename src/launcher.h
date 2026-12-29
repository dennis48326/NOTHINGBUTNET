/* The start-up launcher (launcher.cpp): opens in the game window before
 * anything loads, picks the game files, the music folder and the PC options,
 * and keeps them in NothingButNet.ini beside the exe. Escape in the game comes back
 * to it (main.c leave_game: the exe starts again with --launcher; the
 * recompiled runtime sits at fixed addresses and cannot be set up twice in one
 * process). */
#ifndef NBA_LAUNCHER_H
#define NBA_LAUNCHER_H

#ifdef __cplusplus
extern "C" {
#endif

#define NBA_SERVER "majesticjupiter.com"

enum { NBA_ASPECT_4_3, NBA_ASPECT_16_9, NBA_ASPECT_STRETCH };

/* Paths are in the ANSI code page, as main.c and the toolkit use them. */
typedef struct {
    char game_dir[1024];     /* game=       "" = found beside the exe (nba_game_dir) */
    char save_dir[1024];     /* saves=      "" = `saves` beside the game files */
    char music_dir[1024];    /* music=      "" = `music` beside the game files */
    int  fullscreen;         /* fullscreen= the display's own size, borderless */
    int  window_w, window_h; /* window=     WxH, windowed mode */
    int  aspect;             /* aspect=     4:3 | 16:9 (the game's widescreen mode) | stretch */
    int  msaa;               /* msaa=       1 (off), 2, 4, 8 */
    int  aniso;              /* aniso=      1 (the game's own), 2, 4, 8, 16 */
    int  scale;              /* resolution= auto (0) or 1..8 x the game's 640x480 / 720x480 */
    int  audio;              /* audio=      0 = muted */
    int  show_launcher;      /* launcher=   0 = straight into the game */
    char discord_name[16];   /* discord_name= the player's name on the server, from Discord; the launcher keeps it */
    char online_server[128]; /* in place of Xbox Live: NBA_SERVER, unless there is a server_override=address[:port] */
} NbaSettings;

void nba_settings_load(NbaSettings *s);         /* defaults, then NothingButNet.ini */
void nba_settings_save(const NbaSettings *s);
/* The folders the settings mean (environment, setting, default). */
void nba_game_dir(const NbaSettings *s, char *out, int size);
void nba_save_dir(const NbaSettings *s, char *out, int size);
void nba_music_dir(const NbaSettings *s, char *out, int size);

/* Runs the launcher in the game window (gfx_open done) until TIP OFF (1;
 * settings saved) or QUIT / the window closing (0; settings saved).
 * Tests: NBA_LAUNCHER_TEST=<seconds>[:<page 0-5>][:quit]: that page, TIP OFF
 * (or QUIT) by itself after that time; NBA_LAUNCHER_SHOT=<file.bmp>: its last
 * frame; NBA_LAUNCHER_MOUSE="<ms>:<move|down|up>:<x>:<y>,<ms>:shot:<file.bmp>":
 * a scripted mouse (client pixels); NBA_LAUNCHER_IMAGE=<iso>: as if dropped on the window. */
int nba_launcher_run(NbaSettings *s);

#ifdef __cplusplus
}
#endif
#endif
