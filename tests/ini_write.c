// Writing INI files (_ini.h, task 21-A), as `simpler`'s: a file loaded and
// saved again is the same, comments (also at the end of a line) and unknown
// keys included; GUI_IniSet changes a value in place (its comment stays) or
// adds the key at the end of its section, and the section after a blank line
// if missing; GUI_IniRemove, GUI_IniClearSection and GUI_IniRemoveSection
// take lines out; GUI_IniSave replaces the file whole.
#define IDE_SYNTAX_HL 0
#define IMPLEMENT_ALL 1
#define STB_TRUETYPE_IMPLEMENTATION
#include "3rd/stb_truetype.h"
#include "global.h"
#include "gui.h"
#include "tests/input.h"

#define INI_PATH    "bin/tests-linux/ini_write.ini"

static const char *sample =
    "; GUI settings\n"
    "[theme]   ; how it looks\n"
    "shadows=true          ; GUI_SHADOWS\n"
    "unknown=kept\n"
    "\n"
    "[dock]\n"
    "# behind the floating windows\n"
    "docked_behind=false\n";

// The document as text is `expected`
static bool Is(const GUI_Ini *ini, const char *expected)
{
    char *text  = GUI_IniSerialize(ini);
    bool same   = strcmp(text, expected) == 0;
    if (!same) printf("got:\n%s---\n", text);
    free(text);
    return same;
}

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_ERROR);
    InitWindow(800, 450, "GUI test: writing INI files");
    SetTargetFPS(60);

    GUI_Ini ini;
    char error[256] = "";

    // A round trip keeps every line and comment
    GUI_IniInit(&ini);
    TEST_Expect("the sample parses", GUI_IniParse(&ini, sample, error, sizeof(error)));
    TEST_Expect("as text it is the same", Is(&ini, sample));
    TEST_Expect("saved", GUI_IniSave(&ini, INI_PATH));
    GUI_IniFree(&ini);
    char *saved = LoadFileText(INI_PATH);
    TEST_ExpectString("the file is the same", saved, sample);
    UnloadFileText(saved);
    TEST_Expect("no temporary file is left", !FileExists(INI_PATH ".tmp"));

    // Edits
    TEST_Expect("loaded", GUI_IniLoad(&ini, INI_PATH, error, sizeof(error)));
    GUI_IniSet(&ini, "theme", "shadows", "false");
    GUI_IniSet(&ini, "theme", "borders", "false");
    GUI_IniSetInt64(&ini, "window", "width", -320);
    TEST_Expect("a value changes in place, its comment stays; a new key ends its section; a new section after a blank line", Is(&ini,
        "; GUI settings\n"
        "[theme]   ; how it looks\n"
        "shadows=false          ; GUI_SHADOWS\n"
        "unknown=kept\n"
        "borders=false\n"
        "\n"
        "[dock]\n"
        "# behind the floating windows\n"
        "docked_behind=false\n"
        "\n"
        "[window]\n"
        "width=-320\n"));
    int64_t width = 0;
    TEST_Expect("read back", GUI_IniGetInt64(&ini, "window", "width", &width) && width == -320);
    TEST_ExpectString("a fallback for a missing key", GUI_IniGetOr(&ini, "window", "height", "240"), "240");
    TEST_Expect("sections", GUI_IniHasSection(&ini, "window") && !GUI_IniHasSection(&ini, "monitor"));

    GUI_IniRemove(&ini, "theme", "unknown");
    GUI_IniClearSection(&ini, "dock");
    GUI_IniRemoveSection(&ini, "window");
    TEST_Expect("a key removed, a section cleared (its comments stay), a section removed", Is(&ini,
        "; GUI settings\n"
        "[theme]   ; how it looks\n"
        "shadows=false          ; GUI_SHADOWS\n"
        "borders=false\n"
        "\n"
        "[dock]\n"
        "# behind the floating windows\n"
        "\n"));
    TEST_Expect("saved over the old file", GUI_IniSave(&ini, INI_PATH));
    GUI_IniFree(&ini);
    TEST_Expect("and read again", GUI_IniLoad(&ini, INI_PATH, error, sizeof(error)));
    TEST_ExpectString("with the change", GUI_IniGet(&ini, "theme", "shadows"), "false");
    GUI_IniFree(&ini);

    // An empty document
    GUI_IniInit(&ini);
    GUI_IniSet(&ini, "dock", "docked_behind", "true");
    TEST_Expect("a key in an empty document: its section first, no blank line", Is(&ini, "[dock]\ndocked_behind=true\n"));
    GUI_IniFree(&ini);

    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
