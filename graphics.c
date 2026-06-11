#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define ROWS 30
#define COLS 80
#define MAX_OBJECTS 50

// Canvas
char canvas[ROWS][COLS];

// Object types
#define OBJ_CIRCLE    1
#define OBJ_RECTANGLE 2
#define OBJ_LINE      3
#define OBJ_TRIANGLE  4

// Object structure
typedef struct {
    int type;
    int active;
    // For circle: x,y = center, r = radius
    // For rectangle: x,y = top-left, r = width, extra = height
    // For line: x,y = start, r = end_x, extra = end_y
    // For triangle: x,y = apex, r = base_x, extra = base_y (base width stored in r)
    int x, y, r, extra;
    char fill_char;
    char border_char;
    char id[10];
} Object;

Object objects[MAX_OBJECTS];
int obj_count = 0;

// ─── Canvas ───────────────────────────────────────────────────────────────────

void init_canvas() {
    for (int i = 0; i < ROWS; i++)
        for (int j = 0; j < COLS; j++)
            canvas[i][j] = '.';
}

void display_canvas() {
    printf("\n");
    // Top border
    printf("  +");
    for (int j = 0; j < COLS; j++) printf("-");
    printf("+\n");

    for (int i = 0; i < ROWS; i++) {
        printf("%2d|", i);
        for (int j = 0; j < COLS; j++)
            printf("%c", canvas[i][j]);
        printf("|\n");
    }

    // Bottom border
    printf("  +");
    for (int j = 0; j < COLS; j++) printf("-");
    printf("+\n");
    printf("   ");
    for (int j = 0; j < COLS; j += 5) printf("%-5d", j);
    printf("\n\n");
}

void set_pixel(int row, int col, char ch) {
    if (row >= 0 && row < ROWS && col >= 0 && col < COLS)
        canvas[row][col] = ch;
}

// ─── Drawing Functions ────────────────────────────────────────────────────────

void draw_circle(int cx, int cy, int radius, char border, char fill) {
    // Fill interior
    for (int i = cx - radius; i <= cx + radius; i++) {
        for (int j = cy - radius * 2; j <= cy + radius * 2; j++) {
            // Adjust for aspect ratio (chars are ~2x tall)
            double dx = (i - cx);
            double dy = (j - cy) / 2.0;
            double dist = sqrt(dx*dx + dy*dy);
            if (dist <= radius - 0.5)
                set_pixel(i, j, fill);
            else if (dist <= radius + 0.5)
                set_pixel(i, j, border);
        }
    }
}

void draw_rectangle(int r, int c, int width, int height, char border, char fill) {
    for (int i = r; i < r + height && i < ROWS; i++) {
        for (int j = c; j < c + width && j < COLS; j++) {
            if (i == r || i == r + height - 1 || j == c || j == c + width - 1)
                set_pixel(i, j, border);
            else
                set_pixel(i, j, fill);
        }
    }
}

void draw_line(int r1, int c1, int r2, int c2, char ch) {
    int dr = abs(r2 - r1), dc = abs(c2 - c1);
    int sr = (r1 < r2) ? 1 : -1;
    int sc = (c1 < c2) ? 1 : -1;
    int err = dr - dc;

    while (1) {
        set_pixel(r1, c1, ch);
        if (r1 == r2 && c1 == c2) break;
        int e2 = 2 * err;
        if (e2 > -dc) { err -= dc; r1 += sr; }
        if (e2 <  dr) { err += dr; c1 += sc; }
    }
}

void draw_triangle(int apex_r, int apex_c, int base_row, int half_base, char border, char fill) {
    // Three vertices: apex, bottom-left, bottom-right
    int bl_r = base_row, bl_c = apex_c - half_base;
    int br_r = base_row, br_c = apex_c + half_base;

    // Draw the three sides
    draw_line(apex_r, apex_c, bl_r, bl_c, border);
    draw_line(apex_r, apex_c, br_r, br_c, border);
    draw_line(bl_r,   bl_c,  br_r, br_c,  border);

    // Fill interior using scanline
    int height = base_row - apex_r;
    if (height <= 0) return;
    for (int row = apex_r + 1; row < base_row; row++) {
        double t = (double)(row - apex_r) / height;
        int left  = (int)(apex_c - half_base * t);
        int right = (int)(apex_c + half_base * t);
        for (int col = left + 1; col < right; col++)
            set_pixel(row, col, fill);
    }
}

