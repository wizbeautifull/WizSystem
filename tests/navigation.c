#include <assert.h>
#include "../source/navigation.h"
int main(void) {
    Navigation n={GAMES,HOME,false};
    nav_move(&n,-1,0); assert(n.focus==GAMES);
    nav_move(&n,1,0); assert(n.focus==HOMEBREW);
    nav_move(&n,0,1); assert(n.focus==APPS);
    nav_move(&n,0,1); assert(n.focus==APPS);
    assert(nav_touch(&n,312,80)==false);
    assert(nav_touch(&n,109,48)==false);
    assert(nav_touch(&n,12,130) && n.page==SETTINGS);
    nav_back(&n); assert(n.page==HOME);
    assert(nav_touch(&n,212,130) && n.page==WIDGETS);
    nav_back(&n); nav_open(&n,9); assert(n.page==HOME);
    return 0;
}
