// Saving custom layouts (07-I): GUI_SetDockLayoutCustom copies the layout's
// name and slot ids into the state, so the application's layout need not
// outlive it. GUI_SaveDockLayoutCustom and GUI_LoadDockLayoutCustom write and
// read a custom layout as an INI ([dock.custom], [dock.custom.slot.<n>]);
// GUI_SaveDockLayout includes it when it is the current layout, so
// `layout=custom` loads without the application's code. An invalid layout
// (as GUI_SetDockLayoutCustom rejects it, or with a value missing) is not
// applied: the current one stays.
#define IDE_SYNTAX_HL 0
#define IMPLEMENT_ALL 1
#define STB_TRUETYPE_IMPLEMENTATION
#include "3rd/stb_truetype.h"
#include "global.h"
#include "gui.h"
#include "tests/input.h"

#define WIN_A 1
#define WIN_B 2

static GUI_State    gui_state;
static GUI_Temp     gui_temp;
static Rectangle    limits  = { 0, 40, 800, 370 };

// The smoke demo's Editor layout (examples/smoke.c)
static const GUI_DockLayout EditorDockLayout = {
    .name       = "Editor",
    .columns    = 4,
    .rows       = 3,
    .slot_count = 3,
    .slots      = {
        { .id = "side",     .x = 0, .y = 0,     .x_end = 0, .y_end = 2 },
        { .id = "main",     .x = 1, .y = 0,     .x_end = 3, .y_end = 1 },
        { .id = "panel",    .x = 1, .y = 2,     .x_end = 3, .y_end = 2 },
    },
};

static void Contents(GUI_Window *window) { (void)window; }

static GUI_Window *Open(int id, Rectangle shape)
{
    GUI_WindowOpt opt   = GUI_MakeWindowOpt(id, Contents);
    opt.shape           = shape;
    return GUI_OpenWindowOpt(opt);
}

static void Frame(void)
{
    BeginTextureMode(gui_state.buffer);
    ClearBackground(BLACK);
    GUI_BeginDraw(EGUI_Cursor_Default);
    GUI_ResetStyleDefaults();
        GUI_UpdateAndDrawWindows(limits);
    GUI_EndDraw();
    EndTextureMode();
    BeginDrawing();
        ClearBackground(BLACK);
    EndDrawing();
    TEST_EndFrame();
}

// The current layout is `expected`: name, grid and every slot
static bool IsLayout(const GUI_DockLayout *expected)
{
    const GUI_DockLayout *layout = GUI_GetDockLayout(gui_state.dock_layout);
    if (gui_state.dock_layout != EGUI_DockLayout_Custom || strcmp(layout->name, expected->name) != 0 ||
        layout->columns != expected->columns || layout->rows != expected->rows ||
        layout->slot_count != expected->slot_count) return false;
    for (int slot = 0; slot < layout->slot_count; slot++) {
        const GUI_DockSlot *a = &layout->slots[slot], *b = &expected->slots[slot];
        if (strcmp(a->id, b->id) != 0 || a->x != b->x || a->y != b->y || a->x_end != b->x_end || a->y_end != b->y_end)
            return false;
    }
    return true;
}

