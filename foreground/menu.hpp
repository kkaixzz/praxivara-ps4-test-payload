#pragma once
// No console dependencies: tested on the Actions host before cross-compilation.
struct Menu {
    enum Item { Info, Notify, Marker, Exit, Count };
    int selected = Info;
    void move(int direction) { selected = (selected + Count + direction) % Count; }
    void beginDemo() { selected = Info; }
    void advanceDemo() { selected = (selected + 1) % Exit; } // Never auto-select Exit.
};
