#include "menu.hpp"
#include <cassert>
int main() {
    Menu m; assert(m.selected == Menu::Info); m.move(-1); assert(m.selected == Menu::Exit);
    m.move(1); assert(m.selected == Menu::Info); m.move(1); assert(m.selected == Menu::Notify);
    m.beginDemo(); for (int i=0;i<24;i++) { assert(m.selected == i%3); m.advanceDemo(); }
    m.move(-1); assert(m.selected == Menu::Exit);
}
