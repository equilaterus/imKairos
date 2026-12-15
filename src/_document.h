#pragma once
#ifndef IDE_SYNTAX_HL
 #include "__core.h"
 #include "_highlight.h"
#endif
#include <time.h>

// > SUBMODULE: DOCUMENT
// The text of one file being edited (GUI_Document, owned by the caller), from
// Kairos Commander's editor. GUI_FileEditor draws and edits it.
//
// The text is one UTF-8 buffer with an index of line starts; positions are
// byte offsets. Every change goes through GUI_DocReplace, which records it
// for undo. The selection runs between `anchor` and `cursor`, in either order.
//
// Changes on disk (another program editing the file): GUI_DocPollDisk reloads
// a clean document as an undoable edit, and marks a dirty one as a conflict
// that the caller settles with GUI_DocReload (also undoable) or
// GUI_DocKeepMine. Only C and raylib file functions: a change within the
// second of the last one keeps the modification time, so a file changed in
// the last seconds is compared by its text.

// > INDEX
// File
bool        GUI_DocOpen(GUI_Document *doc, const char *path, char *error, int error_size);
void        GUI_DocClose(GUI_Document *doc);
bool        GUI_DocSave(GUI_Document *doc, char *error, int error_size);
EGUI_DocDisk GUI_DocPollDisk(GUI_Document *doc);
bool        GUI_DocReload(GUI_Document *doc);
void        GUI_DocKeepMine(GUI_Document *doc);
// Editing (all undoable)
void        GUI_DocReplace(GUI_Document *doc, size_t start, size_t end, const char *text, size_t length);
void        GUI_DocInsert(GUI_Document *doc, const char *text);
void        GUI_DocNewline(GUI_Document *doc);
void        GUI_DocTab(GUI_Document *doc, bool outdent);
void        GUI_DocBackspace(GUI_Document *doc, bool word);
void        GUI_DocDelete(GUI_Document *doc, bool word);
bool        GUI_DocUndo(GUI_Document *doc);
bool        GUI_DocRedo(GUI_Document *doc);
// Cursor and selection
void        GUI_DocMove(GUI_Document *doc, EGUI_DocMove move, bool select);
void        GUI_DocMoveLines(GUI_Document *doc, int lines, bool select);
void        GUI_DocSetCursor(GUI_Document *doc, size_t pos, bool select);
void        GUI_DocSelectAll(GUI_Document *doc);
void        GUI_DocSelectWord(GUI_Document *doc, size_t pos);
void        GUI_DocSelectLine(GUI_Document *doc, size_t pos);
bool        GUI_DocHasSelection(const GUI_Document *doc);
void        GUI_DocSelection(const GUI_Document *doc, size_t *start, size_t *end);
char       *GUI_DocCopySelection(const GUI_Document *doc);
bool        GUI_DocFind(GUI_Document *doc, const char *needle, bool forward, bool match_case);
int         GUI_DocCountMatches(const GUI_Document *doc, const char *needle, bool match_case);
// Lines and columns (columns count tabs to the next tab stop)
int         GUI_DocLineOf(const GUI_Document *doc, size_t pos);
size_t      GUI_DocLineStart(const GUI_Document *doc, int line);
size_t      GUI_DocLineEnd(const GUI_Document *doc, int line);
int         GUI_DocColumnOf(const GUI_Document *doc, size_t pos);
size_t      GUI_DocPosAt(const GUI_Document *doc, int line, int column);
int         GUI_DocSyntaxState(GUI_Document *doc, int line);

// > IMPLEMENTATION
#ifdef IMPLEMENT_ALL

// The editor's settings: the setup's, or the defines' without a GUI context
// (a document alone)
static GUI_EditorSettings GUI_DocSettings(void)
{
    return GUI_CTX.setup != NULL ? GUI_CTX.setup->editor : GUI_MakeEditorSettingsDefault();
}

static uint64_t GUI_DocHash(const void *bytes, size_t size)
{
    const unsigned char *data = bytes;
    uint64_t hash = UINT64_C(1469598103934665603);
    for (size_t i = 0; i < size; i++) {
        hash ^= data[i];
        hash *= UINT64_C(1099511628211);
    }
    return hash;
}

// > TEXT STORAGE
static bool GUI_DocReserve(GUI_Document *doc, size_t length)
{
    if (length + 1 <= doc->capacity) return true;
    size_t capacity = doc->capacity ? doc->capacity : 4096;
    while (capacity < length + 1) capacity *= 2;
    char *grown = realloc(doc->text, capacity);
    if (grown == NULL) return false;
    doc->text       = grown;
    doc->capacity   = capacity;
    return true;
}

