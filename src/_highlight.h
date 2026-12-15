#pragma once
#ifndef IDE_SYNTAX_HL
 #include "__core.h"
#endif

// > SUBMODULE: HIGHLIGHT
// Syntax highlighting of source code, line by line: a class for each byte of
// a line (EGUI_Syntax), and its color. A line is highlighted with the state
// the previous line ended in (inside a C block comment, inside a Markdown
// code fence), so an editor goes through its text in order, or keeps the
// state of each line. Languages: C, C++, JSON, Markdown, shell and
// configuration files (INI, TOML, YAML, Makefiles...).

// > INDEX
EGUI_Lang   GUI_LangForPath(const char *path);
const char *GUI_LangName(EGUI_Lang lang);
// Highlights `line` (`length` bytes, no newline) into `classes` (NULL to
// only get the state) and returns the state the next line starts in
int         GUI_HighlightLine(EGUI_Lang lang, const char *line, int length, int state, unsigned char *classes);
// The color of a class; text keeps `text`
Color       GUI_SyntaxColor(EGUI_Syntax syntax, Color text);

// > IMPLEMENTATION
#ifdef IMPLEMENT_ALL

static const char *GUI_SYNTAX_C_KEYWORDS[] = {
    "if", "else", "for", "while", "do", "switch", "case", "default", "break", "continue",
    "return", "goto", "sizeof", "typedef", "struct", "union", "enum", "static", "extern",
    "const", "volatile", "inline", "register", "restrict", "true", "false", "NULL", NULL
};
static const char *GUI_SYNTAX_CPP_KEYWORDS[] = {
    "class", "namespace", "template", "typename", "public", "private", "protected",
    "virtual", "override", "new", "delete", "this", "using", "try", "catch", "throw",
    "nullptr", "constexpr", "operator", "friend", "explicit", "mutable", "noexcept",
    "static_cast", "dynamic_cast", "reinterpret_cast", "const_cast", "decltype", "final", NULL
};
static const char *GUI_SYNTAX_C_TYPES[] = {
    "void", "char", "short", "int", "long", "float", "double", "signed", "unsigned",
    "bool", "auto", "_Bool",
    "Rectangle", "Vector2", "Color", "Texture2D", "Font", NULL
};
static const char *GUI_SYNTAX_SHELL_KEYWORDS[] = {
    "if", "then", "else", "elif", "fi", "for", "in", "do", "done", "while", "until",
    "case", "esac", "function", "return", "exit", "local", "export", "set", "unset",
    "shift", "break", "continue", "readonly", "exec", NULL
};
static const char *GUI_SYNTAX_VALUE_KEYWORDS[] = {
    "true", "false", "null", "yes", "no", "on", "off", NULL
};

static bool GUI_SyntaxIn(const char *const *words, const char *word, size_t length)
{
    for (int i = 0; words[i] != NULL; i++)
        if (strlen(words[i]) == length && strncmp(words[i], word, length) == 0) return true;
    return false;
}

static void GUI_SyntaxSet(unsigned char *classes, size_t from, size_t to, EGUI_Syntax syntax)
{
    if (classes == NULL) return;
    for (size_t i = from; i < to; i++) classes[i] = (unsigned char)syntax;
}

static bool GUI_SyntaxIdentStart(char c) { return isalpha((unsigned char)c) || c == '_'; }
static bool GUI_SyntaxIdent(char c)      { return isalnum((unsigned char)c) || c == '_'; }

// End of a string that starts at `i` (its quote), escapes skipped
static size_t GUI_SyntaxStringEnd(const char *line, size_t length, size_t i)
{
    char quote = line[i++];
    while (i < length && line[i] != quote) i += line[i] == '\\' ? 2 : 1;
    return i < length ? i + 1 : length;
}

static size_t GUI_SyntaxNumberEnd(const char *line, size_t length, size_t i)
{
    while (i < length && (isalnum((unsigned char)line[i]) || line[i] == '.' || line[i] == '_')) i++;
    return i;
}

