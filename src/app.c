/*
 * app.c - Application state machine, timing and the main loop.
 */
#include "app.h"
#include "audio.h"
#include "config.h"
#include "font.h"
#include "game.h"
#include "graphics.h"
#include "input.h"
#include "menu.h"
#include "overlay.h"
#include "particles.h"
#include "score.h"
#include "settings.h"
#include "storage.h"
#include "theme.h"
#include "types.h"
#include "ui.h"

#include <pspctrl.h>
#include <pspkernel.h>
#include <psprtc.h>
#include <string.h>

typedef struct {
    GameState state;
    GameState settingsReturnState;   /* settings can be entered from pause  */

    Settings settings;
    HighScoreTable scores;
    Game game;

    float time;                      /* seconds since start, for animation  */
    bool running;
    bool settingsDirty;

    u64 lastTick;
    u32 tickResolution;
} App;

static App g_app;
static volatile bool g_exitRequested = false;

void App_RequestExit(void)
{
    g_exitRequested = true;
}

/* --- Timing ------------------------------------------------------------- */
static float CalculateDeltaTime(void)
{
    u64 now = 0;
    float delta;

    if (sceRtcGetCurrentTick(&now) < 0 || g_app.tickResolution == 0) {
        return 1.0f / 60.0f;   /* fall back to one vsync */
    }
    if (now <= g_app.lastTick) {
        g_app.lastTick = now;
        return 0.0f;
    }

    delta = (float)(now - g_app.lastTick) / (float)g_app.tickResolution;
    g_app.lastTick = now;

    if (delta > MAX_DELTA_TIME) {
        delta = MAX_DELTA_TIME;   /* a long stall must not teleport the snake */
    }
    return delta;
}

static unsigned int MakeSeed(void)
{
    u64 tick = 0;

    sceRtcGetCurrentTick(&tick);
    return (unsigned int)(tick ^ (tick >> 32)) | 1u;
}

/* --- State transitions -------------------------------------------------- */
static void SaveSettingsIfDirty(void)
{
    if (g_app.settingsDirty) {
        Settings_Save(&g_app.settings);
        g_app.settingsDirty = false;
    }
}

static void StartRun(void)
{
    int best = Score_BestFor(&g_app.scores, g_app.settings.mode,
                             g_app.settings.difficulty);

    Game_Start(&g_app.game, &g_app.settings, best, MakeSeed());
    g_app.state = STATE_PLAYING;
}

/* Records the finished run and moves to the game over screen. */
static void FinishRun(void)
{
    int rank = Score_Insert(&g_app.scores, DEFAULT_PLAYER_NAME, g_app.game.score,
                            g_app.game.mode, g_app.game.difficulty);

    if (rank >= 0) {
        Score_Save(&g_app.scores);
    }
    GameOver_Reset(rank);
    g_app.state = STATE_GAME_OVER;
}

static void EnterState(GameState state)
{
    switch (state) {
        case STATE_MAIN_MENU:   MainMenu_Reset();     break;
        case STATE_MODE_SELECT: ModeSelect_Reset();   break;
        case STATE_SETTINGS:    SettingsMenu_Reset(); break;
        case STATE_HIGH_SCORES: HighScores_Reset();   break;
        case STATE_PAUSED:      Pause_Reset();        break;
        default: break;
    }
    g_app.state = state;
}

/* --- Per-state update --------------------------------------------------- */
static void UpdateMainMenu(float deltaTime)
{
    switch (MainMenu_Update(deltaTime)) {
        case MENU_ACTION_PLAY:
            StartRun();
            break;
        case MENU_ACTION_MODE_SELECT:
            EnterState(STATE_MODE_SELECT);
            break;
        case MENU_ACTION_HIGH_SCORES:
            EnterState(STATE_HIGH_SCORES);
            break;
        case MENU_ACTION_SETTINGS:
            g_app.settingsReturnState = STATE_MAIN_MENU;
            EnterState(STATE_SETTINGS);
            break;
        case MENU_ACTION_EXIT:
            g_app.running = false;
            break;
        default:
            break;
    }
}

static void UpdateModeSelect(float deltaTime)
{
    switch (ModeSelect_Update(deltaTime, &g_app.settings)) {
        case MENU_ACTION_SETTINGS_CHANGED:
            g_app.settingsDirty = true;
            break;
        case MENU_ACTION_PLAY:
            SaveSettingsIfDirty();
            StartRun();
            break;
        case MENU_ACTION_BACK:
            SaveSettingsIfDirty();
            EnterState(STATE_MAIN_MENU);
            break;
        default:
            break;
    }
}

static void UpdateSettings(float deltaTime)
{
    switch (SettingsMenu_Update(deltaTime, &g_app.settings)) {
        case MENU_ACTION_SETTINGS_CHANGED:
            g_app.settingsDirty = true;
            break;
        case MENU_ACTION_BACK:
            SaveSettingsIfDirty();
            EnterState(g_app.settingsReturnState);
            break;
        default:
            break;
    }
}

static void UpdateHighScores(float deltaTime)
{
    if (HighScores_Update(deltaTime) == MENU_ACTION_BACK) {
        EnterState(STATE_MAIN_MENU);
    }
}

