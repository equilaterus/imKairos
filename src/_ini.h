#pragma once
#ifndef IDE_SYNTAX_HL
 #include "__core.h"
#endif


// > SUBMODULE: INI
// INI files as `simpler`'s (src/ini.c, commit 644a19f; task 21-A):
// `[section]`, `key=value`, `;` and `#` comments, on their own line or at the
// end of one (after a space or a tab: `x=0.25  ; a comment`). Keys and values
// are trimmed; values are literal (no quotes, no escapes). Any other line
// makes the file unreadable. The document keeps every line it read, and the
// comments at their ends, so saving it keeps comments and unknown keys.
// > INDEX
void            GUI_IniInit(GUI_Ini *ini);
void            GUI_IniFree(GUI_Ini *ini);
bool            GUI_IniParse(GUI_Ini *ini, const char *text, char *error, int error_size);
bool            GUI_IniLoad(GUI_Ini *ini, const char *path, char *error, int error_size);
bool            GUI_IniLoadOrEmpty(GUI_Ini *ini, const char *path, char *error, int error_size);
char           *GUI_IniSerialize(const GUI_Ini *ini);
bool            GUI_IniSave(const GUI_Ini *ini, const char *path);
const char     *GUI_IniGet(const GUI_Ini *ini, const char *section, const char *key);
const char     *GUI_IniGetOr(const GUI_Ini *ini, const char *section, const char *key, const char *fallback);
bool            GUI_IniGetInt64(const GUI_Ini *ini, const char *section, const char *key, int64_t *out);
bool            GUI_IniHasSection(const GUI_Ini *ini, const char *section);
void            GUI_IniEnsureSection(GUI_Ini *ini, const char *section);
void            GUI_IniSet(GUI_Ini *ini, const char *section, const char *key, const char *value);
void            GUI_IniSetInt64(GUI_Ini *ini, const char *section, const char *key, int64_t value);
void            GUI_IniRemove(GUI_Ini *ini, const char *section, const char *key);
void            GUI_IniClearSection(GUI_Ini *ini, const char *section);
void            GUI_IniRemoveSection(GUI_Ini *ini, const char *section);


// > IMPLEMENTATION
#ifdef IMPLEMENT_ALL

// > LIFETIME
void GUI_IniInit(GUI_Ini *ini)
{
    ini->lines = NULL;
    ini->count = 0;
    ini->cap   = 0;
}

static char *GUI_IniDup(const char *text)
{
    if (text == NULL) return NULL;
    size_t size = strlen(text) + 1;
    char *copy  = malloc(size);
    memcpy(copy, text, size);
    return copy;
}

static char *GUI_IniTrim(char *text)
{
    while (isspace((unsigned char)*text)) text++;
    char *end = text + strlen(text);
    while (end > text && isspace((unsigned char)end[-1])) end--;
    *end = '\0';
    return text;
}

static void GUI_IniFreeLine(GUI_IniLine *line)
{
    free(line->section);
    free(line->key);
    free(line->value);
    free(line->text);
    free(line->comment);
}

void GUI_IniFree(GUI_Ini *ini)
{
    for (int i = 0; i < ini->count; i++) GUI_IniFreeLine(&ini->lines[i]);
    free(ini->lines);
    GUI_IniInit(ini);
}

static GUI_IniLine *GUI_IniInsertLine(GUI_Ini *ini, int index, EGUI_IniLine type, const char *section)
{
    if (ini->count == ini->cap) {
        ini->cap    = ini->cap > 0 ? ini->cap * 2 : 16;
        ini->lines  = realloc(ini->lines, (size_t)ini->cap * sizeof(GUI_IniLine));
    }
    memmove(&ini->lines[index + 1], &ini->lines[index], (size_t)(ini->count - index) * sizeof(GUI_IniLine));
    ini->count++;
    GUI_IniLine *line   = &ini->lines[index];
    *line               = (GUI_IniLine){ 0 };
    line->type          = type;
    line->section       = GUI_IniDup(section);
    return line;
}

static void GUI_IniRemoveLine(GUI_Ini *ini, int index)
{
    GUI_IniFreeLine(&ini->lines[index]);
    memmove(&ini->lines[index], &ini->lines[index + 1], (size_t)(ini->count - index - 1) * sizeof(GUI_IniLine));
    ini->count--;
}
// < LIFETIME

// > PARSE
// Cuts the comment at the end of `text` (a `;` or `#` after a space or a
// tab) and returns it with the spaces before it, as written; NULL if none
static char *GUI_IniCutComment(char *text)
{
    for (char *c = text; *c != '\0'; c++) {
        if ((*c != ';' && *c != '#') || c == text || (c[-1] != ' ' && c[-1] != '\t')) continue;
        char *start = c;
        while (start > text && (start[-1] == ' ' || start[-1] == '\t')) start--;
        char *comment = GUI_IniDup(start);
        *start = '\0';
        return comment;
    }
    return NULL;
}