static int GUI_SyntaxC(bool cpp, const char *line, size_t length, int state, unsigned char *classes)
{
    size_t i = 0;
    size_t first = 0;
    while (first < length && isspace((unsigned char)line[first])) first++;
    bool preproc = state == GUI_SYNTAX_NORMAL && first < length && line[first] == '#';
    bool include = false;
    i = preproc ? first : 0;
    while (i < length) {
        if (state == GUI_SYNTAX_IN_COMMENT) {
            size_t start = i;
            while (i < length && !(line[i] == '*' && i + 1 < length && line[i + 1] == '/')) i++;
            if (i < length) { i += 2; state = GUI_SYNTAX_NORMAL; }
            GUI_SyntaxSet(classes, start, i, EGUI_Syntax_Comment);
            continue;
        }
        char c = line[i];
        size_t start = i;
        if (c == '/' && i + 1 < length && line[i + 1] == '/') {
            GUI_SyntaxSet(classes, i, length, EGUI_Syntax_Comment);
            break;
        }
        if (c == '/' && i + 1 < length && line[i + 1] == '*') {
            state = GUI_SYNTAX_IN_COMMENT;
            GUI_SyntaxSet(classes, i, i + 2, EGUI_Syntax_Comment);
            i += 2;
            continue;
        }
        if (preproc) {
            // The # and its word; after #include, <file> is a string
            i++;
            while (i < length && (line[i] == ' ' || line[i] == '\t')) i++;
            while (i < length && GUI_SyntaxIdent(line[i])) i++;
            include = i - start > 7 && strncmp(line + i - 7, "include", 7) == 0;
            GUI_SyntaxSet(classes, start, i, EGUI_Syntax_Preproc);
            preproc = false;
            continue;
        }
        if (c == '"' || c == '\'' || (include && c == '<')) {
            if (c == '<') { while (i < length && line[i] != '>') i++; if (i < length) i++; }
            else i = GUI_SyntaxStringEnd(line, length, i);
            GUI_SyntaxSet(classes, start, i, EGUI_Syntax_String);
        } else if (isdigit((unsigned char)c) || (c == '.' && i + 1 < length && isdigit((unsigned char)line[i + 1]))) {
            i = GUI_SyntaxNumberEnd(line, length, i);
            GUI_SyntaxSet(classes, start, i, EGUI_Syntax_Number);
        } else if (GUI_SyntaxIdentStart(c)) {
            while (i < length && GUI_SyntaxIdent(line[i])) i++;
            size_t n = i - start, next = i;
            while (next < length && (line[next] == ' ' || line[next] == '\t')) next++;
            bool caps = n > 1;
            for (size_t k = start; k < i && caps; k++) caps = !islower((unsigned char)line[k]);
            EGUI_Syntax syntax = EGUI_Syntax_Text;
            if (GUI_SyntaxIn(GUI_SYNTAX_C_KEYWORDS, line + start, n) || (cpp && GUI_SyntaxIn(GUI_SYNTAX_CPP_KEYWORDS, line + start, n)))
                syntax = EGUI_Syntax_Keyword;
            else if (GUI_SyntaxIn(GUI_SYNTAX_C_TYPES, line + start, n))
                syntax = EGUI_Syntax_Type;
            else if (next < length && line[next] == '(')
                syntax = EGUI_Syntax_Function;
            else if (caps)
                syntax = EGUI_Syntax_Keyword;   // A macro
            else if (isupper((unsigned char)c))
                syntax = EGUI_Syntax_Name;      // A type
            GUI_SyntaxSet(classes, start, i, syntax);
        } else if (c == '#') {
            // # in a macro's body, and its word
            i++;
            while (i < length && GUI_SyntaxIdent(line[i])) i++;
            GUI_SyntaxSet(classes, start, i, EGUI_Syntax_Preproc);
        } else {
            EGUI_Syntax syntax = c != 0 && strchr("(){}[];,", c) ? EGUI_Syntax_Punct
                              : c != 0 && strchr("*&=+-<>!|?:/%^~.", c) ? EGUI_Syntax_Operator : EGUI_Syntax_Text;
            GUI_SyntaxSet(classes, i, i + 1, syntax);
            i++;
        }
    }
    return state;
}