static void GUI_DocIndexLines(GUI_Document *doc)
{
    int count = 1;
    for (size_t i = 0; i < doc->length; i++) count += doc->text[i] == '\n';
    if (count > doc->line_capacity) {
        int capacity = doc->line_capacity ? doc->line_capacity : 256;
        while (capacity < count) capacity *= 2;
        size_t *grown = realloc(doc->lines, (size_t)capacity * sizeof(size_t));
        if (grown == NULL) return;
        doc->lines          = grown;
        doc->line_capacity  = capacity;
    }
    int line = 0;
    doc->lines[line++] = 0;
    for (size_t i = 0; i < doc->length; i++)
        if (doc->text[i] == '\n') doc->lines[line++] = i + 1;
    doc->line_count = count;
}

// Replaces bytes without recording the change
static void GUI_DocRawReplace(GUI_Document *doc, size_t start, size_t end, const char *text, size_t length)
{
    if (start > doc->length) start = doc->length;
    if (end > doc->length) end = doc->length;
    if (end < start) end = start;
    size_t new_length = doc->length - (end - start) + length;
    if (!GUI_DocReserve(doc, new_length)) return;
    memmove(doc->text + start + length, doc->text + end, doc->length - end);
    memcpy(doc->text + start, text, length);
    doc->length = new_length;
    doc->text[doc->length] = '\0';
    GUI_DocIndexLines(doc);
    doc->version++;
    doc->dirty = GUI_DocHash(doc->text, doc->length) != doc->saved_hash;
}

static char *GUI_DocDuplicate(const char *text, size_t length)
{
    char *copy = malloc(length + 1);
    if (copy == NULL) return NULL;
    memcpy(copy, text, length);
    copy[length] = '\0';
    return copy;
}

static void GUI_DocFreeEdit(GUI_DocEdit *edit)
{
    free(edit->removed);
    free(edit->inserted);
    memset(edit, 0, sizeof(*edit));
}

static void GUI_DocClearRedo(GUI_Document *doc)
{
    for (int i = 0; i < doc->redo_count; i++) GUI_DocFreeEdit(&doc->redo[i]);
    doc->redo_count = 0;
}

static void GUI_DocPushUndo(GUI_Document *doc, GUI_DocEdit edit)
{
    if (doc->undo_count == GUI_DOC_UNDO_MAX) {
        GUI_DocFreeEdit(&doc->undo[0]);
        memmove(doc->undo, doc->undo + 1, (GUI_DOC_UNDO_MAX - 1) * sizeof(GUI_DocEdit));
        doc->undo_count--;
    }
    doc->undo[doc->undo_count++] = edit;
}
// < TEXT STORAGE

// > FILES
// The file's size with 64-bit offsets: long is 32 bits on Windows (x86 and
// x64), so ftell stops at 2 GiB there; on 64-bit Linux and macOS it is not
#if defined(_WIN32)
 #define GUI_DOC_FSEEK  _fseeki64
 #define GUI_DOC_FTELL  _ftelli64
#else
 #define GUI_DOC_FSEEK  fseek
 #define GUI_DOC_FTELL  ftell
#endif

// Reads a text file: \r\n becomes \n, a file with NUL bytes is binary
static char *GUI_DocReadFile(const char *path, size_t *length, bool *crlf, char *error, int error_size)
{
    if (!FileExists(path) || !IsPathFile(path)) {
        snprintf(error, (size_t)error_size, FileExists(path) ? "Not a regular file" : "No such file");
        return NULL;
    }
    FILE *file = fopen(path, "rb");
    if (file == NULL) { snprintf(error, (size_t)error_size, "Cannot open the file"); return NULL; }
    long long size = GUI_DOC_FSEEK(file, 0, SEEK_END) == 0 ? (long long)GUI_DOC_FTELL(file) : -1;
    if (size < 0 || GUI_DOC_FSEEK(file, 0, SEEK_SET) != 0) {
        snprintf(error, (size_t)error_size, "Cannot read the file");
        fclose(file);
        return NULL;
    }
    int max_mib = GUI_DocSettings().max_file_mib;
    if (size > (long long)max_mib * 1024 * 1024) {
        snprintf(error, (size_t)error_size, "File too large (over %d MiB)", max_mib);
        fclose(file);
        return NULL;
    }
    // A 32-bit program cannot hold more than its address space
    char *text  = (unsigned long long)size < SIZE_MAX ? malloc((size_t)size + 1) : NULL;
    if (text == NULL) { fclose(file); snprintf(error, (size_t)error_size, "Out of memory"); return NULL; }
    size_t used = fread(text, 1, (size_t)size, file);
    fclose(file);
    if (memchr(text, '\0', used) != NULL) {
        free(text);
        snprintf(error, (size_t)error_size, "Binary file");
        return NULL;
    }
    *crlf = false;
    size_t out = 0;
    for (size_t i = 0; i < used; i++) {
        if (text[i] == '\r' && i + 1 < used && text[i + 1] == '\n') { *crlf = true; continue; }
        text[out++] = text[i];
    }
    text[out] = '\0';
    *length = out;
    return text;
}

