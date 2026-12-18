#pragma once
#ifndef IDE_SYNTAX_HL
 #include "__core.h"
 #include "_grid.h"
 #include "_setup.h"
 #include "_overlay.h"
 #include "_font.h"
 #include "_text.h"
 #include "_highlight.h"
#endif

// > SUBMODULE: CONTROLS
// > INDEX
// > BASE MACROS
//   - GUI_BASE_CONTROL_ACTIVATED
//   - GUI_BASE_CONTROL_FOCUSED

// > DRAW PRIMITIVES
void        GUI_DrawShadow(Rectangle shape);
void        GUI_DrawBorders(Rectangle shape, Color dark, Color light, float border, bool remove_corner);
Vector2     GUI_MeasureText(const char* text, EGUI_Font font, float scale);
void        GUI_DrawAdjustedTextEx(const char* text, Vector2 position, Color tint, float scale, EGUI_Font font);
Vector2     GUI_MeasureAdjustedText(const char* text, EGUI_Font font);
float       GUI_TextLineHeight(EGUI_Font font);
float       GUI_TextCenterY(Rectangle shape, EGUI_Font font);
float       GUI_LineControlHeight(EGUI_Font font);
// > CURSOR
void        GUI_DrawCursorFor(EGUI_Cursor cursor);
void        GUI_DrawCursor(void);
void        GUI_DrawCursorTrail(void);
// > ICONS
float       GUI_DrawIcon(Rectangle shape, Texture2D* texture2d, Color tint);
float       GUI_Icon(Texture2D* texture2d, GUI_Pin pin, Color tint);
bool        GUI_IconButton(Texture2D* texture2d, GUI_Pin pin, Color tint);
// > IMAGES
void        GUI_Face(GUI_Pin pin);
void        GUI_DrawFaceEyes(Rectangle shape, float texture_scale);
void        GUI_Image(Texture2D texture, Rectangle shape);
// > BUTTON
void GUI_DrawButton(GUI_Box box, const char *text, Texture2D *icon, EGUI_ControlStatus status);
bool GUI_Button(GUI_Box box, const char* text, Texture2D* icon);
// A small square button drawn with shapes, neither icon nor text nor border:
// box.opt.colors' color with a mark on it
typedef enum {
    EGUI_MiniButton_Close,  // An X
    EGUI_MiniButton_Down,   // A down arrow
} EGUI_MiniButton;
bool GUI_MiniButton(GUI_Box box, EGUI_MiniButton kind);
bool GUI_ButtonMenu(GUI_Box box, const void* owner_id, const char* text, Texture2D* icon, void (*draw_function)(void));
bool GUI_ButtonMenuContents(int x, int x_end, int start_row, EGUI_ThemeColor colors, GUI_MenuItems *items, Rectangle *final_shape);
// > SCROLLBAR
void GUI_DrawScrollbar(Rectangle track, float offset, float content, float visible, bool vertical, GUI_ThemeColors colors, float border);
bool GUI_ScrollbarDrag(const void *scroll, Rectangle track, float *offset, float content, float visible, bool vertical, bool can_press);
// > TEXT
void GUI_DrawText(GUI_Box box, const char* text);
void GUI_Text(GUI_Box box, const char* text);
// > INPUTS
void GUI_DrawInput(GUI_Box box, char* buffer, int blink_cursor, EGUI_ControlStatus status, bool blink, EGUI_Lang lang);
float GUI_InputCaretX(const char *buffer, int offset, EGUI_Font font);
float GUI_InputCaretY(const char *buffer, int offset, EGUI_Font font);
float GUI_InputScrollX(Rectangle shape, const char *buffer, int caret, float scroll_x, float margin, float target, EGUI_Font font);
float GUI_InputScrollY(Rectangle shape, const char *buffer, int caret, float scroll_y, bool show_caret, EGUI_Font font);
float GUI_InputScrollbarW(Rectangle shape, const char *buffer, EGUI_Font font);
int  GUI_InputHitTest(const char *buffer, float x, EGUI_Font font);
int  GUI_InputLineAt(const char *buffer, int line, EGUI_Font font);
int  GUI_InputHitTestMouse(Rectangle shape, const char *buffer, float scroll_x, float scroll_y, EGUI_Font font);
bool GUI_InputAccepts(EGUI_InputType type, int codepoint, bool has_dot);
void GUI_Input(GUI_Box box, void *owner, char *buffer, int buffer_size, EGUI_InputType type);
// A multiline input of code: its text highlighted as `lang`, line by line
// (_highlight.h). `type` is EGUI_Input_Multi, or EGUI_Input_Wrap to wrap
// its lines by its width.
void GUI_Editor(GUI_Box box, void *owner, char *buffer, int buffer_size, EGUI_InputType type, EGUI_Lang lang);
void GUI_Float(GUI_Box box, float *value, float min, float max);
// > CHECK
void GUI_DrawCheck(GUI_Box box, bool value, const char *on_txt, const char *off_txt, EGUI_ControlStatus status);
void GUI_Check(GUI_Box box, bool *value, const char *on_txt, const char *off_txt);


// > IMPLEMENTATION
#ifdef IMPLEMENT_ALL

// > BASE MACROS
#define GUI_MACRO_IS_CURSOR_ACTIVE

#define GUI_BASE_CONTROL_ACTIVATED(shape, kind, label, opt) \
    /* > GUI_BASE_CONTROL_ACTIVATED                                         */\
    /*   is_activable       : if there is no resize or moving action        */\
    /*   is_cursor_over    : cursor currently within control bounds         */\
    /*   is_cursor_active  : user pressed mouse or enter key this frame     */\
    /*   is_active          : control activated                             */\
    /* Conditions */ \
    bool is_activable       = GUI_CTX.temp->window_current_action == EGUI_WindowAction_None;    \
    bool is_cursor_over     = is_activable && GUI_CheckCollisionCursorControlWin(shape);        \
    bool is_cursor_active   = is_activable && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);          \
    \
    /* Activation */                                            \
    bool is_active = is_cursor_over && is_cursor_active;        \
    /* Update cursor_over_gui */                                \
    if (is_cursor_over) GUI_CTX.temp->cursor_over_gui = true;   \
    /* Feedback inspector: the element under the cursor */      \
    if (is_cursor_over) GUI_InspectCursorOver(shape, kind, label, opt); \

#define GUI_BASE_CONTROL_FOCUSED(value, shape, kind, label, opt) \
    /* > GUI_BASE_CONTROL_ACTIVATED                                         */\
    /*   is_activable       : if there is no resize or moving action        */\
    /*   is_cursor_over    : cursor currently within control bounds         */\
    /*   is_cursor_active  : user pressed mouse or enter key this frame     */\
    /*   just_focused       : control gained focus on this frame            */\
    /*   is_focused         : control retains focus state                   */\
    /* Conditions */ \
    bool is_activable       = GUI_CTX.temp->window_current_action == EGUI_WindowAction_None;    \
    bool is_cursor_over     = is_activable && GUI_CheckCollisionCursorControlWin(shape);        \
    bool is_cursor_active   = is_activable && (IsMouseButtonPressed(MOUSE_BUTTON_LEFT));        \
    \
    /* Gains focus */                                           \
    bool just_focused = is_cursor_over && is_cursor_active;     \
    if (just_focused) GUI_CTX.temp->control_focus_ptr = value;  \
    \
    /* Focused control */                                       \
    bool is_focused = GUI_CTX.temp->control_focus_ptr == value; \
    if (is_focused) GUI_CTX.temp->control_focus_drawn = true;   \
    /* Update cursor_over_gui */                                \
    if (is_cursor_over) GUI_CTX.temp->cursor_over_gui = true;   \
    /* Feedback inspector: the element under the cursor */      \
    if (is_cursor_over) GUI_InspectCursorOver(shape, kind, label, opt); \

// < END BASE MACROS


// > DRAW PRIMITIVES
void GUI_DrawShadow(Rectangle shape)
{
    if (!GUI_CTX.setup->theme.shadows) return;
    Rectangle shadow = shape;
    // TODO@dc: improve
    shadow.x -= 2.0f;
    shadow.y += 2.0f;
    DrawRectangleRec(shadow, ColorAlpha(BLACK, 0.35f));
}

void GUI_DrawBorders(Rectangle shape, Color dark, Color light, float border, bool remove_corner)
{
    if (!remove_corner) {
        // Top
        DrawRectangleRec((Rectangle){ shape.x, shape.y, shape.width, border }, dark);
        // Left
        DrawRectangleRec((Rectangle){ shape.x, shape.y, border, shape.height }, dark);
        // Bottom
        DrawRectangleRec((Rectangle){ shape.x, shape.y + shape.height - border, shape.width, border }, light);
        // Right
        DrawRectangleRec((Rectangle){ shape.x + shape.width - border, shape.y, border, shape.height }, light);
    } else {
        // Top (with corner gaps)
        DrawRectangleRec((Rectangle){ shape.x + border, shape.y, shape.width - 2 * border, border }, dark);

        // Left (start after top gap)
        DrawRectangleRec((Rectangle){ shape.x, shape.y + border, border, shape.height - border }, dark);

        // Right (start after top gap)
        DrawRectangleRec((Rectangle){ shape.x + shape.width - border, shape.y + border, border, shape.height - border }, light);

        // Bottom (full width)
        DrawRectangleRec((Rectangle){ shape.x, shape.y + shape.height - border, shape.width, border }, light);
    }
}