// ─── Redraw All Objects ───────────────────────────────────────────────────────

void redraw_all() {
    init_canvas();
    for (int i = 0; i < obj_count; i++) {
        if (!objects[i].active) continue;
        Object *o = &objects[i];
        switch (o->type) {
            case OBJ_CIRCLE:
                draw_circle(o->x, o->y, o->r, o->border_char, o->fill_char);
                break;
            case OBJ_RECTANGLE:
                draw_rectangle(o->x, o->y, o->r, o->extra, o->border_char, o->fill_char);
                break;
            case OBJ_LINE:
                draw_line(o->x, o->y, o->r, o->extra, o->border_char);
                break;
            case OBJ_TRIANGLE:
                draw_triangle(o->x, o->y, o->r, o->extra, o->border_char, o->fill_char);
                break;
        }
    }
}

// ─── Add Objects ─────────────────────────────────────────────────────────────

void add_circle() {
    if (obj_count >= MAX_OBJECTS) { printf("Max objects reached!\n"); return; }
    Object *o = &objects[obj_count];
    o->type = OBJ_CIRCLE;
    o->active = 1;
    printf("  Center row (0-%d): ", ROWS-1); scanf("%d", &o->x);
    printf("  Center col (0-%d): ", COLS-1); scanf("%d", &o->y);
    printf("  Radius: "); scanf("%d", &o->r);
    printf("  Border char [default *]: ");
    char ch[5]; scanf("%s", ch);
    o->border_char = (ch[0] == '\0') ? '*' : ch[0];
    printf("  Fill char [default ' ']: "); scanf("%s", ch);
    o->fill_char = (ch[0] == 'n' || ch[0] == '\0') ? ' ' : ch[0];
    snprintf(o->id, 10, "C%d", obj_count + 1);
    obj_count++;
    printf("  Added circle '%s'\n", o->id);
}

void add_rectangle() {
    if (obj_count >= MAX_OBJECTS) { printf("Max objects reached!\n"); return; }
    Object *o = &objects[obj_count];
    o->type = OBJ_RECTANGLE;
    o->active = 1;
    printf("  Top-left row: "); scanf("%d", &o->x);
    printf("  Top-left col: "); scanf("%d", &o->y);
    printf("  Width: ");        scanf("%d", &o->r);
    printf("  Height: ");       scanf("%d", &o->extra);
    printf("  Border char [default *]: ");
    char ch[5]; scanf("%s", ch);
    o->border_char = ch[0] ? ch[0] : '*';
    printf("  Fill char (n=none): "); scanf("%s", ch);
    o->fill_char = (ch[0] == 'n') ? '.' : ch[0];
    snprintf(o->id, 10, "R%d", obj_count + 1);
    obj_count++;
    printf("  Added rectangle '%s'\n", o->id);
}

void add_line() {
    if (obj_count >= MAX_OBJECTS) { printf("Max objects reached!\n"); return; }
    Object *o = &objects[obj_count];
    o->type = OBJ_LINE;
    o->active = 1;
    printf("  Start row: "); scanf("%d", &o->x);
    printf("  Start col: "); scanf("%d", &o->y);
    printf("  End row: ");   scanf("%d", &o->r);
    printf("  End col: ");   scanf("%d", &o->extra);
    printf("  Line char [default *]: ");
    char ch[5]; scanf("%s", ch);
    o->border_char = ch[0] ? ch[0] : '*';
    o->fill_char = o->border_char;
    snprintf(o->id, 10, "L%d", obj_count + 1);
    obj_count++;
    printf("  Added line '%s'\n", o->id);
}