// Remembers the file as it is on disk now, holding `text` (as read: \n)
static void GUI_DocTookDisk(GUI_Document *doc, const char *text, size_t length)
{
    doc->disk_time  = GetFileModTime(doc->path);
    doc->disk_size  = GetFileLength(doc->path);
    doc->disk_hash  = GUI_DocHash(text, length);
    doc->missing    = false;
}

static bool GUI_DocDetectTabs(const GUI_Document *doc)
{
    const char *name = GetFileName(doc->path);
    if (strcmp(name, "Makefile") == 0 || strcmp(name, "makefile") == 0 || strstr(name, ".mk") != NULL)
        return true;
    int tabs = 0, spaces = 0;
    for (int i = 0; i < doc->line_count; i++) {
        char c = doc->text[doc->lines[i]];
        tabs    += c == '\t';
        spaces  += c == ' ';
    }
    return tabs > spaces;
}

bool GUI_DocOpen(GUI_Document *doc, const char *path, char *error, int error_size)
{
    size_t length;
    bool crlf;
    char *text = GUI_DocReadFile(path, &length, &crlf, error, error_size);
    if (text == NULL) return false;
    memset(doc, 0, sizeof(*doc));
    snprintf(doc->path, sizeof(doc->path), "%s", path);
    doc->text           = text;
    doc->length         = length;
    doc->capacity       = length + 1;
    doc->crlf           = crlf;
    doc->goal_column    = -1;
    doc->lang           = GUI_LangForPath(path);
    doc->saved_hash     = GUI_DocHash(text, length);
    doc->version        = 1;
    doc->disk_polled    = GetTime();
    GUI_DocTookDisk(doc, text, length);
    GUI_DocIndexLines(doc);
    doc->use_tabs       = GUI_DocDetectTabs(doc);
    return true;
}

void GUI_DocClose(GUI_Document *doc)
{
    for (int i = 0; i < doc->undo_count; i++) GUI_DocFreeEdit(&doc->undo[i]);
    GUI_DocClearRedo(doc);
    free(doc->text);
    free(doc->lines);
    free(doc->line_state);
    memset(doc, 0, sizeof(*doc));
}

// Writes the text to `path` (\r\n line ends if the file had them)
static bool GUI_DocWrite(const GUI_Document *doc, const char *path)
{
    FILE *file = fopen(path, "wb");
    if (file == NULL) return false;
    bool ok = true;
    size_t start = 0;
    for (size_t i = 0; ok && i <= doc->length; i++) {
        bool line_end = i == doc->length || (doc->crlf && doc->text[i] == '\n');
        if (!line_end) continue;
        size_t length = i - start;
        ok = fwrite(doc->text + start, 1, length, file) == length;
        if (ok && i < doc->length) ok = fwrite("\r\n", 1, 2, file) == 2;
        start = i + 1;
    }
    if (fflush(file) != 0) ok = false;
    if (fclose(file) != 0) ok = false;
    return ok;
}

// Writes a copy beside the file first, then the file itself, in place (a
// link stays a link, the file keeps its mode), and removes the copy: if
// writing the file fails, the copy keeps the text
bool GUI_DocSave(GUI_Document *doc, char *error, int error_size)
{
    char copy[GUI_DOC_PATH_MAX + 32];
    snprintf(copy, sizeof(copy), "%s.saving~", doc->path);
    if (!GUI_DocWrite(doc, copy)) {
        remove(copy);
        snprintf(error, (size_t)error_size, "Cannot write beside the file");
        return false;
    }
    if (!GUI_DocWrite(doc, doc->path)) {
        snprintf(error, (size_t)error_size, "Cannot write the file: the text is in %s", GetFileName(copy));
        return false;
    }
    remove(copy);
    GUI_DocTookDisk(doc, doc->text, doc->length);
    doc->saved_hash = doc->disk_hash;
    doc->dirty      = false;
    doc->conflict   = false;
    return true;
}

