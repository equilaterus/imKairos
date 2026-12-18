#pragma once
#ifndef IDE_SYNTAX_HL
 #include "__core.h"
 #include "_highlight.h"
 #include "_document.h"
 #include "_controls.h"
#endif

// > SUBMODULE: FILE EDITOR
// GUI_FileEditor: a code editor of a GUI_Document (_document.h), from Kairos
// Commander's editor. Line numbers in a gutter, the caret's line
// highlighted, the text highlighted as the document's language, the matches
// of doc->find, and both scrollbars. Only the visible lines are drawn: a
// line starts in the state GUI_DocSyntaxState keeps for it.
//
// The text is drawn in cells of one column (tabs to the next tab stop), so
// the box's font should be monospaced (Unifont, EGUI_Font_Default). Colors
// come from the box's theme (EGUI_ThemeColor_KairosEditor is made for it).
// doc->zoom sizes the text alone (an application's text zoom), not the
// border and scrollbars. Saving, tabs of documents, a find bar and messages are the caller's.

// > INDEX
EGUI_DocDisk GUI_FileEditor(GUI_Box box, GUI_Document *doc);

// > IMPLEMENTATION
#ifdef IMPLEMENT_ALL

// Pressed, or held long enough to repeat
static bool GUI_FileEditorKey(int key)
{
    return IsKeyPressed(key) || IsKeyPressedRepeat(key);
}

// > KEYBOARD
static void GUI_FileEditorKeys(GUI_Document *doc, int page_lines)
{
    bool ctrl   = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
    bool shift  = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
    bool moved  = true;

    // Typed text first: within one frame it came before Enter (AltGr may
    // come with Ctrl)
    bool typed      = false;
    int  codepoint  = GetCharPressed();
    while (codepoint > 0) {
        if ((!ctrl || IsKeyDown(KEY_RIGHT_ALT)) && codepoint >= ' ' && codepoint != 127) {
            int length = 0;
            const char *utf8 = CodepointToUTF8(codepoint, &length);
            char text[8] = { 0 };
            memcpy(text, utf8, (size_t)length);
            GUI_DocInsert(doc, text);
            typed = true;
        }
        codepoint = GetCharPressed();
    }

    if (ctrl && IsKeyPressed(KEY_A)) {
        GUI_DocSelectAll(doc);
    } else if (ctrl && (IsKeyPressed(KEY_C) || IsKeyPressed(KEY_X))) {
        // Without a selection, the caret's line
        if (!GUI_DocHasSelection(doc)) GUI_DocSelectLine(doc, doc->cursor);
        char *text = GUI_DocCopySelection(doc);
        if (text != NULL) SetClipboardText(text);
        free(text);
        if (IsKeyPressed(KEY_X)) GUI_DocInsert(doc, "");
        moved = IsKeyPressed(KEY_X);
    } else if (ctrl && GUI_FileEditorKey(KEY_V)) {
        // Text from elsewhere may come with \r\n; it is one undo step
        const char *text = GetClipboardText();
        size_t length    = text != NULL ? strlen(text) : 0;
        char *clean      = text != NULL ? malloc(length + 1) : NULL;
        if (clean != NULL) {
            size_t used = 0;
            for (size_t i = 0; i < length; i++)
                if (text[i] != '\r') clean[used++] = text[i];
            clean[used] = '\0';
            doc->coalesce = false;
            GUI_DocInsert(doc, clean);
            doc->coalesce = false;
            free(clean);
        }
    }
    else if (ctrl && shift && GUI_FileEditorKey(KEY_Z))     GUI_DocRedo(doc);
    else if (ctrl && GUI_FileEditorKey(KEY_Z))              GUI_DocUndo(doc);
    else if (ctrl && GUI_FileEditorKey(KEY_Y))              GUI_DocRedo(doc);
    else if (GUI_FileEditorKey(KEY_F3))                     GUI_DocFind(doc, doc->find, !shift, doc->find_case);
    else if (GUI_FileEditorKey(KEY_LEFT))       GUI_DocMove(doc, ctrl ? EGUI_DocMove_WordLeft : EGUI_DocMove_Left, shift);
    else if (GUI_FileEditorKey(KEY_RIGHT))      GUI_DocMove(doc, ctrl ? EGUI_DocMove_WordRight : EGUI_DocMove_Right, shift);
    else if (GUI_FileEditorKey(KEY_UP))         GUI_DocMove(doc, EGUI_DocMove_Up, shift);
    else if (GUI_FileEditorKey(KEY_DOWN))       GUI_DocMove(doc, EGUI_DocMove_Down, shift);
    else if (GUI_FileEditorKey(KEY_HOME))       GUI_DocMove(doc, ctrl ? EGUI_DocMove_DocStart : EGUI_DocMove_LineStart, shift);
    else if (GUI_FileEditorKey(KEY_END))        GUI_DocMove(doc, ctrl ? EGUI_DocMove_DocEnd : EGUI_DocMove_LineEnd, shift);
    else if (GUI_FileEditorKey(KEY_PAGE_UP))    GUI_DocMoveLines(doc, -page_lines, shift);
    else if (GUI_FileEditorKey(KEY_PAGE_DOWN))  GUI_DocMoveLines(doc, page_lines, shift);
    else if (GUI_FileEditorKey(KEY_ENTER) || GUI_FileEditorKey(KEY_KP_ENTER))   GUI_DocNewline(doc);
    else if (!ctrl && GUI_FileEditorKey(KEY_TAB))   GUI_DocTab(doc, shift);
    else if (GUI_FileEditorKey(KEY_BACKSPACE))      GUI_DocBackspace(doc, ctrl);
    else if (GUI_FileEditorKey(KEY_DELETE))         GUI_DocDelete(doc, ctrl);
    else if (IsKeyPressed(KEY_ESCAPE))              GUI_DocSetCursor(doc, doc->cursor, false);
    else moved = false;

    if (moved || typed) {
        doc->ensure_visible = true;
        doc->blink          = GetTime();
    }
}
// < KEYBOARD