// Scale a font draws with at the GUI `scale`: a pixel font keeps whole
// multiples of its size, so the point filter keeps its pixels square
static float GUI_FontDrawScale(const GUI_FontSetup *setup, float scale)
{
    float result = setup->scale * scale;
    if (setup->pixel_font) {
        result = fmaxf(1.0f, SnapFloat(result));
    }
    return result;
}

void GUI_DrawAdjustedTextEx(const char* text, Vector2 position, Color tint, float scale, EGUI_Font font)
{
    GUI_State *state        = GUI_CTX.state;
    GUI_FontSetup *setup    = GUI_GetFontSetup(font);
    Font font_asset         = GUI_GetFontAsset(font);
    float font_scaled       = (float)font_asset.baseSize * GUI_FontDrawScale(setup, scale);
    Vector2 delta_scaled    = Vector2Scale(setup->delta, state->scale);
    Vector2 position_final  = Vector2Add(position, delta_scaled);
    position_final.x        = SnapFloat(position_final.x);
    position_final.y        = SnapFloat(position_final.y);

    if (setup->atlas.ready) {
        GUI_DrawFontAtlasText(&setup->atlas, text, position_final, tint, GUI_FontDrawScale(setup, scale), setup->spacing);
        return;
    }

    DrawTextEx(font_asset, text, position_final, font_scaled, setup->spacing, tint);
}

Vector2 GUI_MeasureText(const char* text, EGUI_Font font, float scale)
{
    GUI_FontSetup* setup    = GUI_GetFontSetup(font);

    if (setup->atlas.ready) {
        return GUI_MeasureFontAtlasText(&setup->atlas, text, GUI_FontDrawScale(setup, scale), setup->spacing);
    }

    Font font_asset         = GUI_GetFontAsset(font);
    float font_scaled       = (float)font_asset.baseSize * GUI_FontDrawScale(setup, scale);
    return MeasureTextEx(font_asset, text, font_scaled, setup->spacing);
}

// Height of one line of text of `font`, scaled
float GUI_TextLineHeight(EGUI_Font font)
{
    return GUI_MeasureText("A", font, GUI_CTX.state->scale).y;
}

// Height of a control holding one line of text: the line, the border and a
// margin of 5 on each side (tabs)
float GUI_LineControlHeight(EGUI_Font font)
{
    return SnapFloat(GUI_TextLineHeight(font) + 2 * (GUI_GetFontSetup(font)->border + 5) * GUI_CTX.state->scale);
}

// Top and bottom of the ink of a capital letter, from where a line is drawn
// (the cell of a line also holds room for descenders under the baseline)
static Vector2 GUI_TextCapInk(EGUI_Font font)
{
    GUI_FontSetup *setup    = GUI_GetFontSetup(font);
    float scale             = GUI_FontDrawScale(setup, GUI_CTX.state->scale);

    if (setup->atlas.ready) {
        GUI_FontGlyph glyph = setup->atlas.glyphs['H'];
        return (Vector2){ (setup->atlas.ascent + glyph.bearing_y) * scale, (setup->atlas.ascent + glyph.bearing_y2) * scale };
    }

    // The glyph's image can hold empty rows (raylib's font): its inked ones
    Font font_asset         = GUI_GetFontAsset(font);
    int index               = GetGlyphIndex(font_asset, 'H');
    Image image             = font_asset.glyphs[index].image;
    int first               = -1, last = -1;
    for (int y = 0; y < image.height; y++) {
        for (int x = 0; x < image.width; x++) {
            Color c = GetImageColor(image, x, y);
            if (c.a > 127 && c.r > 127) { if (first < 0) first = y; last = y; break; }
        }
    }
    if (first < 0) { first = 0; last = image.height - 1; }
    float top               = (font_asset.glyphs[index].offsetY + first) * scale;
    return (Vector2){ top, top + (last - first + 1) * scale };
}

// Y to pass to GUI_DrawAdjustedTextEx so one line is centered in `shape`:
// the capitals, from their top to the baseline (the font's delta stays as the
// horizontal margin)
float GUI_TextCenterY(Rectangle shape, EGUI_Font font)
{
    float delta_y   = GUI_GetFontSetup(font)->delta.y * GUI_CTX.state->scale;
    Vector2 ink     = GUI_TextCapInk(font);
    return SnapFloat(shape.y + (shape.height - (ink.y - ink.x)) / 2 - ink.x - delta_y);
}

Vector2 GUI_MeasureAdjustedText(const char* text, EGUI_Font font)
{
    // Extract data
    GUI_State *state        = GUI_CTX.state;
    GUI_FontSetup* setup    = &GUI_GetSetup()->fonts[font];
    Vector2 text_measure    = GUI_MeasureText(text, font, state->scale);

    // Results (or statements)
    Vector2 result = {
        text_measure.x + setup->blink_delta.x * state->scale * setup->scale,
        text_measure.y + setup->blink_delta.y * state->scale * setup->scale
    };

    // Adjust
    Vector2 delta_scaled = Vector2Scale(setup->delta, state->scale);
    return Vector2Add(result, delta_scaled);
}
// < END DRAW PRIMITIVES

// > CURSOR
void GUI_DrawCursorFor(EGUI_Cursor cursor)
{
    GUI_CursorSetup* setup      = &GUI_CTX.setup->cursors[cursor];
    Vector2 mouse_current       = GUI_CTX.temp->cursor_current;
    Texture texture             = setup->texture;
    Vector2 delta_normalized    = setup->delta_normalized;
    float scale                 = setup->scale * GUI_CTX.state->scale;
    if (scale == 0) {
        return;
    }

    Vector2 mouse_shape = (Vector2) {
        mouse_current.x - ((float)texture.width * delta_normalized.x * scale),
        mouse_current.y - ((float)texture.height * delta_normalized.y * scale)
    };
    DrawTextureEx(texture, mouse_shape, 0, scale, ColorAlpha(WHITE, setup->alpha));
}

void GUI_DrawCursor(void)
{
    EGUI_Cursor cursor              = GUI_CTX.temp->cursor;
    GUI_CursorSetup* cursor_setup   = &GUI_CTX.setup->cursors[cursor];
    if (cursor_setup->additional_cursor != EGUI_Cursor_None) {
        GUI_DrawCursorFor(cursor_setup->additional_cursor);
    }
    GUI_DrawCursorFor(cursor);
}

// raylib [shapes] example - Draw a mouse trail (position history)
void GUI_DrawCursorTrail(void)
{
    GUI_CursorSetup *setup          = GUI_GetCursorSetup();
    Vector2 mouse                   = GUI_CTX.temp->cursor_current;
    float scale                     = setup->scale * GUI_CTX.state->scale;
    Vector2 delta_normalized        = setup->trail_delta_normalized;
    Vector2 delta                   = (Vector2) {
        .x = delta_normalized.x * (float)setup->texture.width * scale,
        .y = delta_normalized.y * (float)setup->texture.height * scale
    };

    // Shift all existing positions backward by one slot in the array
    // The last element (the oldest position) is dropped
    Vector2 *trail = GUI_CTX.temp->cursor_trail;
    for (int i = GUI_MAX_TRAIL - 1; i > 0; i--) {
        trail[i] = trail[i - 1];
    }
    trail[0] = Vector2Add(mouse, delta);

    for (int i = 0; i < GUI_MAX_TRAIL; i++) {
        // Ensure we skip drawing if the array hasn't been fully filled on startup
        if ((trail[i].x != 0.0f) || (trail[i].y != 0.0f))
        {
            #define TRAIL_ALPHA_MIN 0.001f
            #define TRAIL_ALPHA_MAX 0.05f
            float current_ratio = (float)(GUI_MAX_TRAIL - i) / GUI_MAX_TRAIL;
            float trail_alpha   = current_ratio * (TRAIL_ALPHA_MAX - TRAIL_ALPHA_MIN) + TRAIL_ALPHA_MIN;
            Color trail_color   = Fade(BLACK, trail_alpha);
            float trail_radius  = current_ratio * scale;

            DrawCircleV(Vector2AddValue(trail[i], -trail_radius), trail_radius, trail_color);
        }
    }
}
// < END CURSOR

// > ICONS
// Returns used texture_scale to draw the texture in the available height
float GUI_DrawIcon(Rectangle shape, Texture2D* texture2d, Color tint)
{
    GUI_Setup *setup    = GUI_CTX.setup;
    float texture_scale = shape.height / (float)texture2d->height;
    Vector2 position    = Vector2Add((Vector2) { shape.x, shape.y }, setup->icons.icon_delta);

    GUI_BeginControlScissor();
        DrawTextureEx(*texture2d, position, 0, texture_scale, tint);
    EndScissorMode();
    return texture_scale;
}

float GUI_Icon(Texture2D* texture2d, GUI_Pin pin, Color tint)
{
    Assert(pin.height > 0);
    if (texture2d == NULL) return 0;
    Rectangle shape = RectFromVector2(pin.position, pin.height, pin.height);
    return GUI_DrawIcon(shape, texture2d, tint);
}