// Replaces the whole text with the disk's, as one undoable edit, keeping the
// cursor on the same line and column
static void GUI_DocTakeDisk(GUI_Document *doc, char *text, size_t length)
{
    int line    = GUI_DocLineOf(doc, doc->cursor);
    int column  = GUI_DocColumnOf(doc, doc->cursor);
    doc->coalesce = false;
    GUI_DocReplace(doc, 0, doc->length, text, length);
    doc->coalesce       = false;
    doc->saved_hash     = GUI_DocHash(doc->text, doc->length);
    doc->dirty          = false;
    doc->conflict       = false;
    GUI_DocTookDisk(doc, text, length);
    if (line >= doc->line_count) line = doc->line_count - 1;
    doc->cursor = doc->anchor = GUI_DocPosAt(doc, line, column);
    free(text);
}

EGUI_DocDisk GUI_DocPollDisk(GUI_Document *doc)
{
    if (!FileExists(doc->path)) {
        if (doc->missing) return EGUI_DocDisk_Same;
        doc->missing = true;
        return EGUI_DocDisk_Deleted;
    }
    long modified   = GetFileModTime(doc->path);
    bool recent     = (long)time(NULL) - modified <= 2;    // Maybe changed again within its second
    if (!doc->missing && !recent && modified == doc->disk_time && GetFileLength(doc->path) == doc->disk_size)
        return EGUI_DocDisk_Same;

    char error[128];
    size_t length;
    bool crlf;
    char *text = GUI_DocReadFile(doc->path, &length, &crlf, error, sizeof(error));
    if (text == NULL) return EGUI_DocDisk_Same;
    bool was_missing    = doc->missing;
    uint64_t hash       = GUI_DocHash(text, length);
    if (hash == doc->disk_hash && !was_missing) {
        // The same file (touched): nothing to reload
        GUI_DocTookDisk(doc, text, length);
        free(text);
        return EGUI_DocDisk_Same;
    }
    if (hash == GUI_DocHash(doc->text, doc->length)) {
        // The disk now has this text (saved elsewhere, or back from deleted)
        GUI_DocTookDisk(doc, text, length);
        doc->saved_hash = hash;
        doc->dirty      = false;
        doc->conflict   = false;
        free(text);
        return EGUI_DocDisk_Same;
    }
    if (!doc->dirty) {
        doc->crlf = crlf;
        GUI_DocTakeDisk(doc, text, length);
        return EGUI_DocDisk_Reloaded;
    }
    GUI_DocTookDisk(doc, text, length);
    free(text);
    bool was_conflict = doc->conflict;
    doc->conflict = true;
    return was_conflict ? EGUI_DocDisk_Same : EGUI_DocDisk_Conflict;
}

// Takes the disk's text; the unsaved text stays one undo away
bool GUI_DocReload(GUI_Document *doc)
{
    char error[128];
    size_t length;
    bool crlf;
    char *text = GUI_DocReadFile(doc->path, &length, &crlf, error, sizeof(error));
    if (text == NULL) return false;
    doc->crlf = crlf;
    GUI_DocTakeDisk(doc, text, length);
    return true;
}

// Keeps the unsaved text: the next save writes it over the disk's
void GUI_DocKeepMine(GUI_Document *doc)
{
    doc->conflict = false;
}
// < FILES

// > LINES AND COLUMNS
int GUI_DocLineOf(const GUI_Document *doc, size_t pos)
{
    int low = 0, high = doc->line_count - 1;
    while (low < high) {
        int middle = (low + high + 1) / 2;
        if (doc->lines[middle] <= pos) low = middle;
        else high = middle - 1;
    }
    return low;
}

size_t GUI_DocLineStart(const GUI_Document *doc, int line)
{
    if (line <= 0) return 0;
    if (line >= doc->line_count) return doc->length;
    return doc->lines[line];
}

size_t GUI_DocLineEnd(const GUI_Document *doc, int line)
{
    if (line < 0) return 0;
    if (line + 1 >= doc->line_count) return doc->length;
    return doc->lines[line + 1] - 1;
}

