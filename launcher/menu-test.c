#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "menu.h"

int main(void)
{
    struct Menu menu = { MENU_SYSTEM_INFO, MENU_BUTTONS };
    assert(menu_update(&menu, PAD_CROSS) == MENU_NO_EVENT); /* launch button held */
    assert(menu_update(&menu, 0) == MENU_NO_EVENT);
    assert(menu_update(&menu, PAD_UP) == MENU_REDRAW && menu.item == MENU_EXIT);
    assert(menu_update(&menu, PAD_UP) == MENU_NO_EVENT && menu.item == MENU_EXIT);
    assert(menu_update(&menu, PAD_CROSS) == MENU_QUIT); /* explicit Exit */
    assert(menu_update(&menu, PAD_DOWN) == MENU_REDRAW && menu.item == MENU_SYSTEM_INFO);
    assert(menu_update(&menu, 0) == MENU_NO_EVENT);
    assert(menu_update(&menu, PAD_DOWN) == MENU_REDRAW && menu.item == MENU_TEST_TOAST);
    assert(menu_update(&menu, PAD_CROSS) == MENU_SELECT);
    assert(menu_update(&menu, PAD_CROSS) == MENU_NO_EVENT);
    assert(menu_update(&menu, 0) == MENU_NO_EVENT);
    assert(menu_update(&menu, PAD_DOWN) == MENU_REDRAW && menu.item == MENU_TEST_FILE);
    assert(menu_update(&menu, PAD_CROSS | PAD_CIRCLE) == MENU_QUIT); /* no accidental write */
    assert(menu_update(&menu, PAD_UP | PAD_DOWN) == MENU_NO_EVENT);
    assert(menu_update(&menu, PAD_OPTIONS) == MENU_REDRAW);
    assert(strcmp(menu_label(MENU_TEST_FILE), "Write test file") == 0);
    char version[6];
    assert(menu_format_firmware(0x14000000u, version) && strcmp(version, "14.00") == 0);
    assert(menu_format_firmware(0x09030000u, version) && strcmp(version, "9.03") == 0);
    assert(!menu_format_firmware(0x1a000000u, version));
    assert(!menu_format_firmware(0, version));
    const char ip_good[16] = "192.168.100.200", ip_none[16] = "0.0.0.0", ip_bad[16] = "192.168.250.256";
    const char ip_loop[16] = "127.0.0.1", ip_full[16] = "111.222.111.222x";
    assert(menu_valid_ipv4(ip_good));
    assert(!menu_valid_ipv4(ip_none) && !menu_valid_ipv4(ip_bad));
    assert(!menu_valid_ipv4(ip_loop) && !menu_valid_ipv4(ip_full));
    puts("Launcher menu, firmware formatting, and IPv4 tests passed");
    return 0;
}