void add_triangle() {
    if (obj_count >= MAX_OBJECTS) { printf("Max objects reached!\n"); return; }
    Object *o = &objects[obj_count];
    o->type = OBJ_TRIANGLE;
    o->active = 1;
    printf("  Apex row: ");       scanf("%d", &o->x);
    printf("  Apex col: ");       scanf("%d", &o->y);
    printf("  Base row: ");       scanf("%d", &o->r);
    printf("  Half-base width: "); scanf("%d", &o->extra);
    printf("  Border char [default *]: ");
    char ch[5]; scanf("%s", ch);
    o->border_char = ch[0] ? ch[0] : '*';
    printf("  Fill char (n=none): "); scanf("%s", ch);
    o->fill_char = (ch[0] == 'n') ? '.' : ch[0];
    snprintf(o->id, 10, "T%d", obj_count + 1);
    obj_count++;
    printf("  Added triangle '%s'\n", o->id);
}

// ─── List / Delete / Modify ───────────────────────────────────────────────────

void list_objects() {
    int found = 0;
    printf("\n  %-6s %-10s %-30s\n", "ID", "Type", "Parameters");
    printf("  %-6s %-10s %-30s\n", "------", "----------", "------------------------------");
    for (int i = 0; i < obj_count; i++) {
        if (!objects[i].active) continue;
        found = 1;
        Object *o = &objects[i];
        const char *tname = (o->type==OBJ_CIRCLE)?"Circle":
                            (o->type==OBJ_RECTANGLE)?"Rectangle":
                            (o->type==OBJ_LINE)?"Line":"Triangle";
        if (o->type == OBJ_CIRCLE)
            printf("  %-6s %-10s center=(%d,%d) r=%d border='%c' fill='%c'\n",
                o->id, tname, o->x, o->y, o->r, o->border_char, o->fill_char);
        else if (o->type == OBJ_RECTANGLE)
            printf("  %-6s %-10s top-left=(%d,%d) w=%d h=%d border='%c' fill='%c'\n",
                o->id, tname, o->x, o->y, o->r, o->extra, o->border_char, o->fill_char);
        else if (o->type == OBJ_LINE)
            printf("  %-6s %-10s from=(%d,%d) to=(%d,%d) char='%c'\n",
                o->id, tname, o->x, o->y, o->r, o->extra, o->border_char);
        else
            printf("  %-6s %-10s apex=(%d,%d) base_row=%d half_base=%d border='%c' fill='%c'\n",
                o->id, tname, o->x, o->y, o->r, o->extra, o->border_char, o->fill_char);
    }
    if (!found) printf("  (no objects)\n");
    printf("\n");
}

int find_object(char *id) {
    for (int i = 0; i < obj_count; i++)
        if (objects[i].active && strcmp(objects[i].id, id) == 0)
            return i;
    return -1;
}

void delete_object() {
    list_objects();
    char id[10];
    printf("  Enter object ID to delete: "); scanf("%s", id);
    int idx = find_object(id);
    if (idx == -1) { printf("  Object '%s' not found.\n", id); return; }
    objects[idx].active = 0;
    printf("  Deleted '%s'.\n", id);
}

void modify_object() {
    list_objects();
    char id[10];
    printf("  Enter object ID to modify: "); scanf("%s", id);
    int idx = find_object(id);
    if (idx == -1) { printf("  Object '%s' not found.\n", id); return; }

    Object *o = &objects[idx];
    printf("  Modifying %s (re-enter all values):\n", id);
    o->active = 0;  // temporarily remove so redraw doesn't show it
    switch (o->type) {
        case OBJ_CIRCLE:
            printf("  New center row: ");  scanf("%d", &o->x);
            printf("  New center col: ");  scanf("%d", &o->y);
            printf("  New radius: ");      scanf("%d", &o->r);
            break;
        case OBJ_RECTANGLE:
            printf("  New top-left row: "); scanf("%d", &o->x);
            printf("  New top-left col: "); scanf("%d", &o->y);
            printf("  New width: ");        scanf("%d", &o->r);
            printf("  New height: ");       scanf("%d", &o->extra);
            break;
        case OBJ_LINE:
            printf("  New start row: "); scanf("%d", &o->x);
            printf("  New start col: "); scanf("%d", &o->y);
            printf("  New end row: ");   scanf("%d", &o->r);
            printf("  New end col: ");   scanf("%d", &o->extra);
            break;
        case OBJ_TRIANGLE:
            printf("  New apex row: ");       scanf("%d", &o->x);
            printf("  New apex col: ");       scanf("%d", &o->y);
            printf("  New base row: ");       scanf("%d", &o->r);
            printf("  New half-base width: "); scanf("%d", &o->extra);
            break;
    }
    char ch[5];
    printf("  New border char [keep '%c']: ", o->border_char);
    scanf("%s", ch); if (ch[0]) o->border_char = ch[0];
    printf("  New fill char [keep '%c']: ", o->fill_char);
    scanf("%s", ch); if (ch[0] && ch[0] != 'n') o->fill_char = ch[0];
    o->active = 1;
    printf("  Modified '%s'.\n", id);
}