// Adds the lines of `text` to `ini`; false, with the line in `error`, at the
// first line that is not blank, a comment, a `[section]` or `key=value`
bool GUI_IniParse(GUI_Ini *ini, const char *text, char *error, int error_size)
{
    char *copy          = GUI_IniDup(text);
    char section[256]   = "";
    int line_number     = 0;
    bool ok             = true;

    char *cursor = copy;
    while (*cursor != '\0' && ok) {
        char *end   = strchr(cursor, '\n');
        char *next  = end != NULL ? end + 1 : cursor + strlen(cursor);
        if (end != NULL) *end = '\0';
        line_number++;

        char *raw = GUI_IniTrim(cursor);
        if (raw[0] == '\0') {
            GUI_IniInsertLine(ini, ini->count, EGUI_IniLine_Blank, section);
        } else if (raw[0] == ';' || raw[0] == '#') {
            GUI_IniInsertLine(ini, ini->count, EGUI_IniLine_Comment, section)->text = GUI_IniDup(raw);
        } else if (raw[0] == '[') {
            char *close     = strchr(raw, ']');
            char *comment   = close != NULL ? GUI_IniCutComment(close + 1) : NULL;
            if (close == NULL || close[1] != '\0') {
                snprintf(error, (size_t)error_size, close == NULL ? "line %d: section header without ']'"
                    : "line %d: text after the section header", line_number);
                free(comment);
                ok = false;
                break;
            }
            *close = '\0';
            snprintf(section, sizeof(section), "%s", GUI_IniTrim(raw + 1));
            GUI_IniLine *line   = GUI_IniInsertLine(ini, ini->count, EGUI_IniLine_Section, section);
            line->text          = GUI_IniDup(section);
            line->comment       = comment;
        } else {
            char *equals = strchr(raw, '=');
            if (equals == NULL) {
                snprintf(error, (size_t)error_size, "line %d: expected key=value, got '%s'", line_number, raw);
                ok = false;
                break;
            }
            *equals = '\0';
            GUI_IniLine *line   = GUI_IniInsertLine(ini, ini->count, EGUI_IniLine_Pair, section);
            line->comment       = GUI_IniCutComment(equals + 1);
            line->key           = GUI_IniDup(GUI_IniTrim(raw));
            line->value         = GUI_IniDup(GUI_IniTrim(equals + 1));
        }
        cursor = next;
    }
    free(copy);
    return ok;
}

// Reads the file at `path`; false if it cannot be read or parsed (`ini` is
// then empty)
bool GUI_IniLoad(GUI_Ini *ini, const char *path, char *error, int error_size)
{
    GUI_IniInit(ini);
    char *text = FileExists(path) ? LoadFileText(path) : NULL;
    if (text == NULL) {
        snprintf(error, (size_t)error_size, "%s: cannot be read", path);
        return false;
    }
    char reason[256] = "";
    bool ok = GUI_IniParse(ini, text, reason, sizeof(reason));
    UnloadFileText(text);
    if (!ok) {
        snprintf(error, (size_t)error_size, "%s: %s", path, reason);
        GUI_IniFree(ini);
    }
    return ok;
}

// As GUI_IniLoad, but a missing file is an empty document, not an error
bool GUI_IniLoadOrEmpty(GUI_Ini *ini, const char *path, char *error, int error_size)
{
    if (!FileExists(path)) {
        GUI_IniInit(ini);
        return true;
    }
    return GUI_IniLoad(ini, path, error, error_size);
}
// < PARSE

// > SERIALIZE
// The document as text, a line each (`key=value`, the comments as read);
// the caller frees it
char *GUI_IniSerialize(const GUI_Ini *ini)
{
    size_t cap  = 1024;
    size_t used = 0;
    char *out   = malloc(cap);
    out[0]      = '\0';

    for (int i = 0; i < ini->count; i++) {
        const GUI_IniLine *line = &ini->lines[i];
        const char *comment     = line->comment != NULL ? line->comment : "";
        char piece[4096];
        switch (line->type) {
        case EGUI_IniLine_Blank:    snprintf(piece, sizeof(piece), "\n"); break;
        case EGUI_IniLine_Comment:  snprintf(piece, sizeof(piece), "%s\n", line->text); break;
        case EGUI_IniLine_Section:  snprintf(piece, sizeof(piece), "[%s]%s\n", line->text, comment); break;
        case EGUI_IniLine_Pair:     snprintf(piece, sizeof(piece), "%s=%s%s\n", line->key, line->value, comment); break;
        }
        size_t length = strlen(piece);
        while (used + length + 1 > cap) { cap *= 2; out = realloc(out, cap); }
        memcpy(out + used, piece, length + 1);
        used += length;
    }
    return out;
}

// Writes the document to `path` through a temporary file, so a failed write
// leaves the old file whole
bool GUI_IniSave(const GUI_Ini *ini, const char *path)
{
    char *text  = GUI_IniSerialize(ini);
    const char *temp_path = TextFormat("%s.tmp", path);
    FILE *file  = fopen(temp_path, "wb");
    bool ok     = file != NULL && fwrite(text, 1, strlen(text), file) == strlen(text);
    if (file != NULL) ok = fclose(file) == 0 && ok;
    free(text);
    if (ok && rename(temp_path, path) != 0) {
        remove(path);   // Windows does not rename over an existing file
        ok = rename(temp_path, path) == 0;
    }
    if (!ok) remove(temp_path);
    return ok;
}
// < SERIALIZE