// > TEXT AREA
// The widest line, in columns, once per version of the text
static int GUI_FileEditorMaxColumns(GUI_Document *doc)
{
    if (doc->max_columns_version != doc->version) {
        int widest = 0;
        for (int line = 0; line < doc->line_count; line++) {
            size_t start = GUI_DocLineStart(doc, line), end = GUI_DocLineEnd(doc, line);
            if ((int)(end - start) <= widest) continue;
            int columns = GUI_DocColumnOf(doc, end);
            if (columns > widest) widest = columns;
        }
        doc->max_columns            = widest;
        doc->max_columns_version    = doc->version;
    }
    return doc->max_columns;
}

static size_t GUI_FileEditorPosAt(const GUI_Document *doc, Rectangle text, Vector2 cell, Vector2 mouse)
{
    int line    = (int)floorf((mouse.y - text.y + doc->scroll_y) / cell.y);
    int column  = (int)floorf((mouse.x - text.x + doc->scroll_x) / cell.x + 0.5f);
    if (line < 0) return 0;
    if (line >= doc->line_count) return doc->length;
    return GUI_DocPosAt(doc, line, column < 0 ? 0 : column);
}

static void GUI_FileEditorEnsureVisible(GUI_Document *doc, Rectangle text, Vector2 cell)
{
    float y = GUI_DocLineOf(doc, doc->cursor) * cell.y;
    float x = GUI_DocColumnOf(doc, doc->cursor) * cell.x;
    if (y < doc->scroll_y) doc->scroll_y = y;
    if (y + cell.y > doc->scroll_y + text.height) doc->scroll_y = y + cell.y - text.height;
    if (x < doc->scroll_x + cell.x * 4) doc->scroll_x = fmaxf(0, x - cell.x * 4);
    if (x > doc->scroll_x + text.width - cell.x * 4) doc->scroll_x = x - text.width + cell.x * 4;
}

// Draws `length` bytes of `chars` in the cells from `x`, `y`, in `color`
// (without the font's delta, which places text inside a control's border)
static void GUI_FileEditorDrawSpan(const char *chars, size_t length, float x, float y, Color color, EGUI_Font font, float scale)
{
    static char span[GUI_EDITOR_MAX_LINE + 1];
    if (length > GUI_EDITOR_MAX_LINE) length = GUI_EDITOR_MAX_LINE;
    memcpy(span, chars, length);
    span[length] = '\0';
    Vector2 delta   = GUI_GetFontSetup(font)->delta;
    GUI_DrawAdjustedTextEx(span, (Vector2){ x - delta.x * scale, y - delta.y * scale }, color, scale, font);
}