// ─── Save / Load ──────────────────────────────────────────────────────────────

void save_canvas() {
    char fname[64];
    printf("  Filename (e.g. output.txt): "); scanf("%s", fname);
    FILE *f = fopen(fname, "w");
    if (!f) { printf("  Cannot open file.\n"); return; }
    for (int i = 0; i < ROWS; i++) {
        for (int j = 0; j < COLS; j++) fputc(canvas[i][j], f);
        fputc('\n', f);
    }
    fclose(f);
    printf("  Canvas saved to '%s'.\n", fname);
}

// ─── Demo ─────────────────────────────────────────────────────────────────────

void load_demo() {
    // Programmatically add demo objects
    obj_count = 0;

    // Circle
    objects[obj_count++] = (Object){OBJ_CIRCLE,    1, 10, 10, 8,  0,  '*', ' ', "C1"};
    // Rectangle
    objects[obj_count++] = (Object){OBJ_RECTANGLE, 1,  2, 30, 20, 12, '#', '+', "R1"};
    // Line (diagonal)
    objects[obj_count++] = (Object){OBJ_LINE,       1,  1,  0, 15, 60, '-', '-', "L1"};
    // Triangle
    objects[obj_count++] = (Object){OBJ_TRIANGLE,   1,  3, 55, 20, 10, '^', '~', "T1"};

    printf("  Demo loaded: circle C1, rectangle R1, line L1, triangle T1.\n");
}

// ─── Main Menu ────────────────────────────────────────────────────────────────

int main() {
    init_canvas();
    printf("\n╔══════════════════════════════════════╗\n");
    printf("║   2D Text Graphics Editor  (C lang)  ║\n");
    printf("╚══════════════════════════════════════╝\n");

    int choice;
    while (1) {
        printf("\n┌─ MENU ──────────────────────────────┐\n");
        printf("│  1. Add Circle                       │\n");
        printf("│  2. Add Rectangle                    │\n");
        printf("│  3. Add Line                         │\n");
        printf("│  4. Add Triangle                     │\n");
        printf("│  5. List Objects                     │\n");
        printf("│  6. Delete Object                    │\n");
        printf("│  7. Modify Object                    │\n");
        printf("│  8. Display Canvas                   │\n");
        printf("│  9. Save Canvas to File              │\n");
        printf("│ 10. Load Demo                        │\n");
        printf("│  0. Exit                             │\n");
        printf("└──────────────────────────────────────┘\n");
        printf("Choice: ");
        if (scanf("%d", &choice) != 1) break;

        switch (choice) {
            case 1: add_circle();    redraw_all(); display_canvas(); break;
            case 2: add_rectangle(); redraw_all(); display_canvas(); break;
            case 3: add_line();      redraw_all(); display_canvas(); break;
            case 4: add_triangle();  redraw_all(); display_canvas(); break;
            case 5: list_objects(); break;
            case 6: delete_object(); redraw_all(); display_canvas(); break;
            case 7: modify_object(); redraw_all(); display_canvas(); break;
            case 8: redraw_all(); display_canvas(); break;
            case 9: save_canvas(); break;
            case 10: load_demo(); redraw_all(); display_canvas(); break;
            case 0: printf("Goodbye!\n"); return 0;
            default: printf("Invalid choice.\n");
        }
    }
    return 0;
}