// > QUERIES
static int GUI_IniFindPair(const GUI_Ini *ini, const char *section, const char *key)
{
    for (int i = 0; i < ini->count; i++) {
        const GUI_IniLine *line = &ini->lines[i];
        bool match = line->type == EGUI_IniLine_Pair && strcmp(line->section, section) == 0 && strcmp(line->key, key) == 0;
        if (match) return i;
    }
    return -1;
}

const char *GUI_IniGet(const GUI_Ini *ini, const char *section, const char *key)
{
    int index = GUI_IniFindPair(ini, section, key);
    return index >= 0 ? ini->lines[index].value : NULL;
}

const char *GUI_IniGetOr(const GUI_Ini *ini, const char *section, const char *key, const char *fallback)
{
    const char *value = GUI_IniGet(ini, section, key);
    return value != NULL ? value : fallback;
}

// False if the key is missing or is not a whole number
bool GUI_IniGetInt64(const GUI_Ini *ini, const char *section, const char *key, int64_t *out)
{
    const char *value = GUI_IniGet(ini, section, key);
    if (value == NULL || *value == '\0') return false;
    char *end           = NULL;
    errno               = 0;
    long long number    = strtoll(value, &end, 10);
    if (errno != 0 || *end != '\0') return false;
    *out = (int64_t)number;
    return true;
}

bool GUI_IniHasSection(const GUI_Ini *ini, const char *section)
{
    for (int i = 0; i < ini->count; i++) {
        if (ini->lines[i].type == EGUI_IniLine_Section && strcmp(ini->lines[i].text, section) == 0) return true;
    }
    return false;
}
// < QUERIES

// > EDITS
// Adds `[section]` at the end, after a blank line, if it is not there
void GUI_IniEnsureSection(GUI_Ini *ini, const char *section)
{
    if (GUI_IniHasSection(ini, section)) return;
    bool needs_gap = ini->count > 0 && ini->lines[ini->count - 1].type != EGUI_IniLine_Blank;
    if (needs_gap) GUI_IniInsertLine(ini, ini->count, EGUI_IniLine_Blank, "");
    GUI_IniInsertLine(ini, ini->count, EGUI_IniLine_Section, section)->text = GUI_IniDup(section);
}

// Index just after the last pair (or header) of `section`, so new keys stay grouped
static int GUI_IniSectionInsertIndex(const GUI_Ini *ini, const char *section)
{
    int index = -1;
    for (int i = 0; i < ini->count; i++) {
        const GUI_IniLine *line = &ini->lines[i];
        bool is_header  = line->type == EGUI_IniLine_Section && strcmp(line->text, section) == 0;
        bool is_pair    = line->type == EGUI_IniLine_Pair && strcmp(line->section, section) == 0;
        if (is_header || is_pair) index = i + 1;
    }
    return index;
}

// Sets the value of a key (its comment stays), or adds the key at the end of
// its section, which is added if missing
void GUI_IniSet(GUI_Ini *ini, const char *section, const char *key, const char *value)
{
    int index = GUI_IniFindPair(ini, section, key);
    if (index >= 0) {
        free(ini->lines[index].value);
        ini->lines[index].value = GUI_IniDup(value);
        return;
    }
    GUI_IniEnsureSection(ini, section);
    int insert_at       = GUI_IniSectionInsertIndex(ini, section);
    GUI_IniLine *line   = GUI_IniInsertLine(ini, insert_at, EGUI_IniLine_Pair, section);
    line->key           = GUI_IniDup(key);
    line->value         = GUI_IniDup(value);
}

void GUI_IniSetInt64(GUI_Ini *ini, const char *section, const char *key, int64_t value)
{
    char text[32];
    snprintf(text, sizeof(text), "%lld", (long long)value);
    GUI_IniSet(ini, section, key, text);
}

void GUI_IniRemove(GUI_Ini *ini, const char *section, const char *key)
{
    int index;
    while ((index = GUI_IniFindPair(ini, section, key)) >= 0) GUI_IniRemoveLine(ini, index);
}

// Removes the keys of `section`; its header and comments stay
void GUI_IniClearSection(GUI_Ini *ini, const char *section)
{
    for (int i = ini->count - 1; i >= 0; i--) {
        bool is_pair = ini->lines[i].type == EGUI_IniLine_Pair && strcmp(ini->lines[i].section, section) == 0;
        if (is_pair) GUI_IniRemoveLine(ini, i);
    }
}

// Removes the section header and every line up to the next section
void GUI_IniRemoveSection(GUI_Ini *ini, const char *section)
{
    for (int i = 0; i < ini->count; i++) {
        if (ini->lines[i].type != EGUI_IniLine_Section || strcmp(ini->lines[i].text, section) != 0) continue;
        int end = i + 1;
        while (end < ini->count && ini->lines[end].type != EGUI_IniLine_Section) end++;
        for (int j = end - 1; j >= i; j--) GUI_IniRemoveLine(ini, j);
        i--;
    }
}
// < EDITS

#endif // IMPLEMENT_ALL
