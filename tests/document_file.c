// GUI_Document's file (_document.h): open, CRLF kept on save, binary and
// missing files refused, and changes on disk: a clean document reloads, a
// dirty one gets a conflict (Reload keeps the unsaved text one undo away),
// a change within the same second is found, a deleted file is noticed.
#define IDE_SYNTAX_HL 0
#define IMPLEMENT_ALL 1
#define STB_TRUETYPE_IMPLEMENTATION
#include "3rd/stb_truetype.h"
#include "global.h"
#include "gui.h"
#include "tests/input.h"

#define DIR "bin/tests-linux/files"

int main(void)
{
    static GUI_Document doc;
    char error[128];
    MakeDirectory(DIR);

    // CRLF: \n in the document, \r\n back on disk
    const char *crlf = DIR "/crlf.sh";
    SaveFileText(crlf, "a\r\nb\r\n");
    TEST_Expect("open a CRLF file", GUI_DocOpen(&doc, crlf, error, sizeof(error)));
    TEST_Expect("it has CRLF", doc.crlf);
    TEST_ExpectString("read with \\n", doc.text, "a\nb\n");
    TEST_Expect("a shell script", doc.lang == EGUI_Lang_Shell);
    GUI_DocInsert(&doc, "x");
    TEST_Expect("save", GUI_DocSave(&doc, error, sizeof(error)));
    TEST_Expect("clean after saving", !doc.dirty);
    char *saved = LoadFileText(crlf);
    TEST_ExpectString("saved with \\r\\n", saved, "xa\r\nb\r\n");
    UnloadFileText(saved);
    TEST_Expect("no copy left beside it", !FileExists(DIR "/crlf.sh.saving~"));
    TEST_Expect("our own save is no change", GUI_DocPollDisk(&doc) == EGUI_DocDisk_Same);
    GUI_DocClose(&doc);
    remove(crlf);

    // Refused
    const char *binary = DIR "/binary";
    SaveFileData(binary, "a\0b", 3);
    TEST_Expect("a binary file is refused", !GUI_DocOpen(&doc, binary, error, sizeof(error)));
    TEST_ExpectString("with a message", error, "Binary file");
    remove(binary);
    TEST_Expect("a missing file is refused", !GUI_DocOpen(&doc, DIR "/none", error, sizeof(error)));
    TEST_Expect("a directory is refused", !GUI_DocOpen(&doc, DIR, error, sizeof(error)));

    // Changes on disk
    const char *path = DIR "/ext.c";
    SaveFileText(path, "one\ntwo\nthree\n");
    GUI_DocOpen(&doc, path, error, sizeof(error));
    GUI_DocSetCursor(&doc, GUI_DocLineStart(&doc, 2) + 2, false);
    TEST_Expect("nothing new", GUI_DocPollDisk(&doc) == EGUI_DocDisk_Same);
    SaveFileText(path, "one\nTWO changed\nthree\n");
    TEST_Expect("clean: reloaded", GUI_DocPollDisk(&doc) == EGUI_DocDisk_Reloaded);
    TEST_ExpectString("the disk's text", doc.text, "one\nTWO changed\nthree\n");
    TEST_Expect("still clean", !doc.dirty);
    TEST_Expect("the caret on the same line and column",
        GUI_DocLineOf(&doc, doc.cursor) == 2 && GUI_DocColumnOf(&doc, doc.cursor) == 2);
    // The same size, within the same second: found by the text
    SaveFileText(path, "one\nTWO CHANGED\nthree\n");
    TEST_Expect("a change of the same size in the same second", GUI_DocPollDisk(&doc) == EGUI_DocDisk_Reloaded);
    TEST_ExpectString("reloaded too", doc.text, "one\nTWO CHANGED\nthree\n");

    // Dirty: a conflict, nothing lost
    GUI_DocInsert(&doc, "MINE");
    SaveFileText(path, "theirs\n");
    TEST_Expect("dirty: a conflict", GUI_DocPollDisk(&doc) == EGUI_DocDisk_Conflict);
    TEST_Expect("marked, still dirty", doc.conflict && doc.dirty);
    TEST_Expect("the unsaved text stays", strstr(doc.text, "MINE") != NULL);
    TEST_Expect("reported once", GUI_DocPollDisk(&doc) == EGUI_DocDisk_Same);
    TEST_Expect("reload", GUI_DocReload(&doc));
    TEST_Expect("reload takes the disk's text", strcmp(doc.text, "theirs\n") == 0 && !doc.conflict && !doc.dirty);
    TEST_Expect("undo", GUI_DocUndo(&doc));
    TEST_Expect("undo brings the unsaved text back", strstr(doc.text, "MINE") != NULL && doc.dirty);

    // Keep mine: the next save writes over the disk's
    SaveFileText(path, "theirs again\n");
    TEST_Expect("another conflict", GUI_DocPollDisk(&doc) == EGUI_DocDisk_Conflict);
    GUI_DocKeepMine(&doc);
    TEST_Expect("keep mine settles it", !doc.conflict && doc.dirty);
    TEST_Expect("and saves", GUI_DocSave(&doc, error, sizeof(error)));
    saved = LoadFileText(path);
    TEST_Expect("the disk has mine", strstr(saved, "MINE") != NULL);
    UnloadFileText(saved);

    // Deleted
    remove(path);
    TEST_Expect("deleted on disk", GUI_DocPollDisk(&doc) == EGUI_DocDisk_Deleted);
    TEST_Expect("marked missing", doc.missing);
    TEST_Expect("reported once", GUI_DocPollDisk(&doc) == EGUI_DocDisk_Same);
    TEST_Expect("saving brings it back", GUI_DocSave(&doc, error, sizeof(error)) && !doc.missing);
    GUI_DocClose(&doc);
    remove(path);

    return TEST_FAILURES == 0 ? 0 : 1;
}