static int GUI_SyntaxJson(const char *line, size_t length, unsigned char *classes)
{
    size_t i = 0;
    while (i < length) {
        size_t start = i;
        char c = line[i];
        if (c == '"') {
            i = GUI_SyntaxStringEnd(line, length, i);
            size_t after = i;
            while (after < length && isspace((unsigned char)line[after])) after++;
            GUI_SyntaxSet(classes, start, i, after < length && line[after] == ':' ? EGUI_Syntax_Key : EGUI_Syntax_String);
        } else if (isdigit((unsigned char)c) || c == '-') {
            i = GUI_SyntaxNumberEnd(line, length, i + 1);
            GUI_SyntaxSet(classes, start, i, EGUI_Syntax_Number);
        } else if (isalpha((unsigned char)c)) {
            while (i < length && isalpha((unsigned char)line[i])) i++;
            GUI_SyntaxSet(classes, start, i, GUI_SyntaxIn(GUI_SYNTAX_VALUE_KEYWORDS, line + start, i - start) ? EGUI_Syntax_Keyword : EGUI_Syntax_Text);
        } else {
            GUI_SyntaxSet(classes, i, i + 1, ispunct((unsigned char)c) ? EGUI_Syntax_Punct : EGUI_Syntax_Text);
            i++;
        }
    }
    return GUI_SYNTAX_NORMAL;
}

static int GUI_SyntaxMarkdown(const char *line, size_t length, int state, unsigned char *classes)
{
    size_t first = 0;
    while (first < length && line[first] == ' ') first++;
    if (length - first >= 3 && strncmp(line + first, "```", 3) == 0) {
        GUI_SyntaxSet(classes, 0, length, EGUI_Syntax_Preproc);
        return state == GUI_SYNTAX_IN_FENCE ? GUI_SYNTAX_NORMAL : GUI_SYNTAX_IN_FENCE;
    }
    if (state == GUI_SYNTAX_IN_FENCE) {
        GUI_SyntaxSet(classes, 0, length, EGUI_Syntax_String);
        return state;
    }
    if (first < length && line[first] == '#') {
        GUI_SyntaxSet(classes, 0, length, EGUI_Syntax_Heading);
        return state;
    }
    if (first < length && line[first] == '>') {
        GUI_SyntaxSet(classes, 0, length, EGUI_Syntax_Comment);
        return state;
    }
    // List markers
    if (first + 1 < length && (line[first] == '-' || line[first] == '*' || line[first] == '+') && line[first + 1] == ' ')
        GUI_SyntaxSet(classes, first, first + 1, EGUI_Syntax_Punct);
    for (size_t i = first; i < length; i++) {
        if (line[i] == '`') {
            size_t end = i + 1;
            while (end < length && line[end] != '`') end++;
            if (end < length) end++;
            GUI_SyntaxSet(classes, i, end, EGUI_Syntax_String);
            i = end - 1;
        } else if (line[i] == '*' && i + 1 < length && line[i + 1] == '*') {
            const char *close = NULL;
            for (size_t j = i + 2; j + 1 < length; j++)
                if (line[j] == '*' && line[j + 1] == '*') { close = line + j; break; }
            if (close == NULL) continue;
            size_t end = (size_t)(close - line) + 2;
            GUI_SyntaxSet(classes, i, end, EGUI_Syntax_Keyword);
            i = end - 1;
        } else if (line[i] == '[') {
            size_t end = i + 1;
            while (end < length && line[end] != ']') end++;
            if (end + 1 < length && line[end + 1] == '(') {
                while (end < length && line[end] != ')') end++;
                if (end < length) end++;
                GUI_SyntaxSet(classes, i, end, EGUI_Syntax_Key);
                i = end - 1;
            }
        }
    }
    return state;
}