bool GUI_IconButton(Texture2D* texture2d, GUI_Pin pin, Color tint)
{
    Rectangle shape = RectFromVector2(pin.position, pin.height, pin.height);
    GUI_BASE_CONTROL_ACTIVATED(shape, "Icon button", NULL, GUI_CTX.temp->opt);

    GUI_Theme *theme    = &GUI_CTX.setup->theme;
    float color_change  = theme->color_change;

    if (is_cursor_over)
        GUI_Icon(texture2d, pin, WHITE);
    else
        GUI_Icon(texture2d, pin, ColorBrightness(tint, -color_change));
    return is_active;
}
// < END ICONS

// > IMAGES
void GUI_Face(GUI_Pin pin)
{
    Vector2 position = pin.position;
    float height = pin.height;
    Rectangle shape = { position.x, position.y, height, height };

    position.x = shape.x;
    position.y = shape.y;
    Assert(height > 0);

    GUI_Icons *icons = GUI_GetIcons();
    Vector2 mouse = GUI_CTX.temp->cursor_current;

    // Center of the face
    Vector2 center = (Vector2){ position.x + height / 2.0f, position.y + height / 2.0f };

    // --- Distance-based color ---
    float dx = mouse.x - center.x;
    float dy = mouse.y - center.y;
    float dist = sqrtf(dx * dx + dy * dy);

    float max_dist = height * 4;

    // Clamp and normalizing
    float t = 1.0f - fminf(dist / max_dist, 1.0f);

    // Interpolation white - red
    Color color = (Color){
        255,
        (unsigned char)(255 * (1.0f - t)),
        (unsigned char)(255 * (1.0f - t)),
        255
    };
    float texture_scale = GUI_DrawIcon(shape, &icons->Face, color);
    Assert(texture_scale > 0);
    GUI_DrawFaceEyes(shape, texture_scale);
}

// The face's pupils, looking at the mouse: a pixel in each eye, moved to the
// quadrant of the mouse. `shape` is the face icon's, as in GUI_Face.
void GUI_DrawFaceEyes(Rectangle shape, float texture_scale)
{
    Vector2 mouse   = GUI_CTX.temp->cursor_current;
    Vector2 center  = { shape.x + shape.width / 2.0f, shape.y + shape.height / 2.0f };

    // Determine quadrant relative to center
    int px = 0, py = 0;
    if (mouse.x >= center.x) px = 1; // right
    if (mouse.y >= center.y) py = 1; // bottom

    // Position of pixel (2x2 area)
    // float pixel_size = 2.0f * texture_scale;
    Vector2 pixel_pos = (Vector2){
        shape.x + (float)px * texture_scale,
        shape.y + (float)py * texture_scale
    };

    DrawRectangleV(Vector2Add((Vector2){ 4 * texture_scale, 6 * texture_scale }, pixel_pos), (Vector2){ texture_scale, texture_scale }, WHITE);
    DrawRectangleV(Vector2Add((Vector2){ 10 * texture_scale, 6 * texture_scale }, pixel_pos), (Vector2){ texture_scale, texture_scale }, WHITE);
}

void GUI_Image(Texture2D texture, Rectangle shape)
{


    if (texture.id == 0) return;

    float tex_ratio = (float)texture.width / (float)texture.height;
    float dst_ratio = shape.width / shape.height;

    Rectangle src = { 0, 0, (float)texture.width, (float)texture.height };
    Rectangle dst = { 0 };

    if (dst_ratio > tex_ratio) {
        // limit height
        dst.height = shape.height;
        dst.width  = shape.height * tex_ratio;
        dst.x = shape.x + (shape.width - dst.width) * 0.5f;
        dst.y = shape.y;
    } else {
        // limit width
        dst.width  = shape.width;
        dst.height = shape.width / tex_ratio;
        dst.x = shape.x;
        dst.y = shape.y + (shape.height - dst.height) * 0.5f;
    }

    GUI_BeginControlScissor();
        DrawTexturePro(texture, src, dst, (Vector2){0,0}, 0.0f, WHITE);
    EndScissorMode();
}
// < END IMAGES

// > BUTTON
bool GUI_MiniButton(GUI_Box box, EGUI_MiniButton kind)
{
    Rectangle shape = box.shape;
    GUI_BASE_CONTROL_ACTIVATED(shape, "Mini button", kind == EGUI_MiniButton_Close ? "X" : "Down", box.opt);
    GUI_ThemeColors colors  = GUI_GetThemeColors(box.opt.colors);
    float border            = SnapFloat(GUI_GetFontSetup(box.opt.font)->border * GUI_CTX.state->scale);
    Color fill              = is_cursor_over ? ColorBrightness(colors.bg_color_0, GUI_CTX.setup->theme.color_change * 2) : colors.bg_color_0;
    Rectangle in            = AddRect(shape, border * 2, border * 2, -border * 4, -border * 4);
    GUI_BeginControlScissor();
        DrawRectangleRec(shape, fill);
        if (kind == EGUI_MiniButton_Close) {
            DrawLineEx((Vector2){ in.x, in.y }, (Vector2){ in.x + in.width, in.y + in.height }, border, colors.tx_color_0);
            DrawLineEx((Vector2){ in.x + in.width, in.y }, (Vector2){ in.x, in.y + in.height }, border, colors.tx_color_0);
        } else {    // Counter-clockwise, as raylib draws triangles
            DrawTriangle((Vector2){ in.x + in.width / 2, in.y + in.height * 0.85f },
                         (Vector2){ in.x + in.width + border, in.y + in.height * 0.15f },
                         (Vector2){ in.x - border, in.y + in.height * 0.15f }, colors.tx_color_0);
        }
    EndScissorMode();
    return is_active;
}

void GUI_DrawButton(
    GUI_Box box, const char *text, Texture2D *icon,
    EGUI_ControlStatus status)
{
    Rectangle shape                 = box.shape;
    GUI_State *state                = GUI_CTX.state;
    GUI_FontSetup *font_setup       = GUI_GetFontSetup(box.opt.font);
    GUI_Theme *theme                = &GUI_CTX.setup->theme;
    GUI_ThemeColors theme_colors    = GUI_GetThemeColors(box.opt.colors);

    float border        = font_setup->border;
    float scale         = state->scale;
    float color_change  = theme->color_change;
    float bg_alpha      = theme->bg_alpha;
    float icon_w        = icon != NULL ? GUI_GetIconWidthForShape(shape, border) : 0;

    Color bg_color =    status == EGUI_ControlStatus_Focused  ? theme_colors.bg_color_3 :
                        status == EGUI_ControlStatus_Collide  ? ColorBrightness(theme_colors.bg_color_2, color_change) :
                                                                theme_colors.bg_color_2;
    Color b_color_a =   status == EGUI_ControlStatus_Focused  ? theme_colors.bg_color_3:
                                                                theme_colors.bg_color_0;
    Color b_color_b =   theme_colors.bg_color_2;
    GUI_BeginControlScissor();
        DrawRectangleRec(shape,  ColorAlpha(bg_color, bg_alpha));
        GUI_DrawBorders(shape, b_color_a, b_color_b, border * scale, false);
    EndScissorMode();

    GUI_BeginInnerControlScissor(shape, border, scale);
        GUI_DrawAdjustedTextEx(text,
            (Vector2){ shape.x + icon_w + (border) * scale, GUI_TextCenterY(shape, box.opt.font) },
            theme_colors.tx_color_0, scale, box.opt.font);

    if (icon_w > 0) {
        GUI_Icon(icon, GUI_MakePin((Vector2) { shape.x + font_setup->border * state->scale, shape.y + font_setup->border * state->scale }, icon_w), WHITE);
    }
    EndScissorMode();
}

bool GUI_Button(
    GUI_Box box, const char* text, Texture2D* icon)
{
    Rectangle shape = box.shape;
    GUI_BASE_CONTROL_ACTIVATED(shape, "Button", text, box.opt);

    EGUI_ControlStatus status   = EGUI_ControlStatus_Default;
    bool cursor_active          = is_cursor_over && IsMouseButtonDown(MOUSE_LEFT_BUTTON);

    if (is_cursor_over)  status = EGUI_ControlStatus_Collide;
    if (cursor_active)   status = EGUI_ControlStatus_Focused;
    GUI_DrawButton(box, text, icon, status);
    // TODO@dc: improve colors DrawDebugRect(shape, ColorAlpha(is_cursor_over? RED : BLUE, 0.2));
    return is_active;
}

bool GUI_ButtonMenu(
    GUI_Box box, const void* owner_id, const char* text, Texture2D* icon,
    void (*draw_function)(void))
{
    bool scrolled           = GetMouseWheelMove() != 0;
    bool is_open            = GUI_OverlayOpenedBy(owner_id);
    bool just_interacted    = GUI_Button(box, text, icon);
    if (just_interacted) {
        if (is_open == false) {
            GUI_OverlayOpenFor(EGUI_Overlay_ButtonMenu, owner_id);
        } else {
            GUI_OverlayClose(EGUI_Overlay_ButtonMenu);
        }
    }

    // Update condition
    is_open = GUI_OverlayOpenedBy(owner_id);

    // Update
    if (is_open) {
        if (scrolled) {
            // The wheel closes it, at the end of the frame: until then the
            // list still covers the controls and windows under it, so the
            // wheel does not scroll them too. It is not drawn any more.
            GUI_CTX.temp->overlays[EGUI_Overlay_ButtonMenu].closing = true;
        } else {
            // Set overlay call
            GUI_OverlaySetDrawCall(EGUI_Overlay_ButtonMenu, just_interacted, box.opt.colors, draw_function);
            GUI_OverlaySetOwnerShape(EGUI_Overlay_ButtonMenu, box.shape);
        }
    }

    // Update condition
    is_open = GUI_OverlayOpenedBy(owner_id);
    return is_open;
}