static size_t GUI_DocNextChar(const GUI_Document *doc, size_t pos)
{
    if (pos >= doc->length) return doc->length;
    pos++;
    while (pos < doc->length && GUI_Utf8IsContinuation(doc->text[pos])) pos++;
    return pos;
}

static size_t GUI_DocPrevChar(const GUI_Document *doc, size_t pos)
{
    if (pos == 0) return 0;
    pos--;
    while (pos > 0 && GUI_Utf8IsContinuation(doc->text[pos])) pos--;
    return pos;
}

static int GUI_DocNextColumn(char c, int column)
{
    return c == '\t' ? (column / GUI_DocSettings().tab_width + 1) * GUI_DocSettings().tab_width : column + 1;
}

int GUI_DocColumnOf(const GUI_Document *doc, size_t pos)
{
    size_t i = GUI_DocLineStart(doc, GUI_DocLineOf(doc, pos));
    int column = 0;
    while (i < pos && i < doc->length) {
        column  = GUI_DocNextColumn(doc->text[i], column);
        i       = GUI_DocNextChar(doc, i);
    }
    return column;
}

// The position on `line` nearest to `column`
size_t GUI_DocPosAt(const GUI_Document *doc, int line, int column)
{
    if (line < 0) return 0;
    if (line >= doc->line_count) return doc->length;
    size_t i    = GUI_DocLineStart(doc, line);
    size_t end  = GUI_DocLineEnd(doc, line);
    int current = 0;
    while (i < end) {
        int next = GUI_DocNextColumn(doc->text[i], current);
        if (column < next) return (column - current) * 2 < next - current ? i : GUI_DocNextChar(doc, i);
        current = next;
        i = GUI_DocNextChar(doc, i);
    }
    return end;
}

// The state line `line` starts in (GUI_HighlightLine), for all the lines
// once per version of the text
int GUI_DocSyntaxState(GUI_Document *doc, int line)
{
    if (doc->line_state_version != doc->version || doc->line_state == NULL) {
        unsigned char *states = realloc(doc->line_state, (size_t)doc->line_count + 1);
        if (states == NULL) return GUI_SYNTAX_NORMAL;
        doc->line_state = states;
        int state = GUI_SYNTAX_NORMAL;
        for (int i = 0; i < doc->line_count; i++) {
            states[i] = (unsigned char)state;
            size_t start = GUI_DocLineStart(doc, i);
            state = GUI_HighlightLine(doc->lang, doc->text + start, (int)(GUI_DocLineEnd(doc, i) - start), state, NULL);
        }
        doc->line_state_version = doc->version;
    }
    return line >= 0 && line < doc->line_count ? doc->line_state[line] : GUI_SYNTAX_NORMAL;
}
// < LINES AND COLUMNS

// > EDITING
void GUI_DocReplace(GUI_Document *doc, size_t start, size_t end, const char *text, size_t length)
{
    if (start > end) { size_t swap = start; start = end; end = swap; }
    if (end > doc->length) end = doc->length;
    if (start == end && length == 0) return;
    double now          = GetTime();
    GUI_DocEdit *last   = doc->undo_count > 0 ? &doc->undo[doc->undo_count - 1] : NULL;
    bool typing = start == end && length == 1 && text[0] != '\n' && text[0] != ' ';
    bool join   = typing && doc->coalesce && last != NULL && last->removed_length == 0 &&
                  start == last->pos + last->inserted_length && now - last->time < GUI_DocSettings().undo_coalesce;
    if (join) {
        char *grown = realloc(last->inserted, last->inserted_length + 2);
        if (grown != NULL) {
            grown[last->inserted_length++] = text[0];
            grown[last->inserted_length] = '\0';
            last->inserted  = grown;
            last->time      = now;
        }
    } else {
        GUI_DocEdit edit = {
            .pos                = start,
            .removed            = GUI_DocDuplicate(doc->text + start, end - start),
            .removed_length     = end - start,
            .inserted           = GUI_DocDuplicate(text, length),
            .inserted_length    = length,
            .cursor_before      = doc->cursor,
            .anchor_before      = doc->anchor,
            .time               = now,
        };
        GUI_DocPushUndo(doc, edit);
    }
    GUI_DocClearRedo(doc);
    GUI_DocRawReplace(doc, start, end, text, length);
    doc->cursor = doc->anchor = start + length;
    doc->goal_column    = -1;
    doc->coalesce       = typing || (length == 1 && text[0] == ' ');
}

