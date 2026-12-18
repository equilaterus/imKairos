// UTF-8 boundary helpers (task 013): stepping, flooring and snapping byte
// offsets never stops inside a multibyte sequence. Covers ASCII and 2-, 3-
// and 4-byte codepoints.
#define IMPLEMENT_ALL
#include "gui.h"
#include "tests/input.h"

// "a" (1 byte), "ñ" (2), "€" (3), "😀" (4), "b" (1)
// Boundaries: 0 a 1 ñ 3 € 6 😀 10 b 11
static const char   TEXT[]          = "a\xC3\xB1\xE2\x82\xAC\xF0\x9F\x98\x80" "b";
static const int    BOUNDARIES[]    = { 0, 1, 3, 6, 10, 11 };
#define BOUNDARY_COUNT 6

static void ExpectInt(const char *name, int actual, int expected)
{
    char label[128];
    snprintf(label, sizeof(label), "%s: %d (expected %d)", name, actual, expected);
    TEST_Expect(label, actual == expected);
}

int main(void)
{
    const int size = StringSize(TEXT);
    ExpectInt("text size", size, 11);

    // Next/Prev walk exactly the boundaries, in both directions
    for (int i = 0; i + 1 < BOUNDARY_COUNT; i++) {
        char name[64];
        snprintf(name, sizeof(name), "next from %d", BOUNDARIES[i]);
        ExpectInt(name, GUI_Utf8Next(TEXT, size, BOUNDARIES[i]), BOUNDARIES[i + 1]);
        snprintf(name, sizeof(name), "prev from %d", BOUNDARIES[i + 1]);
        ExpectInt(name, GUI_Utf8Prev(TEXT, size, BOUNDARIES[i + 1]), BOUNDARIES[i]);
    }

    // Ends stay put
    ExpectInt("next at end",   GUI_Utf8Next(TEXT, size, size), size);
    ExpectInt("prev at start", GUI_Utf8Prev(TEXT, size, 0), 0);
    ExpectInt("next past end", GUI_Utf8Next(TEXT, size, size + 5), size);
    ExpectInt("prev before 0", GUI_Utf8Prev(TEXT, size, -3), 0);

    // From inside a sequence: Next leaves it, Prev and Floor go to its start
    ExpectInt("next inside 2-byte",  GUI_Utf8Next(TEXT, size, 2), 3);
    ExpectInt("next inside 3-byte",  GUI_Utf8Next(TEXT, size, 5), 6);
    ExpectInt("next inside 4-byte",  GUI_Utf8Next(TEXT, size, 8), 10);
    ExpectInt("prev inside 4-byte",  GUI_Utf8Prev(TEXT, size, 9), 6);
    ExpectInt("floor inside 2-byte", GUI_Utf8Floor(TEXT, size, 2), 1);
    ExpectInt("floor inside 3-byte", GUI_Utf8Floor(TEXT, size, 4), 3);
    ExpectInt("floor inside 4-byte", GUI_Utf8Floor(TEXT, size, 9), 6);
    ExpectInt("floor on boundary",   GUI_Utf8Floor(TEXT, size, 6), 6);
    ExpectInt("floor past end",      GUI_Utf8Floor(TEXT, size, 99), size);

    // Every offset floors to a boundary
    bool all_floor_on_boundary = true;
    for (int offset = 0; offset <= size; offset++) {
        int floor = GUI_Utf8Floor(TEXT, size, offset);
        bool found = false;
        for (int i = 0; i < BOUNDARY_COUNT; i++) found |= (floor == BOUNDARIES[i]);
        all_floor_on_boundary &= found;
    }
    TEST_Expect("every offset floors to a boundary", all_floor_on_boundary);

    // Next and Prev from any offset land on a boundary
    bool all_step_on_boundary = true;
    for (int offset = 0; offset <= size; offset++) {
        int next = GUI_Utf8Next(TEXT, size, offset);
        int prev = GUI_Utf8Prev(TEXT, size, offset);
        bool next_found = false, prev_found = false;
        for (int i = 0; i < BOUNDARY_COUNT; i++) {
            next_found |= (next == BOUNDARIES[i]);
            prev_found |= (prev == BOUNDARIES[i]);
        }
        all_step_on_boundary &= next_found && prev_found;
    }
    TEST_Expect("every offset steps to a boundary", all_step_on_boundary);
    ExpectInt("prev inside 2-byte", GUI_Utf8Prev(TEXT, size, 2), 1);
    ExpectInt("prev inside 3-byte", GUI_Utf8Prev(TEXT, size, 5), 3);

    // Ranges widen to whole codepoints and get ordered
    int start = 4, end = 8;
    GUI_Utf8SnapRange(TEXT, size, &start, &end);
    ExpectInt("range start widens", start, 3);
    ExpectInt("range end widens",   end, 10);
    start = 10; end = 1;
    GUI_Utf8SnapRange(TEXT, size, &start, &end);
    ExpectInt("backward range start", start, 1);
    ExpectInt("backward range end",   end, 10);
    start = 7; end = 7;
    GUI_Utf8SnapRange(TEXT, size, &start, &end);
    ExpectInt("empty range inside 4-byte start", start, 6);
    ExpectInt("empty range inside 4-byte end",   end, 6);
    start = 3; end = 3;
    GUI_Utf8SnapRange(TEXT, size, &start, &end);
    ExpectInt("empty range on boundary start", start, 3);
    ExpectInt("empty range on boundary end",   end, 3);
    start = -4; end = 50;
    GUI_Utf8SnapRange(TEXT, size, &start, &end);
    ExpectInt("range clamps start", start, 0);
    ExpectInt("range clamps end",   end, size);

    // Empty text
    ExpectInt("empty next",  GUI_Utf8Next("", 0, 0), 0);
    ExpectInt("empty prev",  GUI_Utf8Prev("", 0, 0), 0);
    ExpectInt("empty floor", GUI_Utf8Floor("", 0, 0), 0);

    // Truncated sequence at the end stays bounded by size
    const char *truncated = "a\xE2\x82";
    ExpectInt("truncated next", GUI_Utf8Next(truncated, 3, 1), 3);
    ExpectInt("truncated prev", GUI_Utf8Prev(truncated, 3, 3), 1);

    // ASCII: every byte is a boundary
    const char *ascii = "hello";
    ExpectInt("ascii next", GUI_Utf8Next(ascii, 5, 2), 3);
    ExpectInt("ascii prev", GUI_Utf8Prev(ascii, 5, 2), 1);

    return TEST_FAILURES == 0 ? 0 : 1;
}
