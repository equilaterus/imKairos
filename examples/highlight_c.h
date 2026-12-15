#pragma once

// C syntax highlighting for an input (GUI_Opt.highlight), in the colors of a
// dark code editor: the smoke demo's Editor window. A GUI_Highlight: the span
// of C that starts at byte `at`, and its color.

#include <ctype.h>
#include <string.h>

#define CODE_COMMENT        (Color){ 110, 150,  90, 255 }   // Green
#define CODE_DIRECTIVE      (Color){ 222, 132,  82, 255 }   // Orange: #include, strings, types
#define CODE_KEYWORD        (Color){  86, 156, 214, 255 }   // Blue: keywords, macros, operators
#define CODE_FUNCTION       (Color){ 226, 222, 200, 255 }   // Cream: called or declared functions
#define CODE_NUMBER         (Color){ 181, 206, 168, 255 }   // Light green

static bool CodeIsWord(char c)
{
    return isalnum((unsigned char)c) || c == '_' || (unsigned char)c >= 0x80;
}

// Whether `word` (of `size` bytes) is a C keyword or a basic type
static bool CodeIsKeyword(const char *word, int size)
{
    static const char *keywords[] = {
        "void", "bool", "char", "int", "float", "double", "long", "short", "unsigned",
        "signed", "const", "static", "inline", "extern", "struct", "union", "enum",
        "typedef", "return", "if", "else", "for", "while", "do", "switch", "case",
        "default", "break", "continue", "sizeof", "true", "false", "NULL",
        "goto", "volatile", "register", "restrict", "auto", "_Bool",
        "Rectangle", "Vector2", "Color", "Texture2D", "Font",
    };
    for (int i = 0; i < (int)(sizeof(keywords) / sizeof(keywords[0])); i++) {
        if ((int)strlen(keywords[i]) == size && strncmp(word, keywords[i], size) == 0) return true;
    }
    return false;
}

// Whether byte `at` is inside a /* */ comment that started on an earlier line
// (the input cuts spans at newlines, so a comment's next lines start a span
// in the middle of it). Reads the text from its start, skipping strings and
// line comments; the input asks for growing offsets, so the scan goes on
// from the last call while the text is the same.
static bool CodeInBlockComment(const char *text, int at)
{
    static const char *last_text    = NULL;
    static int  pos                 = 0;
    static bool in_block            = false;
    if (text != last_text || at < pos) {
        last_text   = text;
        pos         = 0;
        in_block    = false;
    }
    while (pos < at && text[pos] != '\0') {
        const char *c = text + pos;
        if (in_block) {
            if (c[0] == '*' && c[1] == '/') { in_block = false; pos += 2; }
            else                            pos++;
        } else if (c[0] == '/' && c[1] == '*') {
            in_block = true;
            pos += 2;
        } else if (c[0] == '/' && c[1] == '/') {
            while (text[pos] != '\0' && text[pos] != '\n') pos++;
        } else if (c[0] == '"' || c[0] == '\'') {
            pos++;
            while (text[pos] != '\0' && text[pos] != '\n' && text[pos] != c[0]) pos += (text[pos] == '\\' && text[pos + 1] != '\0') ? 2 : 1;
            if (text[pos] == c[0]) pos++;
        } else {
            pos++;
        }
    }
    return in_block && pos == at;
}

// Whether byte `at` follows "#include" on its line: a <file> there is a
// string, not operators around words
static bool CodeAfterInclude(const char *text, int at)
{
    int start = at;
    while (start > 0 && text[start - 1] != '\n') start--;
    const char *c = text + start;
    while (*c == ' ' || *c == '\t') c++;
    if (*c++ != '#') return false;
    while (*c == ' ' || *c == '\t') c++;
    return strncmp(c, "include", 7) == 0 && c + 7 <= text + at;
}

static int HighlightC(const char *text, int at, Color *color)
{
    const char *s = text + at;
    int n = 0;

    // The rest of a /* */ comment that started on an earlier line
    if (CodeInBlockComment(text, at)) {
        while (s[n] != '\0' && !(s[n] == '*' && s[n + 1] == '/')) n++;
        *color = CODE_COMMENT;
        return s[n] == '\0' ? n : n + 2;
    }

    // Comments, to the end of the line or of the block
    if (s[0] == '/' && s[1] == '/') {
        while (s[n] != '\0' && s[n] != '\n') n++;
        *color = CODE_COMMENT;
        return n;
    }
    if (s[0] == '/' && s[1] == '*') {
        n = 2;
        while (s[n] != '\0' && !(s[n] == '*' && s[n + 1] == '/')) n++;
        *color = CODE_COMMENT;
        return s[n] == '\0' ? n : n + 2;
    }
    // Strings and characters, to their closing quote
    if (s[0] == '"' || s[0] == '\'') {
        n = 1;
        while (s[n] != '\0' && s[n] != '\n' && s[n] != s[0]) n += (s[n] == '\\' && s[n + 1] != '\0') ? 2 : 1;
        *color = CODE_DIRECTIVE;
        return s[n] == s[0] ? n + 1 : n;
    }
    // Directives: the # and its word
    if (s[0] == '#') {
        n = 1;
        while (CodeIsWord(s[n])) n++;
        *color = CODE_DIRECTIVE;
        return n;
    }
    // #include <file>, to its closing >
    if (s[0] == '<' && CodeAfterInclude(text, at)) {
        n = 1;
        while (s[n] != '\0' && s[n] != '\n' && s[n] != '>') n++;
        *color = CODE_DIRECTIVE;
        return s[n] == '>' ? n + 1 : n;
    }
    // Numbers, also those that start with a point (.5f)
    if (isdigit((unsigned char)s[0]) || (s[0] == '.' && isdigit((unsigned char)s[1]))) {
        while (CodeIsWord(s[n]) || s[n] == '.') n++;
        *color = CODE_NUMBER;
        return n;
    }
    if (CodeIsWord(s[0])) {
        while (CodeIsWord(s[n])) n++;
        int next = n;
        while (s[next] == ' ' || s[next] == '\t') next++;
        bool all_caps = true;
        for (int i = 0; i < n; i++) if (islower((unsigned char)s[i])) all_caps = false;
        if (CodeIsKeyword(s, n))                    *color = CODE_KEYWORD;
        else if (s[next] == '(')                    *color = CODE_FUNCTION;
        else if (all_caps && n > 1)                 *color = CODE_KEYWORD;      // A macro
        else if (isupper((unsigned char)s[0]))      *color = CODE_DIRECTIVE;    // A type
        return n;
    }
    // Brackets and separators in orange, operators in blue, spaces as they are
    if (strchr("(){}[];,", s[0]))   *color = CODE_DIRECTIVE;
    else if (strchr("*&=+-<>!|?:/%^~.", s[0])) *color = CODE_KEYWORD;
    return 1;
}
