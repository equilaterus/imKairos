// GUI_GridNextXn(n) and GUI_GridNextYn(n) take n cells: from the start of the
// first to the end of the last (also the middle ones), and the next cell
// starts after them. Drawn as in a window's layout: the rectangles cover
// exactly those cells.
#define IMPLEMENT_ALL
#include "gui.h"
#include "tests/input.h"

static GUI_State    gui_state;
static GUI_Temp     gui_temp;
static Rectangle    area        = { 40, 40, 600, 360 };
static Rectangle    shapes[8];

static bool Same(Rectangle a, Rectangle b)
{
    return a.x == b.x && a.y == b.y && a.width == b.width && a.height == b.height;
}

static Image Frame(void)
{
    BeginTextureMode(gui_state.buffer);
    ClearBackground(BLACK);
    GUI_BeginDraw(EGUI_Cursor_Default);
    GUI_ResetStyleDefaults();
        GUI_GridReset(area);
        // A row of six cells: 4, then 1, then 1
        GUI_GridForXY(100, 30, 0);
        shapes[0] = GUI_GridNextXn(4);
        shapes[1] = GUI_GridNextX();
        shapes[2] = GUI_GridNextX();
        // A row of three cells: 2, then 1
        GUI_GridForXY(200, 30, 0);
        shapes[3] = GUI_GridNextXn(2);
        shapes[4] = GUI_GridNextX();
        // A column: 3 rows, then 1
        GUI_GridForXY(0, 40, 0);
        shapes[5] = GUI_GridNextYn(3);
        shapes[6] = GUI_GridNextY();
        DrawRectangleRec(shapes[0], RED);
        DrawRectangleRec(shapes[5], BLUE);
    GUI_EndDraw();
    EndTextureMode();

    BeginDrawing();
        ClearBackground(BLACK);
    EndDrawing();
    TEST_EndFrame();
    Image image = LoadImageFromTexture(gui_state.buffer.texture);
    ImageFlipVertical(&image);
    return image;
}

static bool Is(Image image, float x, float y, Color color)
{
    Color c = GetImageColor(image, (int)x, (int)y);
    return c.r == color.r && c.g == color.g && c.b == color.b;
}

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: grid spans");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    Image image = Frame();
    TEST_Expect("NextXn(4): four cells", Same(shapes[0], (Rectangle){ 40, 40, 400, 30 }));
    TEST_Expect("the next cell after them", Same(shapes[1], (Rectangle){ 440, 40, 100, 30 }) &&
                                            Same(shapes[2], (Rectangle){ 540, 40, 100, 30 }));
    TEST_Expect("NextXn(2): two cells, as before", Same(shapes[3], (Rectangle){ 40, 70, 400, 30 }) &&
                                                   Same(shapes[4], (Rectangle){ 440, 70, 200, 30 }));
    TEST_Expect("NextYn(3): three rows", Same(shapes[5], (Rectangle){ 40, 100, 600, 120 }));
    TEST_Expect("the next row after them", Same(shapes[6], (Rectangle){ 40, 220, 600, 40 }));
    TEST_Expect("drawn over the middle cells", Is(image, 290, 55, RED) && Is(image, 435, 55, RED) && !Is(image, 445, 55, RED));
    TEST_Expect("drawn over the middle rows", Is(image, 300, 180, BLUE) && Is(image, 300, 215, BLUE) && !Is(image, 300, 225, BLUE));
    UnloadImage(image);

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