static int GUI_SyntaxShell(const char *line, size_t length, unsigned char *classes)
{
    size_t i = 0;
    while (i < length) {
        size_t start = i;
        char c = line[i];
        bool word_start = i == 0 || isspace((unsigned char)line[i - 1]) || line[i - 1] == ';';
        if (c == '#' && word_start) {
            GUI_SyntaxSet(classes, i, length, EGUI_Syntax_Comment);
            break;
        }
        if (c == '"' || c == '\'') {
            i = GUI_SyntaxStringEnd(line, length, i);
            GUI_SyntaxSet(classes, start, i, EGUI_Syntax_String);
        } else if (c == '$') {
            i++;
            if (i < length && line[i] == '{') {
                while (i < length && line[i] != '}') i++;
                if (i < length) i++;
            } else if (i < length && line[i] == '(') {
                i++;
            } else {
                while (i < length && (GUI_SyntaxIdent(line[i]) || (i == start + 1 && strchr("#?@*!$-", line[i]) && line[i]))) i++;
            }
            GUI_SyntaxSet(classes, start, i, EGUI_Syntax_Key);
        } else if (isdigit((unsigned char)c) && word_start) {
            i = GUI_SyntaxNumberEnd(line, length, i);
            GUI_SyntaxSet(classes, start, i, EGUI_Syntax_Number);
        } else if (GUI_SyntaxIdentStart(c)) {
            while (i < length && (GUI_SyntaxIdent(line[i]) || line[i] == '-')) i++;
            bool keyword = word_start && GUI_SyntaxIn(GUI_SYNTAX_SHELL_KEYWORDS, line + start, i - start);
            GUI_SyntaxSet(classes, start, i, keyword ? EGUI_Syntax_Keyword : EGUI_Syntax_Text);
        } else {
            GUI_SyntaxSet(classes, i, i + 1, strchr("|&;<>(){}[]=", c) && c ? EGUI_Syntax_Punct : EGUI_Syntax_Text);
            i++;
        }
    }
    return GUI_SYNTAX_NORMAL;
}

// INI, TOML, YAML, Makefiles, .gitignore...
static int GUI_SyntaxConfig(const char *line, size_t length, unsigned char *classes)
{
    size_t first = 0;
    while (first < length && isspace((unsigned char)line[first])) first++;
    if (first == length) return GUI_SYNTAX_NORMAL;
    if (line[first] == '#' || line[first] == ';') {
        GUI_SyntaxSet(classes, 0, length, EGUI_Syntax_Comment);
        return GUI_SYNTAX_NORMAL;
    }
    if (line[first] == '[') {
        GUI_SyntaxSet(classes, 0, length, EGUI_Syntax_Heading);
        return GUI_SYNTAX_NORMAL;
    }
    size_t i = first;
    // Key, up to = or : (not a Makefile recipe, which starts with a tab)
    if (line[0] != '\t') {
        size_t end = first;
        while (end < length && line[end] != '=' && line[end] != ':' && line[end] != '"' && line[end] != ' ') end++;
        size_t separator = end;
        while (separator < length && line[separator] == ' ') separator++;
        if (separator < length && (line[separator] == '=' || line[separator] == ':') && end > first) {
            GUI_SyntaxSet(classes, first, end, EGUI_Syntax_Key);
            GUI_SyntaxSet(classes, separator, separator + 1, EGUI_Syntax_Punct);
            i = separator + 1;
        }
    }
    while (i < length) {
        size_t start = i;
        char c = line[i];
        if (c == '#' && isspace((unsigned char)line[i - (i > 0)])) {
            GUI_SyntaxSet(classes, i, length, EGUI_Syntax_Comment);
            break;
        }
        if (c == '"' || c == '\'') {
            i = GUI_SyntaxStringEnd(line, length, i);
            GUI_SyntaxSet(classes, start, i, EGUI_Syntax_String);
        } else if (c == '$' && i + 1 < length && (line[i + 1] == '(' || line[i + 1] == '{')) {
            char close = line[i + 1] == '(' ? ')' : '}';
            while (i < length && line[i] != close) i++;
            if (i < length) i++;
            GUI_SyntaxSet(classes, start, i, EGUI_Syntax_Key);
        } else if (isdigit((unsigned char)c) && (start == 0 || !isalpha((unsigned char)line[start - 1]))) {
            i = GUI_SyntaxNumberEnd(line, length, i);
            GUI_SyntaxSet(classes, start, i, EGUI_Syntax_Number);
        } else if (isalpha((unsigned char)c)) {
            while (i < length && GUI_SyntaxIdent(line[i])) i++;
            GUI_SyntaxSet(classes, start, i, GUI_SyntaxIn(GUI_SYNTAX_VALUE_KEYWORDS, line + start, i - start) ? EGUI_Syntax_Keyword : EGUI_Syntax_Text);
        } else {
            GUI_SyntaxSet(classes, i, i + 1, EGUI_Syntax_Text);
            i++;
        }
    }
    return GUI_SYNTAX_NORMAL;
}