bool GUI_ButtonMenuContents(int x, int x_end, int start_row, EGUI_ThemeColor colors, GUI_MenuItems *items, Rectangle *final_shape)
{
    Assert(items != NULL);
    Assert(items->count > 0);
    Assert(items->selected_value != NULL);
    Assert(final_shape != NULL);

    int visible_rows = items->count - 1;
    if (visible_rows <= 0) {
        *final_shape = (Rectangle){ 0 };
        return false;
    }

    int selected_index = 0;
    for (int i = 0; i < items->count; i++) {
        if (items->elements[i].value == *items->selected_value) {
            selected_index = i;
            break;
        }
    }

    bool changed        = false;
    int final_row       = start_row + visible_rows - 1;
    *final_shape        = GUI_GridBetween(x, start_row, x_end, final_row);
    // Kept on the screen: above or beside its owner when it overflows
    Vector2 offset      = GUI_OverlayFitOffset(*final_shape);
    final_shape->x     += offset.x;
    final_shape->y     += offset.y;
    GUI_DrawShadow(*final_shape);
    if (GUI_OverlayWasJustEnabled() == false) {
        int draw_row = start_row;
        for (int item_index = 0; item_index < items->count; item_index++) {
            if (item_index == selected_index) continue;

            const GUI_MenuItem *item = &items->elements[item_index];
            Rectangle item_shape = GUI_GridBetween(x, draw_row, x_end, draw_row);
            item_shape.x += offset.x;
            item_shape.y += offset.y;
            if (GUI_Button(GUI_MakeBoxColor(item_shape, colors), item->label, GUI_GetIconTexture(item->icon))) {
                changed = *items->selected_value != item->value;
                *items->selected_value = item->value;
            }
            draw_row++;
        }
    }
    return changed;
}
// < END BUTTON

// > TEXT
void GUI_DrawText(
    GUI_Box box, const char* text)
{
    EGUI_Font font                  = box.opt.font;
    Rectangle shape                 = box.shape;
    GUI_State *state                = GUI_CTX.state;
    GUI_FontSetup *font_setup       = GUI_GetFontSetup(font);
    GUI_ThemeColors theme_colors    = GUI_GetThemeColors(box.opt.colors);

    float border    = font_setup->border;
    float scale     = state->scale;

    GUI_BeginControlScissor();
        GUI_DrawAdjustedTextEx(text,
            (Vector2){ shape.x + (border) * scale, shape.y + (border) * scale},
            theme_colors.tx_color_0, scale, font);
    EndScissorMode();
}

void GUI_Text(GUI_Box box, const char* text)
{
    GUI_InspectIfCursorOver(box.shape, "Text", text, box.opt);
    GUI_DrawText(box, text);
}
// < END TEXT

// > SCROLLBAR
// One scrollbar for windows, multiline inputs and GUI_FileEditor: `track`
// is its whole length, `offset` the scroll of `content` of which `visible`
// is shown. The thumb, in the text color, is at least four borders long.
void GUI_DrawScrollbar(Rectangle track, float offset, float content, float visible, bool vertical, GUI_ThemeColors colors, float border)
{
    DrawRectangleRec(track, colors.bg_color_2);
    if (content <= visible || content <= 0) return;
    float length    = vertical ? track.height : track.width;
    float thumb     = fmaxf(length * visible / content, border * 4);
    float position  = (length - thumb) * offset / (content - visible);
    Rectangle shape = vertical ? (Rectangle){ track.x + border, track.y + position, track.width - border * 2, thumb }
                               : (Rectangle){ track.x + position, track.y + border, thumb, track.height - border * 2 };
    DrawRectangleRec(shape, ColorAlpha(colors.tx_color_0, 0.6f));
}

// Dragging the scrollbar of `scroll` (its owner): a press on `track` (when
// `can_press`: nothing over it takes the mouse) starts it; while the button
// is held the thumb's middle follows the mouse, setting `offset` (the caller
// clamps it). True while it drags.
bool GUI_ScrollbarDrag(const void *scroll, Rectangle track, float *offset, float content, float visible, bool vertical, bool can_press)
{
    GUI_Temp *temp  = GUI_CTX.temp;
    Vector2  mouse  = temp->cursor_current;
    if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT) && temp->scrollbar_drag == scroll) temp->scrollbar_drag = NULL;
    if (can_press && content > visible && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(mouse, track))
        temp->scrollbar_drag = scroll;
    if (temp->scrollbar_drag != scroll) return false;
    *offset = vertical ? (mouse.y - track.y) / track.height * content - visible / 2
                       : (mouse.x - track.x) / track.width * content - visible / 2;
    return true;
}
// < END SCROLLBAR

// > INPUTS
// The rows of a multiline input are its lines; with a wrap width
// (GUI_Temp.current_input_wrap_w, set by GUI_Input for EGUI_Input_Wrap) a
// line is cut after its last space that fits (spaces may hang past the
// width), or after its last character that fits when a word does not; a row
// keeps at least one character. A byte where a row is cut starts the next row.
// Drawing, hit testing and the caret moves use the same rows.

// X of byte `offset` in the row that starts at `row_start`, relative to the
// inner left edge of the input
static float GUI_InputRowX(const char *buffer, int row_start, int offset, EGUI_Font font)
{
    return GUI_GetFontSetup(font)->blink_delta.x * GUI_CTX.state->scale
        + GUI_MeasureAdjustedText(TextSubtext(buffer, row_start, offset - row_start), font).x;
}

// Start of the row after the one that starts at `start`, or -1 if it is the last
static int GUI_InputRowNext(const char *buffer, int start, EGUI_Font font)
{
    float wrap_w    = GUI_CTX.temp->current_input_wrap_w;
    int   size      = StringSize(buffer);
    int   cut       = -1;       // After the last space
    int   i         = start;
    while (i < size && buffer[i] != '\n') {
        int next = GUI_Utf8Next(buffer, size, i);
        if (wrap_w > 0 && i > start && buffer[i] != ' ' && GUI_InputRowX(buffer, start, next, font) > wrap_w)
            return cut > start ? cut : i;
        if (buffer[i] == ' ') cut = next;
        i = next;
    }
    return i < size ? i + 1 : -1;
}

// The last caret of the row that starts at `start`: before its newline, the
// end of the text, or before the character a wrapped row is cut after
static int GUI_InputRowEnd(const char *buffer, int start, EGUI_Font font)
{
    int size = StringSize(buffer);
    int next = GUI_InputRowNext(buffer, start, font);
    return next < 0 ? size : buffer[next - 1] == '\n' ? next - 1 : GUI_Utf8Prev(buffer, size, next);
}

// Row of byte `offset` (0 is the first); where it starts in `row_start`
static int GUI_InputRowOf(const char *buffer, int offset, int *row_start, EGUI_Font font)
{
    int row = 0, start = 0;
    for (int next = GUI_InputRowNext(buffer, 0, font); next >= 0 && next <= offset; next = GUI_InputRowNext(buffer, start, font)) {
        start = next;
        row++;
    }
    if (row_start != NULL) *row_start = start;
    return row;
}

// X of the caret at byte `offset`, relative to the inner left edge of the
// input (shape.x + border * scale). Drawing and hit testing both use it.
// It is measured from the start of the caret's row.
float GUI_InputCaretX(const char *buffer, int offset, EGUI_Font font)
{
    int row_start = offset;
    if (GUI_CTX.temp->current_input_wrap_w > 0) GUI_InputRowOf(buffer, offset, &row_start, font);
    else while (row_start > 0 && buffer[row_start - 1] != '\n') row_start--;
    return GUI_InputRowX(buffer, row_start, offset, font);
}

// Y of the caret at byte `offset`, relative to its first row: one line
// height (as the text is drawn) per row before it.
float GUI_InputCaretY(const char *buffer, int offset, EGUI_Font font)
{
    float scale  = GUI_CTX.state->scale;
    float line_h = GUI_MeasureText("a\na", font, scale).y - GUI_MeasureText("a", font, scale).y;
    return GUI_InputRowOf(buffer, offset, NULL, font) * line_h;
}