void GUI_DocInsert(GUI_Document *doc, const char *text)
{
    size_t start, end;
    GUI_DocSelection(doc, &start, &end);
    GUI_DocReplace(doc, start, end, text, strlen(text));
}

// New line with the indentation of the current one, one level more after {
void GUI_DocNewline(GUI_Document *doc)
{
    size_t start, end;
    GUI_DocSelection(doc, &start, &end);
    size_t line_start = GUI_DocLineStart(doc, GUI_DocLineOf(doc, start));
    char text[256] = "\n";
    size_t length = 1;
    for (size_t i = line_start; i < start && length < sizeof(text) - 8; i++) {
        if (doc->text[i] != ' ' && doc->text[i] != '\t') break;
        text[length++] = doc->text[i];
    }
    size_t before = start;
    while (before > line_start && doc->text[before - 1] == ' ') before--;
    if (before > line_start && doc->text[before - 1] == '{') {
        if (doc->use_tabs) text[length++] = '\t';
        else for (int i = 0; i < GUI_DocSettings().tab_width; i++) text[length++] = ' ';
    }
    GUI_DocReplace(doc, start, end, text, length);
}

// Tab indents: at the cursor, or every selected line; Shift+Tab outdents
void GUI_DocTab(GUI_Document *doc, bool outdent)
{
    size_t start, end;
    GUI_DocSelection(doc, &start, &end);
    int first = GUI_DocLineOf(doc, start);
    int last  = GUI_DocLineOf(doc, end);
    if (last > first && end == GUI_DocLineStart(doc, last)) last--;
    if (!outdent && first == last && (start == end || GUI_DocLineOf(doc, end) == first)) {
        if (doc->use_tabs) { GUI_DocReplace(doc, start, end, "\t", 1); return; }
        int column  = GUI_DocColumnOf(doc, start);
        int spaces  = GUI_DocSettings().tab_width - column % GUI_DocSettings().tab_width;
        GUI_DocReplace(doc, start, end, "        ", (size_t)spaces);
        return;
    }
    // Rebuild the block of lines with one level more or less
    size_t block_start  = GUI_DocLineStart(doc, first);
    size_t block_end    = GUI_DocLineEnd(doc, last);
    size_t capacity     = (block_end - block_start) + (size_t)(last - first + 1) * GUI_DocSettings().tab_width + 1;
    char *block         = malloc(capacity);
    size_t length       = 0;
    if (block == NULL) return;
    for (int line = first; line <= last; line++) {
        size_t i = GUI_DocLineStart(doc, line), line_end = GUI_DocLineEnd(doc, line);
        if (outdent) {
            if (i < line_end && doc->text[i] == '\t') i++;
            else for (int n = 0; n < GUI_DocSettings().tab_width && i < line_end && doc->text[i] == ' '; n++) i++;
        } else if (i < line_end) {
            if (doc->use_tabs) block[length++] = '\t';
            else for (int n = 0; n < GUI_DocSettings().tab_width; n++) block[length++] = ' ';
        }
        memcpy(block + length, doc->text + i, line_end - i);
        length += line_end - i;
        if (line < last) block[length++] = '\n';
    }
    doc->coalesce = false;
    GUI_DocReplace(doc, block_start, block_end, block, length);
    free(block);
    doc->anchor = block_start;
    doc->cursor = block_start + length;
}

static bool GUI_DocWordChar(char c) { return isalnum((unsigned char)c) || c == '_' || ((unsigned char)c & 0x80); }

static size_t GUI_DocWordLeft(const GUI_Document *doc, size_t pos)
{
    while (pos > 0 && isspace((unsigned char)doc->text[pos - 1])) pos--;
    if (pos > 0 && GUI_DocWordChar(doc->text[pos - 1]))
        while (pos > 0 && GUI_DocWordChar(doc->text[pos - 1])) pos--;
    else if (pos > 0)
        pos = GUI_DocPrevChar(doc, pos);
    return pos;
}

static size_t GUI_DocWordRight(const GUI_Document *doc, size_t pos)
{
    if (pos < doc->length && GUI_DocWordChar(doc->text[pos]))
        while (pos < doc->length && GUI_DocWordChar(doc->text[pos])) pos++;
    else if (pos < doc->length && !isspace((unsigned char)doc->text[pos]))
        pos = GUI_DocNextChar(doc, pos);
    while (pos < doc->length && doc->text[pos] != '\n' && isspace((unsigned char)doc->text[pos])) pos++;
    return pos;
}

