#ifndef PRAXIVARA_MENU_H
#define PRAXIVARA_MENU_H

#include <stdint.h>

/* Add entries here, then add their actions in launcher.c. Keep Exit last. */
#define LAUNCHER_ENTRIES(X)             \
    X(SYSTEM_INFO, "System info")      \
    X(TEST_TOAST, "Test notification") \
    X(TEST_FILE, "Write test file")    \
    X(EXIT, "Exit")

#define MENU_ENUM(id, label) MENU_##id,
enum MenuItem { LAUNCHER_ENTRIES(MENU_ENUM) MENU_COUNT };
#undef MENU_ENUM

enum MenuButton {
    PAD_UP = 0x0010, PAD_DOWN = 0x0040, PAD_OPTIONS = 0x0008,
    PAD_CIRCLE = 0x2000, PAD_CROSS = 0x4000,
    MENU_BUTTONS = PAD_UP | PAD_DOWN | PAD_OPTIONS | PAD_CIRCLE | PAD_CROSS
};
enum MenuEvent { MENU_NO_EVENT, MENU_REDRAW, MENU_SELECT, MENU_QUIT };
struct Menu { enum MenuItem item; uint32_t held; };

static inline const char *menu_label(enum MenuItem item)
{
#define MENU_LABEL(id, label) if (item == MENU_##id) return label;
    LAUNCHER_ENTRIES(MENU_LABEL)
#undef MENU_LABEL
    return "Unknown";
}

static inline enum MenuEvent menu_update(struct Menu *menu, uint32_t buttons)
{
    uint32_t pressed = (buttons & MENU_BUTTONS) & ~menu->held;
    menu->held = buttons & MENU_BUTTONS;
    if (pressed & PAD_CIRCLE)
        return MENU_QUIT;
    if (pressed & PAD_CROSS)
        return menu->item == MENU_EXIT ? MENU_QUIT : MENU_SELECT;
    if ((pressed & PAD_UP) && !(pressed & PAD_DOWN)) {
        menu->item = menu->item == 0 ? MENU_COUNT - 1 : menu->item - 1;
        return MENU_REDRAW;
    }
    if ((pressed & PAD_DOWN) && !(pressed & PAD_UP)) {
        menu->item = menu->item == MENU_COUNT - 1 ? 0 : menu->item + 1;
        return MENU_REDRAW;
    }
    return pressed & PAD_OPTIONS ? MENU_REDRAW : MENU_NO_EVENT;
}

/* The installed update version packs the major/minor digits as BCD. */
static inline int menu_format_firmware(uint32_t version, char out[6])
{
    uint32_t a = (version >> 28) & 15, b = (version >> 24) & 15;
    uint32_t c = (version >> 20) & 15, d = (version >> 16) & 15;
    if (a > 9 || b > 9 || c > 9 || d > 9 || (a == 0 && b == 0))
        return 0;
    unsigned i = 0;
    if (a != 0) out[i++] = (char)('0' + a);
    out[i++] = (char)('0' + b);
    out[i++] = '.';
    out[i++] = (char)('0' + c);
    out[i++] = (char)('0' + d);
    out[i] = '\0';
    return 1;
}

static inline int menu_valid_ipv4(const char address[16])
{
    unsigned i = 0, combined = 0, first = 0;
    for (unsigned part = 0; part < 4; ++part) {
        unsigned value = 0, digits = 0;
        while (i < 16 && address[i] >= '0' && address[i] <= '9') {
            if (++digits > 3) return 0;
            value = 10 * value + (unsigned)(address[i++] - '0');
        }
        if (!digits || value > 255 || i >= 16) return 0;
        if (part == 0) first = value;
        combined |= value;
        if (part == 3) return address[i] == '\0' && combined != 0 && first != 127;
        if (address[i++] != '.') return 0;
    }
    return 0;
}

#endif