// Horizontal scroll of a focused input with the caret at byte `caret`; the
// text is drawn shifted left by this amount. It keeps `scroll_x` (the scroll
// of the previous frame) while the caret stays `margin` (a fraction of the
// visible width) away from both edges. Past it, it scrolls until the caret is
// `target` away from that edge (`target` >= `margin`). It never scrolls
// further than the end of the text at 90%.
float GUI_InputScrollX(Rectangle shape, const char *buffer, int caret, float scroll_x, float margin, float target, EGUI_Font font)
{
    float end_right = 0.9f;
    float scale     = GUI_CTX.state->scale;
    float visible_w = shape.width - (2.0f * GUI_GetFontSetup(font)->border * scale)
                      - GUI_InputScrollbarW(shape, buffer, font);
    float caret_w   = GUI_GetFontSetup(font)->blink_size.x * scale;
    int   size      = StringSize(buffer);
    float caret_x   = GUI_InputCaretX(buffer, Clamp(caret, 0, size), font);
    float end_x     = 0.0f;     // End of the widest line
    for (int i = 0; i <= size; i++)
        if (i == size || buffer[i] == '\n')
            end_x = fmaxf(end_x, GUI_InputCaretX(buffer, i, font));

    // Right, with the whole caret inside
    if (caret_x + caret_w - scroll_x > visible_w * (1.0f - margin))
        scroll_x = caret_x + caret_w - visible_w * (1.0f - target);
    // Left
    else if (caret_x - scroll_x < visible_w * margin)
        scroll_x = caret_x - visible_w * target;

    if (scroll_x > end_x - visible_w * end_right)
        scroll_x = end_x - visible_w * end_right;
    if (scroll_x < 0) scroll_x = 0;
    return scroll_x;
}

// Vertical scroll of a focused multiline input with the caret at byte
// `caret`; the text is drawn shifted up by this amount. With `show_caret` it
// keeps `scroll_y` while the caret line is inside the input and scrolls just
// enough to show it otherwise (without it, as after the wheel, the caret may
// stay hidden). It never scrolls past the last line.
float GUI_InputScrollY(Rectangle shape, const char *buffer, int caret, float scroll_y, bool show_caret, EGUI_Font font)
{
    GUI_FontSetup *setup = GUI_GetFontSetup(font);
    float scale     = GUI_CTX.state->scale;
    float visible_h = shape.height - (2.0f * setup->border + setup->delta.y) * scale;
    float text_h    = GUI_MeasureText("a", font, scale).y;
    float caret_y   = GUI_InputCaretY(buffer, caret, font);
    float end_y     = GUI_InputCaretY(buffer, StringSize(buffer), font);

    if (show_caret && caret_y + text_h - scroll_y > visible_h)
        scroll_y = caret_y + text_h - visible_h;
    if (show_caret && caret_y < scroll_y)
        scroll_y = caret_y;
    if (scroll_y > end_y + text_h - visible_h)
        scroll_y = end_y + text_h - visible_h;
    if (scroll_y < 0) scroll_y = 0;
    return scroll_y;
}

// The scrollbar's track of a multiline input: inside its right border
static Rectangle GUI_InputScrollbarTrack(Rectangle shape, EGUI_Font font)
{
    float border = GUI_GetFontSetup(font)->border * GUI_CTX.state->scale;
    return (Rectangle){ shape.x + shape.width - border * 4, shape.y + border, border * 3, shape.height - border * 2 };
}

// Width of the scrollbar of a multiline text taller than the input (drawn
// inside its right border), or 0 without it.
float GUI_InputScrollbarW(Rectangle shape, const char *buffer, EGUI_Font font)
{
    GUI_FontSetup *setup = GUI_GetFontSetup(font);
    float scale     = GUI_CTX.state->scale;
    float text_h    = GUI_MeasureText("a", font, scale).y;
    float end_y     = GUI_InputCaretY(buffer, StringSize(buffer), font);
    float visible_h = shape.height - (2.0f * setup->border + setup->delta.y) * scale;
    return end_y > 0 && end_y + text_h > visible_h ? setup->border * scale * 3 : 0.0f;
}

// Codepoint boundary of the first row of `buffer` whose caret is nearest to
// `x` (relative like GUI_InputCaretX). On a tie it keeps the left one.
int GUI_InputHitTest(const char *buffer, float x, EGUI_Font font)
{
    int   size      = StringSize(buffer);
    int   end       = GUI_InputRowEnd(buffer, 0, font);
    int   best      = 0;
    float best_dist = fabsf(GUI_InputCaretX(buffer, 0, font) - x);
    int   offset    = 0;
    while (offset < end) {
        offset = GUI_Utf8Next(buffer, size, offset);
        float dist = fabsf(GUI_InputCaretX(buffer, offset, font) - x);
        if (dist >= best_dist) break;   // Carets only move right
        best      = offset;
        best_dist = dist;
    }
    return best;
}

// Start of row `line` (0 is the first), or of the last row if there are
// fewer.
int GUI_InputLineAt(const char *buffer, int line, EGUI_Font font)
{
    int start = 0;
    for (int next = GUI_InputRowNext(buffer, 0, font); line > 0 && next >= 0; next = GUI_InputRowNext(buffer, start, font)) {
        start = next;
        line--;
    }
    return start;
}

// Codepoint boundary under the mouse, on the line under it, with the text
// drawn shifted left by `scroll_x` and up by `scroll_y`.
int GUI_InputHitTestMouse(Rectangle shape, const char *buffer, float scroll_x, float scroll_y, EGUI_Font font)
{
    GUI_FontSetup *setup = GUI_GetFontSetup(font);
    float scale     = GUI_CTX.state->scale;
    float mouse_x   = GUI_CTX.temp->cursor_current.x - (shape.x + setup->border * scale);
    float mouse_y   = GUI_CTX.temp->cursor_current.y - (shape.y + (setup->border + setup->delta.y) * scale);
    int   start     = GUI_InputLineAt(buffer, (int)fmaxf(0.0f, floorf((mouse_y + scroll_y) / GUI_InputCaretY("\n", 1, font))), font);
    return start + GUI_InputHitTest(buffer + start, mouse_x + scroll_x, font);
}

// The text of an input, highlighted as `lang` (EGUI_Lang_Text: in `tint`).
// Line by line, each line with the state the previous one ended in; a span of
// one class draws where the whole line would draw its first character: the
// line up to that character, less the character (it keeps the font's
// spacing). A line longer than GUI_EDITOR_MAX_LINE has its rest in `tint`.
#define GUI_EDITOR_MAX_LINE 4096
static void GUI_DrawInputText(char *text, Vector2 position, Color tint, EGUI_Font font, EGUI_Lang lang)
{
    float scale = GUI_CTX.state->scale;
    if (lang == EGUI_Lang_Text && GUI_CTX.temp->current_input_wrap_w <= 0) {
        GUI_DrawAdjustedTextEx(text, position, tint, scale, font);
        return;
    }
    // Highlighted or wrapped: line by line, span by span; a span also ends
    // where its row is cut, and the next row starts one line lower
    static unsigned char classes[GUI_EDITOR_MAX_LINE];
    float line_h    = GUI_InputCaretY("\n", 1, font);
    float y         = 0;
    int   state     = GUI_SYNTAX_NORMAL;
    for (int line = 0; ; ) {
        int length = 0;
        while (text[line + length] != '\0' && text[line + length] != '\n') length++;
        int colored = IntMin(length, GUI_EDITOR_MAX_LINE);
        state = GUI_HighlightLine(lang, text + line, colored, state, classes);
        int row = line, cut = GUI_InputRowNext(text, line, font);
        for (int at = line; at < line + length; ) {
            if (cut >= 0 && cut <= line + length && at >= cut) {
                row = cut;
                cut = GUI_InputRowNext(text, row, font);
                y  += line_h;
            }
            int first = 0;      // Bytes of the first character
            GetCodepointNext(text + at, &first);
            int   limit     = cut >= 0 && cut <= line + length ? cut : line + length;
            int   syntax    = at - line < colored ? classes[at - line] : EGUI_Syntax_Text;
            int   end       = at + first;
            while (end < limit && (end - line < colored ? classes[end - line] : EGUI_Syntax_Text) == syntax) end++;
            char  keep      = text[at + first];
            text[at + first] = '\0';
            float x         = GUI_MeasureText(text + row, font, scale).x - GUI_MeasureText(text + at, font, scale).x;
            text[at + first] = keep;
            keep            = text[end];
            text[end]       = '\0';
            GUI_DrawAdjustedTextEx(text + at, (Vector2){ position.x + x, position.y + y }, GUI_SyntaxColor(syntax, tint), scale, font);
            text[end]       = keep;
            at              = end;
        }
        if (text[line + length] == '\0') break;
        line   += length + 1;
        y      += line_h;
    }
}

// The kept scroll of the input that edits `buffer`; with `create`, a new
// entry (reusing the oldest) if it has none, else NULL
static GUI_InputScroll *GUI_InputScrollOf(const char *buffer, bool create)
{
    // `create` (the focused input): its entry, or the least recently focused
    GUI_State       *state  = GUI_CTX.state;
    GUI_InputScroll *oldest = &state->input_scrolls[0];
    GUI_InputScroll *entry  = NULL;
    for (int i = 0; i < GUI_INPUT_SCROLLS && entry == NULL; i++) {
        if (state->input_scrolls[i].buffer == buffer) entry = &state->input_scrolls[i];
        else if (state->input_scrolls[i].used < oldest->used) oldest = &state->input_scrolls[i];
    }
    if (!create) return entry;
    if (entry == NULL) {
        entry   = oldest;
        *entry  = (GUI_InputScroll){ buffer, 0, 0, 0 };
    }
    entry->used = ++state->input_scroll_clock;
    return entry;
}

