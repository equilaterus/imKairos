// INI files (_ini.h, task 21-A), as `simpler`'s: the parser keeps every line
// (blank, comment, section, pair), trims keys and values, finds a key only in
// its section, cuts the comment at the end of a pair or a header (a ';' or
// '#' after a space or a tab; one inside a value stays), and rejects a
// section without ']', text after a header and a line without '=' with the
// line's number. GUI_IniLoad reads a file; a missing one is an error for
// it and an empty document for GUI_IniLoadOrEmpty.
#define IDE_SYNTAX_HL 0
#define IMPLEMENT_ALL 1
#define STB_TRUETYPE_IMPLEMENTATION
#include "3rd/stb_truetype.h"
#include "global.h"
#include "gui.h"
#include "tests/input.h"

#define INI_PATH    "bin/tests-linux/ini_parse.ini"
#define NO_PATH     "bin/tests-linux/none.ini"

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_ERROR);
    InitWindow(800, 450, "GUI test: INI files");
    SetTargetFPS(60);

    GUI_Ini ini;
    char error[256] = "";
    GUI_IniInit(&ini);
    TEST_Expect("a sample parses", GUI_IniParse(&ini,
        "; a comment\n"
        "top=1\n"
        "\n"
        "[theme]\n"
        "  shadows =  false  \n"
        "# another comment\n"
        "[ dock ]\n"
        "shadows=true\n"
        "name=a = b\n", error, sizeof(error)));
    TEST_Expect("every line is kept", ini.count == 9);
    TEST_Expect("the line kinds", ini.lines[0].type == EGUI_IniLine_Comment && ini.lines[1].type == EGUI_IniLine_Pair
        && ini.lines[2].type == EGUI_IniLine_Blank && ini.lines[3].type == EGUI_IniLine_Section);
    TEST_ExpectString("a comment's text", ini.lines[5].text, "# another comment");
    TEST_ExpectString("a section's name is trimmed", ini.lines[6].text, "dock");
    TEST_ExpectString("a key before any section", GUI_IniGet(&ini, "", "top"), "1");
    TEST_ExpectString("keys and values are trimmed", GUI_IniGet(&ini, "theme", "shadows"), "false");
    TEST_ExpectString("the same key in another section", GUI_IniGet(&ini, "dock", "shadows"), "true");
    TEST_ExpectString("a value is the rest of its line", GUI_IniGet(&ini, "dock", "name"), "a = b");
    TEST_Expect("a key of another section is not found", GUI_IniGet(&ini, "theme", "name") == NULL);
    TEST_Expect("a section is not a key", GUI_IniGet(&ini, "", "dock") == NULL);
    GUI_IniFree(&ini);
    TEST_Expect("freed", ini.count == 0 && ini.lines == NULL);

    // Comments at the end of a line
    TEST_Expect("end comments parse", GUI_IniParse(&ini,
        "[window]   ; the window\n"
        "x=0.25          ; used when not docked\n"
        "y=0.1\t# a tab before it\n"
        "color=#ff0000\n"
        "url=a;b#c\n"
        "empty= ; nothing\n", error, sizeof(error)));
    TEST_ExpectString("a header's comment is cut", ini.lines[0].text, "window");
    TEST_ExpectString("and kept, with its spaces", ini.lines[0].comment, "   ; the window");
    TEST_ExpectString("a value without its comment", GUI_IniGet(&ini, "window", "x"), "0.25");
    TEST_ExpectString("its comment, with its spaces", ini.lines[1].comment, "          ; used when not docked");
    TEST_ExpectString("after a tab", GUI_IniGet(&ini, "window", "y"), "0.1");
    TEST_ExpectString("a '#' right after '=' is the value", GUI_IniGet(&ini, "window", "color"), "#ff0000");
    TEST_Expect("no comment there", ini.lines[3].comment == NULL);
    TEST_ExpectString("';' and '#' inside a value stay", GUI_IniGet(&ini, "window", "url"), "a;b#c");
    TEST_ExpectString("an empty value with a comment", GUI_IniGet(&ini, "window", "empty"), "");
    GUI_IniFree(&ini);

    // Malformed lines
    TEST_Expect("a section without ']'", !GUI_IniParse(&ini, "a=1\n[theme\n", error, sizeof(error)));
    TEST_ExpectString("its line", error, "line 2: section header without ']'");
    GUI_IniFree(&ini);
    TEST_Expect("text after a header", !GUI_IniParse(&ini, "[theme] shadows=true\n", error, sizeof(error)));
    TEST_ExpectString("its line", error, "line 1: text after the section header");
    GUI_IniFree(&ini);
    TEST_Expect("a line without '='", !GUI_IniParse(&ini, "[theme]\n\nshadows\n", error, sizeof(error)));
    TEST_ExpectString("its line", error, "line 3: expected key=value, got 'shadows'");
    GUI_IniFree(&ini);

    // Files
    SaveFileText(INI_PATH, "[dock]\r\ndocked_behind=false\r\n");
    TEST_Expect("a file is read", GUI_IniLoad(&ini, INI_PATH, error, sizeof(error)));
    TEST_ExpectString("its key, Windows line ends trimmed", GUI_IniGet(&ini, "dock", "docked_behind"), "false");
    GUI_IniFree(&ini);
    SaveFileText(INI_PATH, "[dock\n");
    TEST_Expect("a malformed file is an error", !GUI_IniLoad(&ini, INI_PATH, error, sizeof(error)));
    TEST_ExpectString("its path and line", error, INI_PATH ": line 1: section header without ']'");
    TEST_Expect("and leaves the document empty", ini.count == 0);
    TEST_Expect("a missing file is an error for GUI_IniLoad", !GUI_IniLoad(&ini, NO_PATH, error, sizeof(error)));
    TEST_Expect("and an empty document for GUI_IniLoadOrEmpty", GUI_IniLoadOrEmpty(&ini, NO_PATH, error, sizeof(error)) && ini.count == 0);

    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
