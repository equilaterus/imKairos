// GUI_HighlightLine: the class of each byte of a line, for every language,
// and the state a line hands to the next (a C block comment, a Markdown
// code fence). GUI_LangForPath picks the language by the file's name.
#define IDE_SYNTAX_HL 0
#define IMPLEMENT_ALL 1
#define STB_TRUETYPE_IMPLEMENTATION
#include "3rd/stb_truetype.h"
#include "global.h"
#include "gui.h"
#include "tests/input.h"

static unsigned char classes[128];

// Highlights `line` as `lang` from `state` into `classes`; the next state
static int Line(EGUI_Lang lang, const char *line, int state)
{
    return GUI_HighlightLine(lang, line, (int)strlen(line), state, classes);
}

int main(void)
{
    // C: keywords, types, numbers, comments
    TEST_Expect("C: a line ends in the normal state", Line(EGUI_Lang_C, "static int x = 42; // note", GUI_SYNTAX_NORMAL) == GUI_SYNTAX_NORMAL);
    TEST_Expect("C: static is a keyword", classes[0] == EGUI_Syntax_Keyword);
    TEST_Expect("C: int is a type", classes[7] == EGUI_Syntax_Type);
    TEST_Expect("C: a variable is text", classes[11] == EGUI_Syntax_Text);
    TEST_Expect("C: 42 is a number", classes[15] == EGUI_Syntax_Number);
    TEST_Expect("C: // is a comment to the end", classes[19] == EGUI_Syntax_Comment && classes[25] == EGUI_Syntax_Comment);

    // C: a block comment over two lines
    TEST_Expect("C: /* opens a comment for the next line", Line(EGUI_Lang_C, "a /* open", GUI_SYNTAX_NORMAL) == GUI_SYNTAX_IN_COMMENT);
    TEST_Expect("C: */ closes it", Line(EGUI_Lang_C, "still */ b", GUI_SYNTAX_IN_COMMENT) == GUI_SYNTAX_NORMAL);
    TEST_Expect("C: the comment's rest, then text", classes[0] == EGUI_Syntax_Comment && classes[9] == EGUI_Syntax_Text);
    TEST_Expect("C: /* in a string opens nothing", Line(EGUI_Lang_C, "s = \"/*\";", GUI_SYNTAX_NORMAL) == GUI_SYNTAX_NORMAL);

    // C: directives and macros
    Line(EGUI_Lang_C, "#include <stdio.h>", GUI_SYNTAX_NORMAL);
    TEST_Expect("C: #include is a directive", classes[0] == EGUI_Syntax_Preproc && classes[7] == EGUI_Syntax_Preproc);
    TEST_Expect("C: the <file> of an #include is a string", classes[9] == EGUI_Syntax_String && classes[17] == EGUI_Syntax_String);
    Line(EGUI_Lang_C, "#define MAX(a) GUI_Box(a) * 2", GUI_SYNTAX_NORMAL);
    TEST_Expect("C: a macro's name followed by ( is a function", classes[8] == EGUI_Syntax_Function);
    TEST_Expect("C: the rest of a #define is code", classes[11] == EGUI_Syntax_Punct && classes[15] == EGUI_Syntax_Function);
    TEST_Expect("C: * is an operator, 2 a number", classes[26] == EGUI_Syntax_Operator && classes[28] == EGUI_Syntax_Number);

    // C: names
    Line(EGUI_Lang_C, "Rectangle r = KC_MAX; size_t n; if (a < b) {}", GUI_SYNTAX_NORMAL);
    TEST_Expect("C: raylib types are types", classes[0] == EGUI_Syntax_Type);
    TEST_Expect("C: = is an operator", classes[12] == EGUI_Syntax_Operator);
    TEST_Expect("C: ALL_CAPS is a macro", classes[14] == EGUI_Syntax_Keyword);
    TEST_Expect("C: a lowercase type is text", classes[22] == EGUI_Syntax_Text);
    TEST_Expect("C: ( is punctuation, < an operator", classes[35] == EGUI_Syntax_Punct && classes[38] == EGUI_Syntax_Operator);
    Line(EGUI_Lang_C, "GUI_Box b = #a \\", GUI_SYNTAX_NORMAL);
    TEST_Expect("C: a Capitalized name is a type", classes[0] == EGUI_Syntax_Name);
    TEST_Expect("C: # in a macro's body and its word", classes[12] == EGUI_Syntax_Preproc && classes[13] == EGUI_Syntax_Preproc);
    TEST_Expect("C: a line's \\ is text", classes[15] == EGUI_Syntax_Text);
    Line(EGUI_Lang_C, "f(.5f); goto end;", GUI_SYNTAX_NORMAL);
    TEST_Expect("C: a number may start with a point", classes[2] == EGUI_Syntax_Number && classes[4] == EGUI_Syntax_Number);
    TEST_Expect("C: goto is a keyword", classes[8] == EGUI_Syntax_Keyword);
    Line(EGUI_Lang_Cpp, "class A : public B {};", GUI_SYNTAX_NORMAL);
    TEST_Expect("C++: class and public are keywords", classes[0] == EGUI_Syntax_Keyword && classes[10] == EGUI_Syntax_Keyword);
    Line(EGUI_Lang_C, "class A;", GUI_SYNTAX_NORMAL);
    TEST_Expect("C: class is not a keyword", classes[0] == EGUI_Syntax_Text);

    // Other languages
    Line(EGUI_Lang_Json, "{\"key\": \"value\", \"n\": 1}", GUI_SYNTAX_NORMAL);
    TEST_Expect("JSON: key, string and number", classes[1] == EGUI_Syntax_Key && classes[9] == EGUI_Syntax_String && classes[22] == EGUI_Syntax_Number);
    TEST_Expect("Markdown: ``` opens a fence", Line(EGUI_Lang_Markdown, "```c", GUI_SYNTAX_NORMAL) == GUI_SYNTAX_IN_FENCE);
    Line(EGUI_Lang_Markdown, "int x;", GUI_SYNTAX_IN_FENCE);
    TEST_Expect("Markdown: a fence's code", classes[0] == EGUI_Syntax_String);
    TEST_Expect("Markdown: ``` closes the fence", Line(EGUI_Lang_Markdown, "```", GUI_SYNTAX_IN_FENCE) == GUI_SYNTAX_NORMAL);
    Line(EGUI_Lang_Markdown, "# Title", GUI_SYNTAX_NORMAL);
    TEST_Expect("Markdown: a heading", classes[2] == EGUI_Syntax_Heading);
    Line(EGUI_Lang_Shell, "echo \"$HOME\" # comment", GUI_SYNTAX_NORMAL);
    TEST_Expect("shell: text, string and comment", classes[0] == EGUI_Syntax_Text && classes[5] == EGUI_Syntax_String && classes[14] == EGUI_Syntax_Comment);
    Line(EGUI_Lang_Config, "build = make", GUI_SYNTAX_NORMAL);
    TEST_Expect("config: key and =", classes[0] == EGUI_Syntax_Key && classes[6] == EGUI_Syntax_Punct);
    Line(EGUI_Lang_Text, "int x; // no", GUI_SYNTAX_NORMAL);
    TEST_Expect("text: one class", classes[0] == EGUI_Syntax_Text && classes[8] == EGUI_Syntax_Text);
    TEST_Expect("without classes, only the state", GUI_HighlightLine(EGUI_Lang_C, "/*", 2, GUI_SYNTAX_NORMAL, NULL) == GUI_SYNTAX_IN_COMMENT);

    // Languages by file name
    TEST_Expect("a.c is C", GUI_LangForPath("src/a.c") == EGUI_Lang_C);
    TEST_Expect("a.hpp is C++", GUI_LangForPath("a.hpp") == EGUI_Lang_Cpp);
    TEST_Expect("README.md is Markdown", GUI_LangForPath("README.md") == EGUI_Lang_Markdown);
    TEST_Expect("Makefile is config", GUI_LangForPath("/x/Makefile") == EGUI_Lang_Config);
    TEST_Expect("no extension is text", GUI_LangForPath("LICENSE") == EGUI_Lang_Text);
    TEST_ExpectString("the name of C++", GUI_LangName(EGUI_Lang_Cpp), "C++");
    return TEST_FAILURES == 0 ? 0 : 1;
}