void GUI_DrawInput(
    GUI_Box box, char* buffer, int blink_cursor,
    EGUI_ControlStatus status, bool blink, EGUI_Lang lang)
{
    Rectangle       shape           = box.shape;
    GUI_State       *state          = GUI_CTX.state;
    EGUI_Font       font            = box.opt.font;
    GUI_FontSetup   *font_setup     = GUI_GetFontSetup(font);
    GUI_Theme       *theme          = &GUI_CTX.setup->theme;
    GUI_ThemeColors theme_colors    = GUI_GetThemeColors(box.opt.colors);

    float border        = font_setup->border;
    float scale         = state->scale;
    float color_change  = theme->color_change;
    float bg_alpha      = theme->bg_alpha;

    GUI_BeginControlScissor();
        if (status == EGUI_ControlStatus_Default)
            DrawRectangleRec(shape, ColorAlpha(theme_colors.bg_color_1, bg_alpha));
        else if (status == EGUI_ControlStatus_Collide)
            DrawRectangleRec(shape, ColorAlpha(ColorBrightness(theme_colors.bg_color_1, color_change), bg_alpha));
        else if (status == EGUI_ControlStatus_Focused)
            DrawRectangleRec(shape, ColorAlpha(ColorBrightness(theme_colors.bg_color_1, -color_change), bg_alpha));

        if (status == EGUI_ControlStatus_Focused)
            GUI_DrawBorders(shape, ColorBrightness(theme_colors.bg_color_2, -color_change), ColorBrightness(theme_colors.bg_color_0, color_change), border * scale, false);
        else
            GUI_DrawBorders(shape, theme_colors.bg_color_2, theme_colors.bg_color_0, border * scale, false);
    EndScissorMode();

    // Scroll, kept by GUI_Input
    float scroll_x          = 0.0f;
    float scroll_y          = 0.0f;
    float caret_x           = 0.0f;
    // A multiline caret or selection covers one line of text, as drawn
    bool  multiline         = GUI_InputIsMulti(GUI_CTX.temp->focus_status.type);
    float line_h            = multiline ? GUI_MeasureText("a", font, scale).y : font_setup->blink_size.y * scale;
    float line_top          = shape.y + (border + (multiline ? font_setup->delta.y : font_setup->blink_delta.y)) * scale;
    if (status == EGUI_ControlStatus_Focused) {
        int text_size   = StringSize(buffer);
        int cursor_idx  = Clamp(blink_cursor, 0, text_size);
        caret_x         = GUI_InputCaretX(buffer, cursor_idx, font);
        scroll_x        = GUI_CTX.temp->focus_status.scroll_x;
        scroll_y        = GUI_CTX.temp->focus_status.scroll_y;
        line_top       -= scroll_y;
    } else if (GUI_InputScrollOf(buffer, false) != NULL) {
        // Not focused: where it was left, kept inside the text if it shrank
        GUI_InputScroll *kept   = GUI_InputScrollOf(buffer, false);
        scroll_x                = kept->scroll_x;
        scroll_y                = GUI_InputScrollY(shape, buffer, 0, kept->scroll_y, false, font);
        line_top               -= scroll_y;
    }

    GUI_BeginInnerControlScissor(shape, border, scale);
        // Selection of the focused input, behind the text: one rectangle per
        // row, with the width of a space for a selected newline
        if (status == EGUI_ControlStatus_Focused) {
            int text_size   = StringSize(buffer);
            int anchor      = Clamp(GUI_CTX.temp->focus_status.select_anchor, 0, text_size);
            int cursor_idx  = Clamp(blink_cursor, 0, text_size);
            int start       = IntMin(anchor, cursor_idx);
            int end         = IntMax(anchor, cursor_idx);
            int row         = 0;
            float y         = line_top + GUI_InputRowOf(buffer, start, &row, font) * GUI_InputCaretY("\n", 1, font);
            for (; start < end && row >= 0 && row < end; y += GUI_InputCaretY("\n", 1, font)) {
                int   next      = GUI_InputRowNext(buffer, row, font);
                bool  newline   = next >= 0 && buffer[next - 1] == '\n';
                int   stop      = next < 0 ? text_size : newline ? next - 1 : next;
                float start_x   = GUI_InputRowX(buffer, row, IntMax(start, row), font);
                float end_x     = GUI_InputRowX(buffer, row, IntMin(end, stop), font);
                if (newline && end > stop)
                    end_x += GUI_MeasureText(" ", font, scale).x;
                DrawRectangleRec((Rectangle){
                    shape.x + border * scale + start_x - scroll_x, y, end_x - start_x, line_h
                }, GUI_SelectionColor(theme_colors));
                row = next;
            }
        }

        Vector2 text_position = { shape.x + border * scale - scroll_x, shape.y + border * scale - scroll_y };
        GUI_DrawInputText(buffer, text_position, theme_colors.tx_color_0, font, lang);


        if (status == EGUI_ControlStatus_Focused && blink) {
            DrawRectangleRec((Rectangle){
                shape.x + border * scale + caret_x - scroll_x,
                line_top + GUI_InputCaretY(buffer, blink_cursor, font),
                font_setup->blink_size.x * scale,
                line_h
            }, ColorAlpha(theme_colors.tx_color_0, font_setup->blink_alpha));
        }
    EndScissorMode();

    // Scrollbar of a multiline text taller than the input (GUI_DrawScrollbar)
    float text_h    = GUI_MeasureText("a", font, scale).y;
    float end_y     = GUI_InputCaretY(buffer, StringSize(buffer), font);
    float visible_h = shape.height - (2.0f * border + font_setup->delta.y) * scale;
    if (GUI_InputScrollbarW(shape, buffer, font) > 0) {
        GUI_BeginControlScissor();
            GUI_DrawScrollbar(GUI_InputScrollbarTrack(shape, font), scroll_y, end_y + text_h, visible_h, true, theme_colors, border * scale);
        EndScissorMode();
    }
}

// Whether an input of `type` takes `codepoint` (typed or pasted). A float
// takes a single dot: `has_dot` tells whether the text keeps one.
bool GUI_InputAccepts(EGUI_InputType type, int codepoint, bool has_dot)
{
    switch (type) {
    case EGUI_Input_Text:
        return GUI_Utf8IsLatin1Printable(codepoint);
    case EGUI_Input_Int:
        return codepoint >= '0' && codepoint <= '9';
    case EGUI_Input_Float:
        return (codepoint >= '0' && codepoint <= '9') || (codepoint == '.' && !has_dot);
    case EGUI_Input_Multi:
    case EGUI_Input_Wrap:
        return GUI_Utf8IsLatin1Printable(codepoint) || codepoint == '\n';
    }
    return false;
}

