#pragma once
#ifndef IDE_SYNTAX_HL
 #include "__core.h"
#endif


// > SUBMODULE: INI
// INI files as `simpler`'s (src/ini.c, commit 644a19f; the reading half,
// task 21-A; its other queries and the writing come with 21-D): `[section]`, `key=value`, `;` and `#` comments. Keys and values
// are trimmed; values are literal (no quotes, no escapes). Any other line
// makes the file unreadable. The document keeps every line it read, so
// saving it keeps comments and unknown keys.
// > INDEX
void            GUI_IniInit(GUI_Ini *ini);
void            GUI_IniFree(GUI_Ini *ini);
bool            GUI_IniParse(GUI_Ini *ini, const char *text, char *error, int error_size);
bool            GUI_IniLoad(GUI_Ini *ini, const char *path, char *error, int error_size);
bool            GUI_IniLoadOrEmpty(GUI_Ini *ini, const char *path, char *error, int error_size);
const char     *GUI_IniGet(const GUI_Ini *ini, const char *section, const char *key);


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

void GUI_IniFree(GUI_Ini *ini)
{
    for (int i = 0; i < ini->count; i++) {
        free(ini->lines[i].section);
        free(ini->lines[i].key);
        free(ini->lines[i].value);
        free(ini->lines[i].text);
    }
    free(ini->lines);
    GUI_IniInit(ini);
}

static GUI_IniLine *GUI_IniAddLine(GUI_Ini *ini, EGUI_IniLine type, const char *section)
{
    if (ini->count == ini->cap) {
        ini->cap    = ini->cap > 0 ? ini->cap * 2 : 16;
        ini->lines  = realloc(ini->lines, (size_t)ini->cap * sizeof(GUI_IniLine));
    }
    GUI_IniLine *line   = &ini->lines[ini->count++];
    *line               = (GUI_IniLine){ 0 };
    line->type          = type;
    line->section       = GUI_IniDup(section);
    return line;
}
// < LIFETIME

// > PARSE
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
            GUI_IniAddLine(ini, EGUI_IniLine_Blank, section);
        } else if (raw[0] == ';' || raw[0] == '#') {
            GUI_IniAddLine(ini, EGUI_IniLine_Comment, section)->text = GUI_IniDup(raw);
        } else if (raw[0] == '[') {
            char *close = strchr(raw, ']');
            if (close == NULL) {
                snprintf(error, (size_t)error_size, "line %d: section header without ']'", line_number);
                ok = false;
                break;
            }
            *close = '\0';
            snprintf(section, sizeof(section), "%s", GUI_IniTrim(raw + 1));
            GUI_IniAddLine(ini, EGUI_IniLine_Section, section)->text = GUI_IniDup(section);
        } else {
            char *equals = strchr(raw, '=');
            if (equals == NULL) {
                snprintf(error, (size_t)error_size, "line %d: expected key=value, got '%s'", line_number, raw);
                ok = false;
                break;
            }
            *equals = '\0';
            GUI_IniLine *line   = GUI_IniAddLine(ini, EGUI_IniLine_Pair, section);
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

// > QUERIES
const char *GUI_IniGet(const GUI_Ini *ini, const char *section, const char *key)
{
    for (int i = 0; i < ini->count; i++) {
        const GUI_IniLine *line = &ini->lines[i];
        bool match = line->type == EGUI_IniLine_Pair && strcmp(line->section, section) == 0 && strcmp(line->key, key) == 0;
        if (match) return line->value;
    }
    return NULL;
}
// < QUERIES

#endif // IMPLEMENT_ALL
