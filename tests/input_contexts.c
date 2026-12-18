// Two GUI contexts, each with a focused input, keep separate carets.
// A context that is not drawn in a frame keeps its focus, so both inputs
// can be focused at once (task 012).
#define IMPLEMENT_ALL
#include "gui.h"
#include "tests/input.h"

typedef struct {
    GUI_State   state;
    GUI_Temp    temp;
    char        text[32];
    Rectangle   shape;
} Context;

static GUI_Setup    gui_setup;
static Context      ctx_a = { .text = "abc",   .shape = {  40, 40, 200, 30 } };
static Context      ctx_b = { .text = "hello", .shape = { 420, 40, 200, 30 } };

static void DrawContext(Context *ctx)
{
    GUI_SetContext(&ctx->state, &gui_setup, &ctx->temp);
    BeginTextureMode(ctx->state.buffer);
    ClearBackground(BLANK);
    GUI_BeginDraw(EGUI_Cursor_Default);
        GUI_Input(GUI_MakeBox(ctx->shape), ctx->text, ctx->text, sizeof(ctx->text), EGUI_Input_Text);
    GUI_EndDraw();
    EndTextureMode();
}

// Draws one frame with only the given contexts (NULL to skip one).
static void Frame(Context *first, Context *second)
{
    if (first)  DrawContext(first);
    if (second) DrawContext(second);

    BeginDrawing();
        ClearBackground(BLACK);
        Context *all[] = { &ctx_a, &ctx_b };
        for (int i = 0; i < 2; i++) {
            DrawTextureRec(all[i]->state.buffer.texture,
                FlipYRec(GetSourceRec(all[i]->state.buffer.texture)),
                (Vector2){ 0, 0 }, WHITE);
        }
    EndDrawing();
    TEST_EndFrame();
}

static Vector2 RightEnd(Rectangle shape)
{
    return (Vector2){ shape.x + shape.width - 4, shape.y + shape.height / 2 };
}

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: input contexts");
    SetTargetFPS(60);

    gui_setup   = GUI_LoadSetupDefault();
    ctx_a.state = GUI_MakeStateDefault((Vector2){ 800, 450 });
    ctx_a.temp  = GUI_MakeTempDefault();
    ctx_b.state = GUI_MakeStateDefault((Vector2){ 800, 450 });
    ctx_b.temp  = GUI_MakeTempDefault();

    TEST_Click(RightEnd(ctx_b.shape));  Frame(&ctx_a, &ctx_b);  // B: caret after "hello"
    TEST_Click(RightEnd(ctx_a.shape));  Frame(&ctx_a, NULL);    // A: caret after "abc"
    TEST_Key(KEY_HOME);                 Frame(&ctx_a, NULL);    // A: caret at start

    TEST_Type("Y");                     Frame(NULL, &ctx_b);
    TEST_ExpectString("B types at its own caret", ctx_b.text, "helloY");

    TEST_Type("Z");                     Frame(&ctx_a, NULL);
    TEST_ExpectString("A types at its own caret", ctx_a.text, "Zabc");

    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