static void UpdatePlaying(float deltaTime)
{
    if (!Game_IsOver(&g_app.game) && Input_Pressed(PSP_CTRL_START)) {
        Audio_PlaySfx(SFX_PAUSE);
        EnterState(STATE_PAUSED);
        return;
    }

    Game_Update(&g_app.game, deltaTime);

    /* Let the death animation finish before the summary appears. */
    if (Game_IsOver(&g_app.game) && Game_IsDeathAnimationDone(&g_app.game)) {
        FinishRun();
    }
}

static void UpdatePaused(float deltaTime)
{
    switch (Pause_Update(deltaTime)) {
        case PAUSE_ACTION_RESUME:
            g_app.state = STATE_PLAYING;
            break;
        case PAUSE_ACTION_RESTART:
            StartRun();
            break;
        case PAUSE_ACTION_SETTINGS:
            g_app.settingsReturnState = STATE_PAUSED;
            EnterState(STATE_SETTINGS);
            break;
        case PAUSE_ACTION_QUIT:
            EnterState(STATE_MAIN_MENU);
            break;
        default:
            break;
    }
}

static void UpdateGameOver(float deltaTime)
{
    switch (GameOver_Update(deltaTime)) {
        case GAMEOVER_ACTION_RETRY:
            StartRun();
            break;
        case GAMEOVER_ACTION_MENU:
            EnterState(STATE_MAIN_MENU);
            break;
        default:
            break;
    }
}

static void UpdateState(float deltaTime)
{
    switch (g_app.state) {
        case STATE_SPLASH:
            if (Splash_Update(deltaTime)) {
                EnterState(STATE_MAIN_MENU);
            }
            break;
        case STATE_MAIN_MENU:   UpdateMainMenu(deltaTime);   break;
        case STATE_MODE_SELECT: UpdateModeSelect(deltaTime); break;
        case STATE_SETTINGS:    UpdateSettings(deltaTime);   break;
        case STATE_HIGH_SCORES: UpdateHighScores(deltaTime); break;
        case STATE_PLAYING:     UpdatePlaying(deltaTime);    break;
        case STATE_PAUSED:      UpdatePaused(deltaTime);     break;
        case STATE_GAME_OVER:   UpdateGameOver(deltaTime);   break;
        default:
            /* An unknown state is a bug, not a crash: recover to the menu. */
            EnterState(STATE_MAIN_MENU);
            break;
    }
}

/* --- Per-state render --------------------------------------------------- */
static void RenderState(const Theme *theme)
{
    switch (g_app.state) {
        case STATE_SPLASH:
            Splash_Render(theme);
            break;
        case STATE_MAIN_MENU:
            MainMenu_Render(theme, &g_app.settings, &g_app.scores, g_app.time);
            break;
        case STATE_MODE_SELECT:
            ModeSelect_Render(theme, &g_app.settings, g_app.time);
            break;
        case STATE_SETTINGS:
            /* Keep the play field visible when settings came from pause. */
            if (g_app.settingsReturnState == STATE_PAUSED) {
                Game_Render(&g_app.game, theme);
                UI_DimScreen(190);
            }
            SettingsMenu_Render(theme, &g_app.settings, g_app.time);
            break;
        case STATE_HIGH_SCORES:
            HighScores_Render(theme, &g_app.scores, g_app.time);
            break;
        case STATE_PLAYING:
            Game_Render(&g_app.game, theme);
            break;
        case STATE_PAUSED:
            Game_Render(&g_app.game, theme);
            Pause_Render(theme, g_app.time);
            break;
        case STATE_GAME_OVER:
            Game_Render(&g_app.game, theme);
            GameOver_Render(theme, &g_app.game, g_app.time);
            break;
        default:
            break;
    }
}

/* --- Lifecycle ---------------------------------------------------------- */
bool App_Init(const char *argv0)
{
    memset(&g_app, 0, sizeof(g_app));

    Storage_Init(argv0);
    Settings_Load(&g_app.settings);   /* falls back to defaults on failure */
    Score_Load(&g_app.scores);

    if (!Gfx_Init()) {
        return false;
    }
    if (!Font_Init()) {
        Gfx_Shutdown();
        return false;
    }

    Input_Init();
    Particles_Reset();

    /* Audio is optional: the game stays playable if the driver fails. */
    if (Audio_Init()) {
        Audio_SetSfxVolume(g_app.settings.sfxVolume);
        Audio_SetMusicVolume(g_app.settings.musicVolume);
    }

    g_app.tickResolution = sceRtcGetTickResolution();
    sceRtcGetCurrentTick(&g_app.lastTick);

    g_app.running = true;
    g_app.settingsReturnState = STATE_MAIN_MENU;
    Splash_Reset();
    g_app.state = STATE_SPLASH;

    return true;
}

void App_Run(void)
{
    while (g_app.running && !g_exitRequested) {
        float deltaTime = CalculateDeltaTime();
        const Theme *theme = Theme_Get(g_app.settings.theme);

        g_app.time += deltaTime;

        Input_Update(deltaTime);
        UpdateState(deltaTime);
        Audio_Update();

        Gfx_BeginFrame();
        Gfx_Clear(theme->backgroundBottom);
        RenderState(theme);
        Gfx_EndFrame();
    }

    SaveSettingsIfDirty();
}

void App_Shutdown(void)
{
    SaveSettingsIfDirty();
    Audio_Shutdown();
    Font_Shutdown();
    Gfx_Shutdown();
}