// One line: the matches of doc->find and the selection behind, then the
// text in spans of one class, each at the cell of its first column
static void GUI_FileEditorDrawLine(
    GUI_Document *doc, int line, Rectangle text, float y, Vector2 cell,
    GUI_ThemeColors colors, EGUI_Font font, float text_scale)
{
    static unsigned char classes[GUI_EDITOR_MAX_LINE];
    size_t start        = GUI_DocLineStart(doc, line);
    size_t end          = GUI_DocLineEnd(doc, line);
    size_t length       = end - start;
    const char *chars   = doc->text + start;
    size_t colored      = length < GUI_EDITOR_MAX_LINE ? length : GUI_EDITOR_MAX_LINE;
    GUI_HighlightLine(doc->lang, chars, (int)colored, GUI_DocSyntaxState(doc, line), classes);
    float origin        = text.x - doc->scroll_x;
    float right         = text.x + text.width;

    // Matches
    size_t needle = doc->show_matches ? strlen(doc->find) : 0;
    for (size_t i = 0; needle > 0 && i + needle <= length; i++) {
        bool match = true;
        for (size_t n = 0; match && n < needle; n++)
            match = doc->find_case ? chars[i + n] == doc->find[n]
                                   : tolower((unsigned char)chars[i + n]) == tolower((unsigned char)doc->find[n]);
        if (!match) continue;
        float x0 = origin + GUI_DocColumnOf(doc, start + i) * cell.x;
        float x1 = origin + GUI_DocColumnOf(doc, start + i + needle) * cell.x;
        DrawRectangleRec((Rectangle){ x0, y, x1 - x0, cell.y }, ColorAlpha(GUI_SyntaxColor(EGUI_Syntax_String, colors.tx_color_0), 0.35f));
        i += needle - 1;
    }
    // Selection, with one cell for its new line
    size_t sel_start, sel_end;
    GUI_DocSelection(doc, &sel_start, &sel_end);
    if (sel_start < sel_end && sel_start <= end && sel_end > start) {
        size_t from = sel_start > start ? sel_start : start;
        size_t to   = sel_end < end ? sel_end : end;
        float x0 = origin + GUI_DocColumnOf(doc, from) * cell.x;
        float x1 = origin + GUI_DocColumnOf(doc, to) * cell.x + (sel_end > end ? cell.x : 0);
        DrawRectangleRec((Rectangle){ x0, y, x1 - x0, cell.y }, GUI_SelectionColor(colors));
    }
    // Text: a span ends where the class changes, at a tab, or past the right
    int column = 0;
    for (size_t at = 0; at < length; ) {
        if (chars[at] == '\t') {
            column = (column / GUI_CTX.setup->editor.tab_width + 1) * GUI_CTX.setup->editor.tab_width;
            at++;
            continue;
        }
        int     syntax  = at < colored ? classes[at] : EGUI_Syntax_Text;
        float   x       = origin + column * cell.x;
        size_t  next    = at;
        int     columns = 0;
        while (next < length && chars[next] != '\t' &&
               (next < colored ? classes[next] : EGUI_Syntax_Text) == syntax &&
               x + columns * cell.x <= right) {
            next++;
            while (next < length && GUI_Utf8IsContinuation(chars[next])) next++;
            columns++;
        }
        if (x + columns * cell.x >= text.x)
            GUI_FileEditorDrawSpan(chars + at, next - at, x, y, GUI_SyntaxColor(syntax, colors.tx_color_0), font, text_scale);
        if (x > right) break;
        column += columns;
        at      = next;
    }
}

// A scrollbar as the inputs': the thumb in the text color
static void GUI_FileEditorScrollbar(Rectangle track, float offset, float content, float visible, bool vertical, GUI_ThemeColors colors, float border)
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