void GUI_DocBackspace(GUI_Document *doc, bool word)
{
    size_t start, end;
    GUI_DocSelection(doc, &start, &end);
    if (start != end) { GUI_DocReplace(doc, start, end, "", 0); return; }
    if (start == 0) return;
    size_t from = word ? GUI_DocWordLeft(doc, start) : GUI_DocPrevChar(doc, start);
    // In the indentation, back to the previous tab stop
    size_t line_start = GUI_DocLineStart(doc, GUI_DocLineOf(doc, start));
    bool indentation = !word && !doc->use_tabs && start > line_start;
    for (size_t i = line_start; indentation && i < start; i++) indentation = doc->text[i] == ' ';
    if (indentation) {
        int column = GUI_DocColumnOf(doc, start);
        int spaces = column % GUI_DocSettings().tab_width ? column % GUI_DocSettings().tab_width : GUI_DocSettings().tab_width;
        from = start - (size_t)spaces;
    }
    doc->coalesce = false;
    GUI_DocReplace(doc, from, start, "", 0);
}

void GUI_DocDelete(GUI_Document *doc, bool word)
{
    size_t start, end;
    GUI_DocSelection(doc, &start, &end);
    if (start != end) { GUI_DocReplace(doc, start, end, "", 0); return; }
    if (start >= doc->length) return;
    size_t to = word ? GUI_DocWordRight(doc, start) : GUI_DocNextChar(doc, start);
    doc->coalesce = false;
    GUI_DocReplace(doc, start, to, "", 0);
}

bool GUI_DocUndo(GUI_Document *doc)
{
    if (doc->undo_count == 0) return false;
    GUI_DocEdit edit = doc->undo[--doc->undo_count];
    GUI_DocRawReplace(doc, edit.pos, edit.pos + edit.inserted_length, edit.removed, edit.removed_length);
    doc->cursor         = edit.cursor_before;
    doc->anchor         = edit.anchor_before;
    if (doc->cursor > doc->length) doc->cursor = doc->length;
    if (doc->anchor > doc->length) doc->anchor = doc->length;
    doc->coalesce       = false;
    doc->goal_column    = -1;
    if (doc->redo_count == GUI_DOC_UNDO_MAX) GUI_DocFreeEdit(&doc->redo[--doc->redo_count]);
    doc->redo[doc->redo_count++] = edit;
    return true;
}

bool GUI_DocRedo(GUI_Document *doc)
{
    if (doc->redo_count == 0) return false;
    GUI_DocEdit edit = doc->redo[--doc->redo_count];
    GUI_DocRawReplace(doc, edit.pos, edit.pos + edit.removed_length, edit.inserted, edit.inserted_length);
    doc->cursor = doc->anchor = edit.pos + edit.inserted_length;
    doc->coalesce       = false;
    doc->goal_column    = -1;
    GUI_DocPushUndo(doc, edit);
    return true;
}
// < EDITING

// > CURSOR AND SELECTION
bool GUI_DocHasSelection(const GUI_Document *doc)
{
    return doc->cursor != doc->anchor;
}

void GUI_DocSelection(const GUI_Document *doc, size_t *start, size_t *end)
{
    *start  = doc->cursor < doc->anchor ? doc->cursor : doc->anchor;
    *end    = doc->cursor < doc->anchor ? doc->anchor : doc->cursor;
}

// The selected text, to free
char *GUI_DocCopySelection(const GUI_Document *doc)
{
    size_t start, end;
    GUI_DocSelection(doc, &start, &end);
    return GUI_DocDuplicate(doc->text + start, end - start);
}

void GUI_DocSetCursor(GUI_Document *doc, size_t pos, bool select)
{
    doc->cursor = pos > doc->length ? doc->length : pos;
    if (!select) doc->anchor = doc->cursor;
    doc->coalesce       = false;
    doc->goal_column    = -1;
}

void GUI_DocMoveLines(GUI_Document *doc, int lines, bool select)
{
    int line = GUI_DocLineOf(doc, doc->cursor);
    if (doc->goal_column < 0) doc->goal_column = GUI_DocColumnOf(doc, doc->cursor);
    int goal    = doc->goal_column;
    int target  = line + lines;
    size_t pos;
    if (target < 0)                     pos = 0;
    else if (target >= doc->line_count) pos = doc->length;
    else                                pos = GUI_DocPosAt(doc, target, goal);
    doc->cursor = pos;
    if (!select) doc->anchor = pos;
    doc->coalesce       = false;
    doc->goal_column    = goal;
}

