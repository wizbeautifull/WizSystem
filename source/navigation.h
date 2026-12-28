#ifndef WIZ_NAVIGATION_H
#define WIZ_NAVIGATION_H

#include <stdbool.h>

enum { GAMES, HOMEBREW, FILES, SETTINGS, APPS, WIDGETS, PAGE_COUNT };
enum { HOME = -1 };
typedef struct { int focus; int page; bool light; } Navigation;

static inline void nav_move(Navigation *n, int dx, int dy) {
    if (n->page != HOME) return;
    int x = n->focus % 3 + dx, y = n->focus / 3 + dy;
    if (x >= 0 && x < 3 && y >= 0 && y < 2) n->focus = y * 3 + x;
}
static inline void nav_open(Navigation *n, int item) {
    if (item >= 0 && item < PAGE_COUNT) {
        n->focus = item;
        n->page = item;
    }
}
static inline void nav_back(Navigation *n) { n->page = HOME; }
static inline bool nav_touch(Navigation *n, int x, int y) {
    if (n->page != HOME || x < 12 || y < 47) return false;
    int col = (x - 12) / 100, row = (y - 47) / 82;
    if (col >= 3 || row >= 2 || (x - 12) % 100 >= 96 || (y - 47) % 82 >= 76) return false;
    nav_open(n, row * 3 + col);
    return true;
}
#endif
