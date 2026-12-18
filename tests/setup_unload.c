// GUI_UnloadSetup and GUI_UnloadState (task 007). The setup owns every
// asset it holds: unloading it frees each one exactly once, a handed-over
// caller asset included, and nothing outside it. raylib logs every
// UnloadTexture and framebuffer unload; the test reads the ids from there.
#define IMPLEMENT_ALL
#include <stdarg.h>
#include "gui.h"
#include "tests/input.h"

#define MAX_IDS 64

static unsigned int unloaded[MAX_IDS];
static int          unloaded_count  = 0;
static unsigned int unloaded_fbo    = 0;

static void RecordUnloads(int level, const char *format, va_list args)
{
    (void)level;
    char text[256];
    vsnprintf(text, sizeof(text), format, args);
    unsigned int id = 0;
    if (sscanf(text, "TEXTURE: [ID %u] Unloaded texture data", &id) == 1 && unloaded_count < MAX_IDS) {
        unloaded[unloaded_count++] = id;
    }
    if (sscanf(text, "FBO: [ID %u] Unloaded framebuffer", &id) == 1) {
        unloaded_fbo = id;
    }
}

// GL reuses texture ids, so each step clears the list before acting.
static void ClearUnloads(void)
{
    unloaded_count  = 0;
    unloaded_fbo    = 0;
}

static int TimesUnloaded(unsigned int id)
{
    int times = 0;
    for (int i = 0; i < unloaded_count; i++) {
        if (unloaded[i] == id) times++;
    }
    return times;
}

static Texture2D CallerTexture(void)
{
    Image image = GenImageColor(4, 4, RED);
    Texture2D texture = LoadTextureFromImage(image);
    UnloadImage(image);
    return texture;
}

// Every texture id the setup holds (icons, cursors, font atlases and fonts).
static int SetupTextureIds(GUI_Setup *setup, unsigned int *ids)
{
    int count = 0;
    Texture2D *icons = (Texture2D *)&setup->icons.icons;
    for (int i = 0; i < EGUI_Icon_Count - 1; i++) {
        if (icons[i].id != 0) ids[count++] = icons[i].id;
    }
    for (int i = 0; i < EGUI_Cursor_Count; i++) {
        if (setup->cursors[i].texture.id != 0) ids[count++] = setup->cursors[i].texture.id;
    }
    for (int i = 0; i < EGUI_Font_Count; i++) {
        if (setup->fonts[i].atlas.texture.id != 0) ids[count++] = setup->fonts[i].atlas.texture.id;
        if (setup->fonts[i].custom.texture.id != 0) ids[count++] = setup->fonts[i].custom.texture.id;
    }
    return count;
}

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogCallback(RecordUnloads);
    SetTraceLogLevel(LOG_INFO);
    InitWindow(800, 450, "GUI test: setup unload");

    static GUI_Setup setup;
    setup = GUI_LoadSetupDefault();

    // Hand a caller texture over to the setup; the replaced icon is the caller's
    Texture2D replaced  = setup.icons.icons.Dog;
    Texture2D handed    = CallerTexture();
    Texture2D outside   = CallerTexture();
    setup.icons.icons.Dog = handed;
    UnloadTexture(replaced);

    unsigned int ids[MAX_IDS];
    int count = SetupTextureIds(&setup, ids);
    TEST_Expect("the default setup holds 11 icons, 4 cursors, 1 atlas, 1 font", count == 17);

    ClearUnloads();
    GUI_UnloadSetup(&setup);
    bool each_once = true;
    for (int i = 0; i < count; i++) {
        if (TimesUnloaded(ids[i]) != 1) each_once = false;
    }
    TEST_Expect("every asset in the setup is unloaded exactly once", each_once);
    TEST_Expect("nothing else is unloaded", unloaded_count == count);
    TEST_Expect("the handed-over caller texture is unloaded", TimesUnloaded(handed.id) == 1);
    TEST_Expect("a texture outside the setup is not unloaded", TimesUnloaded(outside.id) == 0);

    ClearUnloads();
    GUI_UnloadSetup(&setup);
    TEST_Expect("a second unload frees nothing", unloaded_count == 0);

    // Partial setup: only one cursor loaded
    static GUI_Setup partial;
    partial.cursors[EGUI_Cursor_Default].texture = CallerTexture();
    unsigned int partial_id = partial.cursors[EGUI_Cursor_Default].texture.id;
    ClearUnloads();
    GUI_UnloadSetup(&partial);
    TEST_Expect("a partial setup unloads only what it holds",
        unloaded_count == 1 && TimesUnloaded(partial_id) == 1);

    // State: the render buffer
    static GUI_State state;
    state = GUI_MakeStateDefault((Vector2){ 800, 450 });
    unsigned int fbo = state.buffer.id;
    ClearUnloads();
    GUI_UnloadState(&state);
    TEST_Expect("the state unloads its render buffer", fbo != 0 && unloaded_fbo == fbo);
    ClearUnloads();
    GUI_UnloadState(&state);
    TEST_Expect("a second state unload frees nothing", unloaded_fbo == 0);

    UnloadTexture(outside);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