void GUI_DocMove(GUI_Document *doc, EGUI_DocMove move, bool select)
{
    size_t start, end, pos = doc->cursor;
    GUI_DocSelection(doc, &start, &end);
    int line = GUI_DocLineOf(doc, pos);
    switch (move) {
    case EGUI_DocMove_Up:           GUI_DocMoveLines(doc, -1, select); return;
    case EGUI_DocMove_Down:         GUI_DocMoveLines(doc, 1, select); return;
    case EGUI_DocMove_Left:         pos = start != end && !select ? start : GUI_DocPrevChar(doc, pos); break;
    case EGUI_DocMove_Right:        pos = start != end && !select ? end : GUI_DocNextChar(doc, pos); break;
    case EGUI_DocMove_WordLeft:     pos = GUI_DocWordLeft(doc, pos); break;
    case EGUI_DocMove_WordRight:    pos = GUI_DocWordRight(doc, pos); break;
    case EGUI_DocMove_LineEnd:      pos = GUI_DocLineEnd(doc, line); break;
    case EGUI_DocMove_DocStart:     pos = 0; break;
    case EGUI_DocMove_DocEnd:       pos = doc->length; break;
    case EGUI_DocMove_LineStart: {
        size_t line_start = GUI_DocLineStart(doc, line), first = line_start;
        while (first < GUI_DocLineEnd(doc, line) && (doc->text[first] == ' ' || doc->text[first] == '\t')) first++;
        pos = pos == first ? line_start : first;
    } break;
    }
    GUI_DocSetCursor(doc, pos, select);
}

void GUI_DocSelectAll(GUI_Document *doc)
{
    doc->anchor = 0;
    doc->cursor = doc->length;
}

void GUI_DocSelectWord(GUI_Document *doc, size_t pos)
{
    size_t start = pos, end = pos;
    while (start > 0 && GUI_DocWordChar(doc->text[start - 1])) start--;
    while (end < doc->length && GUI_DocWordChar(doc->text[end])) end++;
    if (start == end && end < doc->length && doc->text[end] != '\n') end = GUI_DocNextChar(doc, end);
    doc->anchor = start;
    doc->cursor = end;
}

void GUI_DocSelectLine(GUI_Document *doc, size_t pos)
{
    int line = GUI_DocLineOf(doc, pos);
    doc->anchor = GUI_DocLineStart(doc, line);
    doc->cursor = line + 1 < doc->line_count ? GUI_DocLineStart(doc, line + 1) : doc->length;
}

static bool GUI_DocMatchAt(const GUI_Document *doc, size_t pos, const char *needle, size_t length, bool match_case)
{
    if (pos + length > doc->length) return false;
    if (match_case) return memcmp(doc->text + pos, needle, length) == 0;
    for (size_t i = 0; i < length; i++)
        if (tolower((unsigned char)doc->text[pos + i]) != tolower((unsigned char)needle[i])) return false;
    return true;
}

// Selects the next (or previous) match from the selection, wrapping around
bool GUI_DocFind(GUI_Document *doc, const char *needle, bool forward, bool match_case)
{
    size_t length = strlen(needle), start, end;
    if (length == 0 || length > doc->length) return false;
    GUI_DocSelection(doc, &start, &end);
    size_t last     = doc->length - length;
    size_t count    = last + 1;
    // Forward from the selection's start (past it when it is a match),
    // backward from the position before it
    size_t origin   = forward ? start + (start != end) : start + count - 1;
    for (size_t step = 0; step < count; step++) {
        size_t pos = forward ? (origin + step) % count : (origin + count - step % count) % count;
        if (GUI_DocMatchAt(doc, pos, needle, length, match_case)) {
            doc->anchor         = pos;
            doc->cursor         = pos + length;
            doc->goal_column    = -1;
            doc->coalesce       = false;
            return true;
        }
    }
    return false;
}

int GUI_DocCountMatches(const GUI_Document *doc, const char *needle, bool match_case)
{
    size_t length = strlen(needle);
    int count = 0;
    if (length == 0) return 0;
    for (size_t pos = 0; pos + length <= doc->length; pos++) {
        if (GUI_DocMatchAt(doc, pos, needle, length, match_case)) {
            count++;
            pos += length - 1;
        }
    }
    return count;
}
// < CURSOR AND SELECTION
#endif
// < SUBMODULE: DOCUMENT