// Parses `text` and loads it as a custom layout
static bool LoadCustom(const char *text)
{
    GUI_Ini ini;
    char error[256];
    GUI_IniInit(&ini);
    bool loaded = GUI_IniParse(&ini, text, error, sizeof(error)) && GUI_LoadDockLayoutCustom(&ini);
    GUI_IniFree(&ini);
    return loaded;
}

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_ERROR);
    InitWindow(800, 450, "GUI test: save custom dock layouts");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    GUI_Window *a = Open(WIN_A, (Rectangle){ 50, 60, 300, 200 });
    GUI_Window *b = Open(WIN_B, (Rectangle){ 400, 60, 300, 200 });
    Frame();

    // The names are copied: the application's layout can go away
    GUI_DockLayout temporary = EditorDockLayout;
    char name[16] = "Editor", side[16] = "side";
    temporary.name          = name;
    temporary.slots[0].id   = side;
    TEST_Expect("set", GUI_SetDockLayoutCustom(&temporary));
    strcpy(name, "gone");
    strcpy(side, "gone");
    TEST_Expect("the name and ids are copied", IsLayout(&EditorDockLayout));

    // Invalid slot ids are rejected
    GUI_DockLayout bad = EditorDockLayout;
    bad.slots[1].id = "two words";
    TEST_Expect("an id with a space: rejected", !GUI_SetDockLayoutCustom(&bad));
    bad.slots[1].id = NULL;
    TEST_Expect("no id: rejected", !GUI_SetDockLayoutCustom(&bad));
    bad.slots[1].id = "an_id_far_longer_than_thirty_one_chars";
    TEST_Expect("a long id: rejected", !GUI_SetDockLayoutCustom(&bad));
    TEST_Expect("rejected: the layout stays", IsLayout(&EditorDockLayout));

    // Round trip in a saved layout: layout=custom loads without the application
    GUI_DockWindow(WIN_A, 0);
    GUI_DockWindow(WIN_B, 2);
    Frame();
    GUI_Ini ini;
    GUI_IniInit(&ini);
    GUI_SaveDockLayout(&ini, limits);
    TEST_ExpectString("saved: the layout", GUI_IniGet(&ini, "dock", "layout"), "custom");
    TEST_ExpectString("saved: its name", GUI_IniGet(&ini, "dock.custom", "name"), "Editor");
    TEST_ExpectString("saved: a slot's id", GUI_IniGet(&ini, "dock.custom.slot.2", "id"), "panel");

    GUI_DockLayout other = { .name = "Other", .columns = 1, .rows = 1, .slot_count = 1,
                             .slots = { { .id = "only", .x = 0, .y = 0, .x_end = 0, .y_end = 0 } } };
    GUI_SetDockLayoutCustom(&other);
    GUI_SetDockLayout(EGUI_DockLayout_Free);
    Frame();
    TEST_Expect("scrambled", !a->docked && !b->docked);
    TEST_Expect("round trip: loaded", GUI_LoadDockLayout(&ini, limits));
    Frame();
    TEST_Expect("round trip: the Editor layout", IsLayout(&EditorDockLayout));
    TEST_Expect("round trip: the windows in their slots", a->docked && a->dock_slot == 0 && b->docked && b->dock_slot == 2);
    TEST_Expect("round trip: a window fills its slot", a->shape.width == GUI_GetDockSlotShape(0, limits).width);

    // Another layout saved over it: its sections go, fewer slots are kept
    GUI_SaveDockLayoutCustom(&ini, &other);
    TEST_Expect("fewer slots: the extra ones removed", !GUI_IniHasSection(&ini, "dock.custom.slot.1"));
    TEST_Expect("standalone: loaded", GUI_LoadDockLayoutCustom(&ini));
    TEST_Expect("standalone: the other layout", IsLayout(&other));
    GUI_IniFree(&ini);

    // Invalid layouts are not applied
    GUI_SetDockLayoutCustom(&EditorDockLayout);
    const char *invalid[] = {
        "[dock.custom]\nname=Cells out\ncolumns=2\nrows=1\nslots=1\n[dock.custom.slot.0]\nid=a\nx=0\ny=0\nx_end=2\ny_end=0\n",
        "[dock.custom]\nname=Empty range\ncolumns=2\nrows=1\nslots=1\n[dock.custom.slot.0]\nid=a\nx=1\ny=0\nx_end=0\ny_end=0\n",
        "[dock.custom]\nname=No id\ncolumns=1\nrows=1\nslots=1\n[dock.custom.slot.0]\nx=0\ny=0\nx_end=0\ny_end=0\n",
        "[dock.custom]\nname=Bad id\ncolumns=1\nrows=1\nslots=1\n[dock.custom.slot.0]\nid=a]b\nx=0\ny=0\nx_end=0\ny_end=0\n",
        "[dock.custom]\nname=No slot\ncolumns=1\nrows=1\nslots=1\n",
        "[dock.custom]\nname=Too many\ncolumns=5\nrows=1\nslots=5\n",
        "[dock.custom]\nname=No grid\nslots=0\n",
        "[dock.custom]\nname=Not numbers\ncolumns=two\nrows=1\nslots=0\n",
        "",
    };
    for (int i = 0; i < (int)(sizeof(invalid) / sizeof(invalid[0])); i++) {
        TEST_Expect(TextFormat("invalid %d: refused", i), !LoadCustom(invalid[i]));
        TEST_Expect(TextFormat("invalid %d: the layout stays", i), IsLayout(&EditorDockLayout));
    }

    // An invalid custom layout in a saved layout: the application's own stays
    GUI_Ini saved;
    char error[256];
    GUI_IniInit(&saved);
    GUI_IniParse(&saved, "[dock]\nlayout=custom\n[dock.custom]\nname=Bad\ncolumns=0\nrows=1\nslots=0\n[window.1]\ndocked=true\nslot=main\n",
        error, sizeof(error));
    TEST_Expect("invalid in a saved layout: loaded", GUI_LoadDockLayout(&saved, limits));
    TEST_Expect("invalid in a saved layout: the application's own", IsLayout(&EditorDockLayout));
    TEST_Expect("invalid in a saved layout: the window docks in it", a->docked && a->dock_slot == 1);
    GUI_IniFree(&saved);

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