// Edits `doc` in `box`; checks the disk once every setup.editor.disk_poll and
// returns what it found (EGUI_DocDisk_Same otherwise)
EGUI_DocDisk GUI_FileEditor(GUI_Box box, GUI_Document *doc)
{
    Assert(doc != NULL && doc->text != NULL);
    Rectangle       shape   = box.shape;
    EGUI_Font       font    = box.opt.font;
    GUI_ThemeColors colors  = GUI_GetThemeColors(box.opt.colors);
    float           scale   = GUI_CTX.state->scale;
    float           border  = SnapFloat(GUI_GetFontSetup(font)->border * scale);
    // The text alone grows with doc->zoom; the border and scrollbars do not
    float   text_scale  = scale * (doc->zoom > 0 ? doc->zoom : 1.0f);
    // A cell: one column of a monospaced font, one line as the inputs draw it
    Vector2 cell        = {
        GUI_MeasureText("00", font, text_scale).x - GUI_MeasureText("0", font, text_scale).x,
        GUI_MeasureText("a\na", font, text_scale).y - GUI_MeasureText("a", font, text_scale).y
    };

    // The disk
    EGUI_DocDisk disk = EGUI_DocDisk_Same;
    if (GetTime() - doc->disk_polled >= GUI_CTX.setup->editor.disk_poll) {
        doc->disk_polled = GetTime();
        disk = GUI_DocPollDisk(doc);
    }

    // Gutter, text and scrollbars, inside the border
    int digits = 3;
    for (int n = doc->line_count; n >= 1000; n /= 10) digits++;
    float bar       = border * 3;
    Rectangle inner = { shape.x + border, shape.y + border, shape.width - border * 2, shape.height - border * 2 };
    float gutter    = SnapFloat((digits + 2) * cell.x);
    Rectangle text  = { inner.x + gutter, inner.y, inner.width - gutter - bar, inner.height - bar };
    Rectangle vbar  = { inner.x + inner.width - bar, inner.y, bar, inner.height - bar };
    Rectangle hbar  = { text.x, inner.y + inner.height - bar, text.width, bar };
    int page_lines  = IntMax(1, (int)(text.height / cell.y) - 1);
    float content_h = (doc->line_count + 2) * cell.y;
    float content_w = (GUI_FileEditorMaxColumns(doc) + 8) * cell.x;
    Vector2 mouse   = GUI_CTX.temp->cursor_current;

    GUI_BASE_CONTROL_FOCUSED(doc, shape, "FileEditor", GetFileName(doc->path), box.opt)
    (void)is_activable;

    // Mouse
    bool shift = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
    if (just_focused) {
        if (CheckCollisionPointRec(mouse, vbar)) {
            doc->drag = EGUI_DocDrag_VBar;
        } else if (CheckCollisionPointRec(mouse, hbar)) {
            doc->drag = EGUI_DocDrag_HBar;
        } else if (mouse.x < text.x) {
            // The gutter selects the line
            GUI_DocSelectLine(doc, GUI_FileEditorPosAt(doc, text, cell, (Vector2){ text.x, mouse.y }));
            doc->drag = EGUI_DocDrag_None;
        } else if (GUI_IsDoubleClick()) {
            GUI_DocSelectWord(doc, GUI_FileEditorPosAt(doc, text, cell, mouse));
            doc->drag = EGUI_DocDrag_None;
        } else {
            GUI_DocSetCursor(doc, GUI_FileEditorPosAt(doc, text, cell, mouse), shift);
            doc->drag = EGUI_DocDrag_Text;
        }
        doc->blink = GetTime();
    }
    if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) doc->drag = EGUI_DocDrag_None;
    if (is_focused && doc->drag == EGUI_DocDrag_Text && !just_focused) {
        // Dragging past the edges scrolls
        if (mouse.y < text.y)                   doc->scroll_y -= cell.y;
        if (mouse.y > text.y + text.height)     doc->scroll_y += cell.y;
        if (mouse.x > text.x + text.width)      doc->scroll_x += cell.x;
        if (mouse.x < text.x)                   doc->scroll_x -= cell.x;
        GUI_DocSetCursor(doc, GUI_FileEditorPosAt(doc, text, cell, mouse), true);
    }
    if (is_focused && doc->drag == EGUI_DocDrag_VBar)
        doc->scroll_y = (mouse.y - vbar.y) / vbar.height * content_h - text.height / 2;
    if (is_focused && doc->drag == EGUI_DocDrag_HBar)
        doc->scroll_x = (mouse.x - hbar.x) / hbar.width * content_w - text.width / 2;
    if (is_cursor_over) {
        // The wheel scrolls the text, not the window; Shift: sideways
        GUI_CTX.temp->window_wheel_child = true;
        float wheel = GUI_GetWheel();
        if (shift)  doc->scroll_x -= wheel * cell.x * 8;
        else        doc->scroll_y -= wheel * cell.y * 3;
        if (CheckCollisionPointRec(mouse, text)) GUI_CTX.temp->cursor = EGUI_Cursor_Text;
    } else if (is_focused) {
        // Focused, the mouse elsewhere: the gamepad's stick
        doc->scroll_y -= GUI_TakeStickScroll() * cell.y * 3;
    }
    if (is_focused) GUI_FileEditorKeys(doc, page_lines);
    if (doc->ensure_visible) {
        GUI_FileEditorEnsureVisible(doc, text, cell);
        doc->ensure_visible = false;
    }
    doc->scroll_y = Clamp(doc->scroll_y, 0, fmaxf(0, content_h - text.height));
    doc->scroll_x = Clamp(doc->scroll_x, 0, fmaxf(0, content_w - text.width));

    // Draw
    int first   = (int)(doc->scroll_y / cell.y);
    int last    = (int)((doc->scroll_y + text.height) / cell.y) + 1;
    int current = GUI_DocLineOf(doc, doc->cursor);
    GUI_BeginControlScissor();
        DrawRectangleRec(shape, colors.bg_color_1);
        DrawRectangleRec((Rectangle){ inner.x, inner.y, gutter - cell.x / 2, inner.height }, colors.bg_color_2);
        GUI_DrawBorders(shape, colors.bg_color_2, colors.bg_color_0, border, false);
    EndScissorMode();
    bool clip_window = GUI_CTX.temp->window_current_id != GUI_NO_WIN && !GUI_CTX.temp->grid.force_overflow;
    BeginScissorModeRect(GUI_ControlShapeCut((Rectangle){ inner.x, text.y, gutter, text.height }, 0, scale, clip_window));
        for (int line = first; line <= last && line < doc->line_count; line++) {
            float y = text.y + line * cell.y - doc->scroll_y;
            const char *number = TextFormat("%*d", digits, line + 1);
            Color tint = line == current ? colors.tx_color_0 : colors.tx_color_1;
            GUI_FileEditorDrawSpan(number, strlen(number), inner.x + cell.x / 2, y, tint, font, text_scale);
        }
    EndScissorMode();
    BeginScissorModeRect(GUI_ControlShapeCut(text, 0, scale, clip_window));
        for (int line = first; line <= last && line < doc->line_count; line++) {
            float y = text.y + line * cell.y - doc->scroll_y;
            if (line == current && !GUI_DocHasSelection(doc))
                DrawRectangleRec((Rectangle){ text.x, y, text.width, cell.y }, ColorBrightness(colors.bg_color_1, 0.08f));
            GUI_FileEditorDrawLine(doc, line, text, y, cell, colors, font, text_scale);
        }
        // Caret: blinks, steady while typing
        bool blink_on = fmod(GetTime() - doc->blink, 1.0) < 0.5;
        if (is_focused && blink_on) {
            GUI_FontSetup *setup = GUI_GetFontSetup(font);
            float x = text.x + GUI_DocColumnOf(doc, doc->cursor) * cell.x - doc->scroll_x;
            float y = text.y + current * cell.y - doc->scroll_y;
            DrawRectangleRec((Rectangle){ x, y, setup->blink_size.x * text_scale, cell.y }, ColorAlpha(colors.tx_color_0, setup->blink_alpha));
        }
    EndScissorMode();
    GUI_BeginControlScissor();
        GUI_FileEditorScrollbar(vbar, doc->scroll_y, content_h, text.height, true, colors, border);
        GUI_FileEditorScrollbar(hbar, doc->scroll_x, content_w, text.width, false, colors, border);
        DrawRectangleRec((Rectangle){ vbar.x, hbar.y, bar, bar }, colors.bg_color_2);
    EndScissorMode();
    return disk;
}
// < TEXT AREA
#endif
// < SUBMODULE: FILE EDITOR