int GUI_HighlightLine(EGUI_Lang lang, const char *line, int line_length, int state, unsigned char *classes)
{
    size_t length = (size_t)IntMax(line_length, 0);
    GUI_SyntaxSet(classes, 0, length, EGUI_Syntax_Text);
    switch (lang) {
    case EGUI_Lang_C:        return GUI_SyntaxC(false, line, length, state, classes);
    case EGUI_Lang_Cpp:      return GUI_SyntaxC(true, line, length, state, classes);
    case EGUI_Lang_Json:     return GUI_SyntaxJson(line, length, classes);
    case EGUI_Lang_Markdown: return GUI_SyntaxMarkdown(line, length, state, classes);
    case EGUI_Lang_Shell:    return GUI_SyntaxShell(line, length, classes);
    case EGUI_Lang_Config:   return GUI_SyntaxConfig(line, length, classes);
    default:                return GUI_SYNTAX_NORMAL;
    }
}

static bool GUI_SyntaxExtension(const char *dot, const char *const *list)
{
    for (int i = 0; list[i] != NULL; i++)
        if (strcmp(dot, list[i]) == 0) return true;
    return false;
}

EGUI_Lang GUI_LangForPath(const char *path)
{
    static const char *c[]      = { ".c", ".h", NULL };
    static const char *cpp[]    = { ".cc", ".cpp", ".cxx", ".hh", ".hpp", ".hxx", ".inl", NULL };
    static const char *json[]   = { ".json", NULL };
    static const char *md[]     = { ".md", ".markdown", NULL };
    static const char *shell[]  = { ".sh", ".bash", ".zsh", ".bashrc", ".zshrc", ".profile", NULL };
    static const char *config[] = { ".ini", ".cfg", ".conf", ".toml", ".yaml", ".yml", ".desktop",
                                    ".gitignore", ".gitmodules", ".editorconfig", ".mk", ".cmake", NULL };
    const char *slash   = strrchr(path, '/');
    const char *name    = slash ? slash + 1 : path;
    const char *dot     = strrchr(name, '.');
    if (strcmp(name, "Makefile") == 0 || strcmp(name, "makefile") == 0 || strcmp(name, "GNUmakefile") == 0 ||
        strcmp(name, "CMakeLists.txt") == 0 || strcmp(name, "Dockerfile") == 0)
        return EGUI_Lang_Config;
    if (dot == NULL)                         return EGUI_Lang_Text;
    if (GUI_SyntaxExtension(dot, c))         return EGUI_Lang_C;
    if (GUI_SyntaxExtension(dot, cpp))       return EGUI_Lang_Cpp;
    if (GUI_SyntaxExtension(dot, json))      return EGUI_Lang_Json;
    if (GUI_SyntaxExtension(dot, md))        return EGUI_Lang_Markdown;
    if (GUI_SyntaxExtension(dot, shell))     return EGUI_Lang_Shell;
    if (GUI_SyntaxExtension(dot, config))    return EGUI_Lang_Config;
    return EGUI_Lang_Text;
}

const char *GUI_LangName(EGUI_Lang lang)
{
    static const char *names[EGUI_Lang_Count] = { "Text", "C", "C++", "JSON", "Markdown", "Shell", "Config" };
    return lang >= 0 && lang < EGUI_Lang_Count ? names[lang] : "Text";
}

// A VS Code-like palette, for a charcoal background (EGUI_ThemeColor_KairosEditor)
Color GUI_SyntaxColor(EGUI_Syntax syntax, Color text)
{
    switch (syntax) {
    case EGUI_Syntax_Keyword:
    case EGUI_Syntax_Type:
    case EGUI_Syntax_Operator:
    case EGUI_Syntax_Heading:   return (Color){  86, 156, 214, 255 };   // Blue: keywords, macros, operators
    case EGUI_Syntax_String:
    case EGUI_Syntax_Preproc:
    case EGUI_Syntax_Punct:
    case EGUI_Syntax_Name:      return (Color){ 222, 132,  82, 255 };   // Orange: strings, directives, types, brackets
    case EGUI_Syntax_Number:    return (Color){ 181, 206, 168, 255 };   // Light green
    case EGUI_Syntax_Comment:   return (Color){ 110, 150,  90, 255 };   // Green
    case EGUI_Syntax_Function:  return (Color){ 226, 222, 200, 255 };   // Cream
    case EGUI_Syntax_Key:       return (Color){ 156, 220, 254, 255 };   // Light blue: JSON / INI keys, shell variables
    default:                    return text;
    }
}

#endif // IMPLEMENT_ALL