// An input of `type`, its text drawn highlighted as `lang` (GUI_Input,
// GUI_Editor); `kind` names it in the inspector
static void GUI_InputEdit(
    GUI_Box box, void *owner, char *buffer, int buffer_size,
    EGUI_InputType type, EGUI_Lang lang, const char *kind)
{
    Rectangle shape = box.shape;
    Assert(buffer != NULL);
    Assert(buffer_size > 0);

    bool was_focused = GUI_CTX.temp->control_focus_last == owner;
    GUI_BASE_CONTROL_FOCUSED(owner, shape, kind, buffer, box.opt)

    // Cursor
    if (is_cursor_over) {
        GUI_CTX.temp->cursor = EGUI_Cursor_Text;
    }

    // Focus status
    GUI_FocusStatus *focus_status   = &GUI_CTX.temp->focus_status;
    void            *last_buffer    = focus_status->last_buffer;
    const float     blink_speed     = 0.5f;
    float           blink_timer     = focus_status->blink_timer;
    bool            blink_state     = focus_status->blink_state;
    int             blink_cursor    = focus_status->blink_cursor;
    int             select_anchor   = focus_status->select_anchor;
    bool            select_dragging = focus_status->select_dragging;
    bool            shift           = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
    bool            ctrl            = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);

    // Font type
    EGUI_Font font         = box.opt.font;
    // TODO@dc: Improve
    if (font < 0 || font >= EGUI_Font_Count) {
        font = GUI_GetFont();
    }

    // Wrapped rows: the inner width less the scrollbar and the caret
    GUI_FontSetup *font_setup = GUI_GetFontSetup(font);
    GUI_CTX.temp->current_input_wrap_w = type != EGUI_Input_Wrap ? 0.0f : fmaxf(1.0f,
        shape.width - (5.0f * font_setup->border + font_setup->blink_size.x) * GUI_CTX.state->scale);

    // A press on the scrollbar of a multiline input drags it, not the caret
    float drag_y = 0;
    bool  on_bar = GUI_InputIsMulti(type) && GUI_ScrollbarDrag(buffer, GUI_InputScrollbarTrack(shape, font), &drag_y,
        GUI_InputCaretY(buffer, StringSize(buffer), font) + GUI_MeasureText("a", font, GUI_CTX.state->scale).y,
        shape.height - (2.0f * font_setup->border + font_setup->delta.y) * GUI_CTX.state->scale, true, is_cursor_over);

    // A multiline input whose text is taller than it takes the wheel before
    // its window. Without focus, the wheel gives it the focus as a click
    // there does, and scrolls it this frame
    bool wheel_child = GUI_InputIsMulti(type) && is_cursor_over &&
                       GUI_InputScrollbarW(shape, buffer, font) > 0;
    if (wheel_child)
        GUI_CTX.temp->window_wheel_child = true;
    if (wheel_child && GUI_GetWheel() != 0.0f && !is_focused) {
        GUI_CTX.temp->control_focus_ptr = owner;
        GUI_CTX.temp->control_focus_drawn = true;
        is_focused                      = true;
        just_focused                    = true;
    }

    // Gain focus
    if (just_focused) {
        // Activate blink cursor
        blink_state = true;
        blink_timer = 0;

        // Re-locate cursor
        if (last_buffer != buffer) {
            blink_cursor = 0;
        }
        last_buffer = buffer;

        // An input that was not focused takes back its kept scroll: the
        // click lands on the text drawn under it
        if (!was_focused) {
            GUI_InputScroll *kept   = GUI_InputScrollOf(buffer, false);
            focus_status->scroll_x  = kept != NULL ? kept->scroll_x : 0;
            focus_status->scroll_y  = kept != NULL ? GUI_InputScrollY(shape, buffer, 0, kept->scroll_y, false, font) : 0;
        }
        if (!on_bar)
            blink_cursor = GUI_InputHitTestMouse(shape, buffer, focus_status->scroll_x, focus_status->scroll_y, font);

        // A double click selects the word
        bool double_click = was_focused && GUI_IsDoubleClick() && !on_bar;
        if (double_click) {
            GUI_TextWordAt(buffer, StringSize(buffer), blink_cursor, &select_anchor, &blink_cursor);
        // Shift+click extends the selection of the focused input; the scrollbar keeps it
        } else if (!(was_focused && (shift || on_bar))) {
            select_anchor = blink_cursor;
        }
        select_dragging = !double_click && !on_bar;
    }

    // Focused
    if (is_focused) {
        int text_size   = StringSize(buffer);
        blink_cursor    = GUI_Utf8Floor(buffer, text_size, blink_cursor);
        select_anchor   = GUI_Utf8Floor(buffer, text_size, select_anchor);
        int size_start  = text_size;

        // Drag to select, also just outside the input
        if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT))
            select_dragging = false;
        // Only when the mouse moves or is outside: text scrolled under a
        // still mouse is not selected
        Vector2 mouse       = GUI_CTX.temp->cursor_current;
        Vector2 mouse_last  = GUI_CTX.temp->cursor_last;
        float   inner_left  = shape.x + GUI_GetFontSetup(font)->border * GUI_CTX.state->scale;
        float   inner_right = shape.x + shape.width - GUI_GetFontSetup(font)->border * GUI_CTX.state->scale;
        bool    mouse_moved = mouse.x != mouse_last.x || mouse.y != mouse_last.y;
        float   inner_top   = shape.y + GUI_GetFontSetup(font)->border * GUI_CTX.state->scale;
        float   inner_bot   = shape.y + shape.height - GUI_GetFontSetup(font)->border * GUI_CTX.state->scale;
        bool    outside     = mouse.x < inner_left || mouse.x > inner_right || mouse.y < inner_top || mouse.y > inner_bot;
        if (select_dragging && !just_focused && (mouse_moved || outside))
            blink_cursor = GUI_InputHitTestMouse(shape, buffer, focus_status->scroll_x, focus_status->scroll_y, font);

        // Handle text input
        int key = GetCharPressed();
        while (key > 0) {
            // Special cases
            //
            if (type == EGUI_Input_Int || type == EGUI_Input_Float) {
                if (key == '-') {
                    // Remove minus
                    if (buffer[0] == '-') {
                        GUI_TextErase(buffer, buffer_size, 0, 1);
                        blink_cursor--;
                        if (blink_cursor < 0) blink_cursor = 0;
                    // Add minus
                    } else {
                        if (GUI_TextInsert(buffer, buffer_size, 0, "-", 1) > 0)
                            blink_cursor++;
                    }
                    text_size = StringSize(buffer);

                    // Already handled, skip.
                    key = GetCharPressed();
                    continue;
                }
            }

            // Default cases; a valid character replaces the selection
            int  select_start   = IntMin(select_anchor, blink_cursor);
            int  select_end     = IntMax(select_anchor, blink_cursor);
            bool has_dot        = memchr(buffer, '.', select_start) != NULL ||
                                  strchr(buffer + select_end, '.') != NULL;

            if (GUI_InputAccepts(type, key, has_dot)) {
                int typed_size = 0;
                const char *typed = CodepointToUTF8(key, &typed_size);
                blink_cursor  = GUI_TextReplace(buffer, buffer_size, select_start, select_end, typed, typed_size);
                select_anchor = blink_cursor;
                text_size = StringSize(buffer);
            }
            key = GetCharPressed();
        }

        // Enter starts a new line, over the selection
        if (GUI_InputIsMulti(type) && IsKeyEnterPressed()) {
            blink_cursor  = GUI_TextReplace(buffer, buffer_size,
                IntMin(select_anchor, blink_cursor), IntMax(select_anchor, blink_cursor), "\n", 1);
            select_anchor = blink_cursor;
            text_size = StringSize(buffer);
        }

        // Erase the selection, or else the codepoint before (Backspace) or
        // after (Delete) the caret
        bool selected = select_anchor != blink_cursor;
        if (IsKeyPressed(KEY_BACKSPACE) && (selected || blink_cursor > 0)) {
            int start = selected ? IntMin(select_anchor, blink_cursor) : GUI_Utf8Prev(buffer, text_size, blink_cursor);
            blink_cursor  = GUI_TextErase(buffer, buffer_size, start, IntMax(select_anchor, blink_cursor));
            select_anchor = blink_cursor;
            text_size = StringSize(buffer);
            selected  = false;
        }
        if (IsKeyPressed(KEY_DELETE) && (selected || blink_cursor < text_size)) {
            int end = selected ? IntMax(select_anchor, blink_cursor) : GUI_Utf8Next(buffer, text_size, blink_cursor);
            blink_cursor  = GUI_TextErase(buffer, buffer_size, IntMin(select_anchor, blink_cursor), end);
            select_anchor = blink_cursor;
            text_size = StringSize(buffer);
        }

        // Clipboard: Ctrl+C copies the selection and Ctrl+X cuts it; Ctrl+V
        // replaces it with the characters the input accepts, until one does
        // not fit
        if (ctrl && (IsKeyPressed(KEY_C) || IsKeyPressed(KEY_X)) && select_anchor != blink_cursor) {
            int  start      = IntMin(select_anchor, blink_cursor);
            int  end        = IntMax(select_anchor, blink_cursor);
            char end_byte   = buffer[end];
            buffer[end] = '\0';
            SetClipboardText(buffer + start);
            buffer[end] = end_byte;
            if (IsKeyPressed(KEY_X)) {
                blink_cursor  = GUI_TextErase(buffer, buffer_size, start, end);
                select_anchor = blink_cursor;
                text_size = StringSize(buffer);
            }
        }
        const char *clipboard = ctrl && IsKeyPressed(KEY_V) ? GetClipboardText() : NULL;
        if (clipboard != NULL) {
            blink_cursor = GUI_TextErase(buffer, buffer_size,
                IntMin(select_anchor, blink_cursor), IntMax(select_anchor, blink_cursor));
            for (int i = 0; clipboard[i] != '\0'; ) {
                int codepoint_size  = 0;
                int codepoint       = GetCodepointNext(clipboard + i, &codepoint_size);
                i += codepoint_size;
                if (!GUI_InputAccepts(type, codepoint, strchr(buffer, '.') != NULL))
                    continue;
                int pasted_size = 0;
                const char *pasted = CodepointToUTF8(codepoint, &pasted_size);
                int next = GUI_TextInsert(buffer, buffer_size, blink_cursor, pasted, pasted_size);
                if (next == blink_cursor)
                    break;
                blink_cursor = next;
            }
            select_anchor = blink_cursor;
            text_size = StringSize(buffer);
        }

        // Cursor movement, one codepoint at a time or one word with Ctrl.
        // Shift extends the selection; without it an arrow collapses the
        // selection to its side.
        int  select_start   = IntMin(select_anchor, blink_cursor);
        int  select_end     = IntMax(select_anchor, blink_cursor);
        bool collapse       = select_start != select_end && !shift;
        bool moved          = false;
        if (IsKeyPressed(KEY_LEFT)) {
            blink_cursor =  collapse    ? select_start :
                            ctrl        ? GUI_TextWordPrev(buffer, text_size, blink_cursor) :
                                          GUI_Utf8Prev(buffer, text_size, blink_cursor);
            moved = true;
        }
        if (IsKeyPressed(KEY_RIGHT)) {
            blink_cursor =  collapse    ? select_end :
                            ctrl        ? GUI_TextWordNext(buffer, text_size, blink_cursor) :
                                          GUI_Utf8Next(buffer, text_size, blink_cursor);
            moved = true;
        }
        // Up/Down (one line) and PageUp/PageDown (the lines that fit in the
        // input): the nearest caret to multi_goal_x on that line, or the start or
        // end of the text past the first or last line
        bool up       = IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_PAGE_UP);
        bool down     = IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_PAGE_DOWN);
        bool vertical = GUI_InputIsMulti(type) && (up || down);
        if (vertical) {
            if (focus_status->multi_goal_x <= 0)
                focus_status->multi_goal_x = GUI_InputCaretX(buffer, blink_cursor, font);
            float line_h    = GUI_InputCaretY("\n", 1, font);
            float inner_h   = shape.height - 2.0f * GUI_GetFontSetup(font)->border * GUI_CTX.state->scale;
            int   steps     = IsKeyPressed(KEY_PAGE_UP) || IsKeyPressed(KEY_PAGE_DOWN) ? IntMax(1, (int)(inner_h / line_h)) : 1;
            int   line      = GUI_InputRowOf(buffer, blink_cursor, NULL, font);
            int   last_line = GUI_InputRowOf(buffer, text_size, NULL, font);
            line += up ? -steps : steps;
            int next = GUI_InputLineAt(buffer, line, font);
            blink_cursor = line < 0         ? 0 :
                           line > last_line ? text_size :
                           next + GUI_InputHitTest(buffer + next, focus_status->multi_goal_x, font);
            moved = true;
        }
        // Home/End: start/end of the caret's row, or of the text with Ctrl
        int row_start = 0;
        if (IsKeyPressed(KEY_HOME) || IsKeyPressed(KEY_END)) GUI_InputRowOf(buffer, blink_cursor, &row_start, font);
        if (IsKeyPressed(KEY_HOME)) {
            blink_cursor = ctrl ? 0 : row_start;
            moved = true;
        }
        if (IsKeyPressed(KEY_END)) {
            blink_cursor = ctrl ? text_size : GUI_InputRowEnd(buffer, row_start, font);
            moved = true;
        }
        // Editing or moving without Shift clears the selection
        if (text_size != size_start || (moved && !shift))
            select_anchor = blink_cursor;
        // Select all
        if (ctrl && IsKeyPressed(KEY_A)) {
            select_anchor = 0;
            blink_cursor  = text_size;
            moved = true;
        }
        // Any other caret move or edit forgets the x of Up/Down
        if (!vertical && (blink_cursor != focus_status->blink_cursor || text_size != size_start || just_focused))
            focus_status->multi_goal_x = 0;
        // Keep the caret visible, with a margin of 10% when it moved or the
        // text changed. A click there brings the caret to 30%, so clicking
        // near an edge shows more text. Otherwise (idle frames, resizing) it
        // only has to be inside the input, so the text does not move by itself.
        bool  changed   = blink_cursor != focus_status->blink_cursor || text_size != size_start;
        float margin    = changed ? 0.1f : 0.0f;
        float target    = changed && just_focused ? 0.3f : margin;
        focus_status->scroll_x = type == EGUI_Input_Wrap ? 0.0f :
            GUI_InputScrollX(shape, buffer, blink_cursor, focus_status->scroll_x, margin, target, font);
        // The wheel scrolls a multiline input under the mouse; the caret
        // is kept visible only when it moved or the text changed
        // (only when the text is taller than the input)
        bool  scrolls   = GUI_InputIsMulti(type) && is_cursor_over &&
                          GUI_InputScrollbarW(shape, buffer, font) > 0;
        float wheel     = scrolls ? GUI_GetWheel() : 0.0f;
        focus_status->scroll_y = GUI_InputIsMulti(type) ?
            GUI_InputScrollY(shape, buffer, blink_cursor, on_bar ? drag_y : focus_status->scroll_y - wheel * GUI_CTX.setup->scroll_speed,
                !on_bar && (changed || just_focused), font) : 0.0f;
        // Kept for when the focus moves away
        GUI_InputScroll *kept   = GUI_InputScrollOf(buffer, true);
        kept->scroll_x          = focus_status->scroll_x;
        kept->scroll_y          = focus_status->scroll_y;

        // Show the caret right after it moves
        if (moved) {
            blink_state = true;
            blink_timer = 0;
        }

        // Blink update
        if (blink_state)
            blink_timer += GetFrameTime();
        else
            blink_timer -= GetFrameTime();
        // Blink loop
        if (blink_timer > blink_speed)
            blink_state = 0;
        if (blink_timer < 0)
            blink_state = 1;
    }

    EGUI_ControlStatus status =
        is_focused      ? EGUI_ControlStatus_Focused :
        is_cursor_over ? EGUI_ControlStatus_Collide :
                          EGUI_ControlStatus_Default;

    focus_status->last_buffer              = last_buffer;
    focus_status->blink_timer              = blink_timer;
    focus_status->blink_state              = blink_state;
    focus_status->blink_cursor             = blink_cursor;
    focus_status->select_anchor            = select_anchor;
    focus_status->select_dragging          = select_dragging;
    if (is_focused)
        focus_status->type                 = type;

    GUI_DrawInput(box, buffer, blink_cursor, status, blink_state, lang);
    GUI_CTX.temp->current_input_wrap_w = 0;
}

