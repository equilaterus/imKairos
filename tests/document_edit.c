// GUI_Document (_document.h): typing and undo in steps, selection, moves by
// characters, words and lines (columns with tabs), UTF-8, indentation with
// Enter, Tab and Backspace, and find. On real files.
#define IDE_SYNTAX_HL 0
#define IMPLEMENT_ALL 1
#define STB_TRUETYPE_IMPLEMENTATION
#include "3rd/stb_truetype.h"
#include "global.h"
#include "gui.h"
#include "tests/input.h"

#define DIR "bin/tests-linux/files"

// Writes `text` as DIR/`name` and opens it
static bool OpenText(GUI_Document *doc, const char *name, const char *text)
{
    char path[256], error[128];
    MakeDirectory(DIR);
    snprintf(path, sizeof(path), DIR "/%s", name);
    SaveFileText(path, (char *)text);
    return GUI_DocOpen(doc, path, error, sizeof(error));
}

static void Close(GUI_Document *doc)
{
    char path[GUI_DOC_PATH_MAX];
    snprintf(path, sizeof(path), "%s", doc->path);
    GUI_DocClose(doc);
    remove(path);
}

int main(void)
{
    static GUI_Document doc;

    // Typing within a second is one undo step; a pause starts another
    TEST_Expect("open a.c", OpenText(&doc, "a.c", "int x;\n"));
    TEST_Expect("a.c is C", doc.lang == EGUI_Lang_C);
    TEST_Expect("two lines (the last one empty)", doc.line_count == 2);
    GUI_DocMove(&doc, EGUI_DocMove_LineEnd, false);
    GUI_DocInsert(&doc, " ");
    GUI_DocInsert(&doc, "/");   TEST_CLOCK += 0.1;
    GUI_DocInsert(&doc, "/");   TEST_CLOCK += 0.1;
    GUI_DocInsert(&doc, "a");
    TEST_ExpectString("typed", doc.text, "int x; //a\n");
    TEST_Expect("dirty after typing", doc.dirty);
    TEST_Expect("undo", GUI_DocUndo(&doc));
    TEST_ExpectString("one undo takes the typing", doc.text, "int x;\n");
    TEST_Expect("clean again: the saved text", !doc.dirty);
    TEST_Expect("the caret where it was", doc.cursor == 6);
    TEST_Expect("redo", GUI_DocRedo(&doc));
    TEST_ExpectString("redo brings it back", doc.text, "int x; //a\n");
    TEST_CLOCK += 5;
    GUI_DocInsert(&doc, "b");
    GUI_DocUndo(&doc);
    TEST_ExpectString("after a pause, a step of its own", doc.text, "int x; //a\n");
    Close(&doc);

    // Selection
    OpenText(&doc, "b.txt", "hello world\nsecond line\n");
    GUI_DocSelectWord(&doc, 7);
    char *word = GUI_DocCopySelection(&doc);
    TEST_ExpectString("select a word", word, "world");
    free(word);
    GUI_DocInsert(&doc, "there");
    TEST_ExpectString("typing replaces the selection", doc.text, "hello there\nsecond line\n");
    GUI_DocMove(&doc, EGUI_DocMove_DocStart, false);
    GUI_DocMove(&doc, EGUI_DocMove_Down, true);
    char *line = GUI_DocCopySelection(&doc);
    TEST_ExpectString("Shift+Down selects a line", line, "hello there\n");
    free(line);
    GUI_DocSelectAll(&doc);
    GUI_DocBackspace(&doc, false);
    TEST_Expect("select all and erase: empty", doc.length == 0 && doc.line_count == 1);
    GUI_DocUndo(&doc);
    TEST_ExpectString("undo the erase", doc.text, "hello there\nsecond line\n");
    Close(&doc);

    // Moves
    OpenText(&doc, "c.c", "    int long_name;\n\tx\nend");
    GUI_DocMove(&doc, EGUI_DocMove_LineStart, false);
    TEST_Expect("Home: the first non-blank", doc.cursor == 4);
    GUI_DocMove(&doc, EGUI_DocMove_LineStart, false);
    TEST_Expect("Home again: column 0", doc.cursor == 0);
    GUI_DocSetCursor(&doc, 4, false);
    GUI_DocMove(&doc, EGUI_DocMove_WordRight, false);
    TEST_Expect("a word right", doc.cursor == 8);
    GUI_DocMove(&doc, EGUI_DocMove_WordRight, false);
    TEST_Expect("long_name is one word", doc.cursor == 17);
    GUI_DocSetCursor(&doc, GUI_DocLineStart(&doc, 1) + 1, false);
    TEST_Expect("a tab goes to column 4", GUI_DocColumnOf(&doc, doc.cursor) == 4);
    GUI_DocMove(&doc, EGUI_DocMove_Up, false);
    TEST_Expect("Up keeps the column", doc.cursor == 4);
    GUI_DocMove(&doc, EGUI_DocMove_Down, false);
    GUI_DocMove(&doc, EGUI_DocMove_Down, false);
    TEST_Expect("Down to a short line: its end, column kept for later",
        GUI_DocLineOf(&doc, doc.cursor) == 2 && GUI_DocColumnOf(&doc, doc.cursor) == 3);
    GUI_DocMove(&doc, EGUI_DocMove_DocEnd, false);
    TEST_Expect("Ctrl+End: the end", doc.cursor == doc.length);
    Close(&doc);

    // UTF-8
    OpenText(&doc, "u.txt", "a\xC3\xB1" "b");
    GUI_DocSetCursor(&doc, 1, false);
    GUI_DocMove(&doc, EGUI_DocMove_Right, false);
    TEST_Expect("Right over a two-byte character", doc.cursor == 3);
    TEST_Expect("it is one column", GUI_DocColumnOf(&doc, doc.cursor) == 2);
    GUI_DocBackspace(&doc, false);
    TEST_ExpectString("Backspace erases the whole character", doc.text, "ab");
    Close(&doc);

    // Indentation
    OpenText(&doc, "d.c", "void f(void) {\n    x();\n}\n");
    GUI_DocSetCursor(&doc, 14, false);
    GUI_DocNewline(&doc);
    TEST_Expect("Enter after { indents one level", strncmp(doc.text, "void f(void) {\n    \n", 20) == 0);
    GUI_DocBackspace(&doc, false);
    TEST_Expect("Backspace in the indentation: a whole level", strncmp(doc.text, "void f(void) {\n\n", 16) == 0);
    GUI_DocTab(&doc, false);
    TEST_Expect("Tab: one level of spaces", strncmp(doc.text, "void f(void) {\n    \n", 20) == 0);
    GUI_DocSelectAll(&doc);
    GUI_DocTab(&doc, false);
    TEST_Expect("Tab on a selection indents every line", strncmp(doc.text, "    void f(void) {", 18) == 0);
    GUI_DocTab(&doc, true);
    GUI_DocTab(&doc, true);
    TEST_Expect("Shift+Tab outdents them", strncmp(doc.text, "void f(void) {\n\nx();\n}", 22) == 0);
    Close(&doc);
    OpenText(&doc, "Makefile", "all:\n");
    TEST_Expect("a Makefile indents with tabs", doc.use_tabs);
    GUI_DocMove(&doc, EGUI_DocMove_DocEnd, false);
    GUI_DocTab(&doc, false);
    TEST_ExpectString("Tab in a Makefile", doc.text, "all:\n\t");
    Close(&doc);

    // Find
    OpenText(&doc, "e.txt", "foo bar Foo bar foo");
    TEST_Expect("matches without case", GUI_DocCountMatches(&doc, "foo", false) == 3);
    TEST_Expect("matches with case", GUI_DocCountMatches(&doc, "foo", true) == 2);
    TEST_Expect("find at the caret", GUI_DocFind(&doc, "foo", true, false) && doc.anchor == 0);
    TEST_Expect("find the next", GUI_DocFind(&doc, "foo", true, false) && doc.anchor == 8);
    TEST_Expect("and the next", GUI_DocFind(&doc, "foo", true, false) && doc.anchor == 16);
    TEST_Expect("find wraps", GUI_DocFind(&doc, "foo", true, false) && doc.anchor == 0);
    TEST_Expect("backward wraps", GUI_DocFind(&doc, "foo", false, false) && doc.anchor == 16);
    TEST_Expect("nothing found", !GUI_DocFind(&doc, "nothing", true, false));
    Close(&doc);

    // The syntax state of each line
    OpenText(&doc, "f.c", "a /* open\nstill\n*/ b\n");
    TEST_Expect("line 1 starts in the comment", GUI_DocSyntaxState(&doc, 1) == GUI_SYNTAX_IN_COMMENT);
    TEST_Expect("line 3 does not", GUI_DocSyntaxState(&doc, 3) == GUI_SYNTAX_NORMAL);
    GUI_DocSetCursor(&doc, 2, false);
    GUI_DocDelete(&doc, false);
    TEST_Expect("an edit updates the states", GUI_DocSyntaxState(&doc, 1) == GUI_SYNTAX_NORMAL);
    Close(&doc);

    return TEST_FAILURES == 0 ? 0 : 1;
}