void GUI_Input(
    GUI_Box box, void *owner, char *buffer, int buffer_size,
    EGUI_InputType type)
{
    GUI_InputEdit(box, owner, buffer, buffer_size, type, EGUI_Lang_Text, "Input");
}

void GUI_Editor(
    GUI_Box box, void *owner, char *buffer, int buffer_size,
    EGUI_InputType type, EGUI_Lang lang)
{
    GUI_InputEdit(box, owner, buffer, buffer_size, type, lang, "Editor");
}

void GUI_Float(GUI_Box box, float *value, float min, float max)
{
    static char buf_default[256] = {0};
    static char buf_focused[256] = {0};
    GUI_BASE_CONTROL_FOCUSED(value, box.shape, "Float", NULL, box.opt)

    if (just_focused) {
        snprintf(buf_focused, sizeof(buf_focused), "%.6g", (double)*value);
    } else {
        snprintf(buf_default, sizeof(buf_default), "%.6g", (double)*value);
    }
    char *buf = is_focused ? buf_focused : buf_default;

    GUI_Input(box, value, buf,
        sizeof(buf_default) /* Intentionally not using buf */,
        EGUI_Input_Float);

    if (is_focused) {
        float parsed;
        if (ParseFloatStrict(buf, &parsed)) {
            *value = Clamp(parsed, min, max);
        }
    }
}
// < END INPUTS


// > CHECK
void GUI_DrawCheck(
    GUI_Box box, bool value, const char *on_txt, const char *off_txt,
    EGUI_ControlStatus status)
{
    Rectangle       shape           = box.shape;
    GUI_State       *state          = GUI_CTX.state;
    EGUI_Font       font            = box.opt.font;
    GUI_FontSetup   *font_setup     = GUI_GetFontSetup(font);
    GUI_Theme       *theme          = &GUI_CTX.setup->theme;
    GUI_ThemeColors theme_colors    = GUI_GetThemeColors(box.opt.colors);

    float border        = font_setup->border;
    float scale         = state->scale;
    float color_change  = theme->color_change;
    float bg_alpha      = theme->bg_alpha;

    Color tx = value ? theme_colors.tx_color_0 : theme_colors.bg_color_0;
    Color bg = value ? theme_colors.bg_color_3 : theme_colors.bg_color_2;
    Color b1 = value ? theme_colors.bg_color_2 : theme_colors.bg_color_0;
    Color b2 = value ? theme_colors.bg_color_0 : theme_colors.bg_color_2;

    GUI_BeginControlScissor();
        if (status == EGUI_ControlStatus_Default)
            DrawRectangleRec(shape, ColorAlpha(bg, bg_alpha));
        else if (status == EGUI_ControlStatus_Collide)
            DrawRectangleRec(shape, ColorAlpha(ColorBrightness(bg, color_change), bg_alpha));
        else if (status == EGUI_ControlStatus_Focused)
            DrawRectangleRec(shape, ColorAlpha(ColorBrightness(bg, -color_change), bg_alpha));

        if (status == EGUI_ControlStatus_Focused)
            GUI_DrawBorders(shape, ColorBrightness(b1, -color_change), ColorBrightness(b2, color_change), border * scale, false);
        else
            GUI_DrawBorders(shape, b1, b2, border * scale, false);
    EndScissorMode();

    GUI_BeginInnerControlScissor(shape, border, scale);
        GUI_DrawAdjustedTextEx(value ? on_txt : off_txt,
            (Vector2){ shape.x + (border) * scale, shape.y + (border) * scale},
            tx, scale, font);
    EndScissorMode();
}

void GUI_Check(
    GUI_Box box, bool *value, const char *on_txt, const char *off_txt)
{
    Rectangle shape = box.shape;

    GUI_BASE_CONTROL_FOCUSED(value, shape, "Check", *value ? on_txt : off_txt, box.opt)

    // Focused
    if (is_focused) {
        if (is_cursor_active) {
            // Toggle checkbox
            *value = !(*value);
        }
    }

    EGUI_ControlStatus status =
        is_focused      ? EGUI_ControlStatus_Focused :
        is_cursor_over ? EGUI_ControlStatus_Collide :
                          EGUI_ControlStatus_Default;
    GUI_DrawCheck(box, *value, on_txt, off_txt, status);
}
// < END CHECK

#endif
