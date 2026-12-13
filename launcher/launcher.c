/* User-mode PS4 launcher. No kernel patches, focus changes, or loader bootstrap. */
#include <sys/types.h>
#include <sys/mount.h>
#include <sys/syscall.h>
#include <errno.h>
#include <fcntl.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>
#include "menu.h"

#define TITLE "Praxivara Launcher"
#define TEST_TEXT "Test from praxivara"
#define MARKER "/data/praxivara-launcher-test.txt"
#define ICON "cxml://psnotification/tex_default_icon_notification"

/* Same toast ABI and device as the raw test confirmed on FW 14.00. */
typedef struct {
    int32_t type;
    uint32_t reserved[3];
    int32_t target_id;
    uint32_t reserved2[6];
    uint8_t use_icon;
    char message[0x400];
    char icon_uri[0x800];
    uint8_t tail[3];
} Notification;
_Static_assert(sizeof(Notification) == 0xc30, "notification ABI size");
_Static_assert(offsetof(Notification, target_id) == 0x10, "notification target");
_Static_assert(offsetof(Notification, use_icon) == 0x2c, "notification icon flag");
_Static_assert(offsetof(Notification, message) == 0x2d, "notification text");
_Static_assert(offsetof(Notification, icon_uri) == 0x42d, "notification icon");

/* FreeBSD x86-64 syscall convention, as in the working raw test. */
static inline long call3(long n, long a, long b, long c)
{
    __asm__ volatile("syscall\n\tjnc 1f\n\tneg %%rax\n1:"
                     : "+a"(n) : "D"(a), "S"(b), "d"(c)
                     : "rcx", "r11", "cc", "memory");
    return n;
}

static void zero_bytes(void *buffer, size_t bytes)
{
    volatile unsigned char *p = buffer;
    while (bytes-- != 0) *p++ = 0;
}

struct Text { char *out; size_t left; };
static void append(struct Text *text, const char *word)
{
    while (text->left > 1 && *word) {
        *text->out++ = *word++;
        --text->left;
    }
    *text->out = '\0';
}

static void append_number(struct Text *text, uint64_t number)
{
    char reversed[20];
    size_t n = 0;
    do {
        reversed[n++] = (char)('0' + number % 10);
        number /= 10;
    } while (number != 0);
    while (n && text->left > 1) {
        *text->out++ = reversed[--n];
        --text->left;
    }
    *text->out = '\0';
}

static long write_once(const char *path, int flags, int mode, const void *data, size_t size)
{
    long fd = call3(SYS_open, (long)path, flags, mode);
    if (fd < 0) return fd;
    long bytes = call3(SYS_write, fd, (long)data, (long)size);
    long closed = call3(SYS_close, fd, 0, 0);
    if (bytes < 0) return bytes;
    return bytes == (long)size ? closed : -EIO;
}

static long toast(const char *message)
{
    Notification request;
    zero_bytes(&request, sizeof(request));
    request.type = 0;
    request.target_id = -1;
    request.use_icon = 1;
    struct Text msg = { request.message, sizeof(request.message) };
    struct Text icon = { request.icon_uri, sizeof(request.icon_uri) };
    append(&msg, message);
    append(&icon, ICON);
    return write_once("/dev/notification0", O_WRONLY | O_NONBLOCK, 0,
                      &request, sizeof(request));
}

static long show_menu(enum MenuItem item)
{
    char message[112];
    struct Text text = { message, sizeof(message) };
    append(&text, TITLE "\n");
    append_number(&text, (unsigned)item + 1);
    append(&text, "/");
    append_number(&text, MENU_COUNT);
    append(&text, "  ");
    append(&text, menu_label(item));
    append(&text, "\nUp/Down: move  X: select  O: exit");
    return toast(message);
}

/* Resolve named user-mode exports in the existing process. */
#define ORBIS_DYNLIB_DLSYM 591
static void *symbol(int module, const char *name)
{
    void *address = NULL;
    if (module < 0 || call3(ORBIS_DYNLIB_DLSYM, module, (long)name, (long)&address) != 0)
        return NULL;
    return address;
}
static void *kernel_export(const char *name)
{
    void *fn = symbol(1, name);
    return fn ? fn : symbol(0x2001, name);
}

typedef int (*LoadModule)(const char *, size_t, const void *, unsigned, void *, int *);
static int load_module(const char *basename, const char *full_path)
{
    LoadModule load = (LoadModule)kernel_export("sceKernelLoadStartModule");
    if (!load) return -1;
    int module = load(full_path, 0, NULL, 0, NULL, NULL);
    return module >= 0 ? module : load(basename, 0, NULL, 0, NULL, NULL);
}

/* OpenOrbis OrbisPadData: buttons at byte 0 and connected at 0x4c. */
struct PadData {
    _Alignas(16) uint32_t buttons;
    unsigned char unused[0x4c - sizeof(uint32_t)];
    uint8_t connected;
    unsigned char tail[256 - 0x4d];
};
_Static_assert(offsetof(struct PadData, connected) == 0x4c, "pad connection ABI");
_Static_assert(sizeof(struct PadData) == 256, "pad output capacity");
struct Pad {
    int handle;
    int owned;
    int (*read)(int, struct PadData *);
    int (*close)(int);
};

static const char *pad_start(struct Pad *pad)
{
    int us = load_module("libSceUserService.sprx", "/system/common/lib/libSceUserService.sprx");
    if (us < 0) return "User service unavailable";
    int (*user_init)(void *) = (int (*)(void *))symbol(us, "sceUserServiceInitialize");
    int (*foreground)(int32_t *) = (int (*)(int32_t *))symbol(us, "sceUserServiceGetForegroundUser");
    int (*initial)(int32_t *) = (int (*)(int32_t *))symbol(us, "sceUserServiceGetInitialUser");
    if (!foreground && !initial) return "User service exports unavailable";
    if (user_init) (void)user_init(NULL); /* may already be initialized */
    int32_t user = -1;
    if (!foreground || foreground(&user) != 0 || user < 0) {
        if (!initial || initial(&user) != 0 || user < 0) return "No signed-in controller user";
    }

    int mod = load_module("libScePad.sprx", "/system/common/lib/libScePad.sprx");
    if (mod < 0) return "Controller library unavailable";
    int (*init)(void) = (int (*)(void))symbol(mod, "scePadInit");
    int (*open_pad)(int32_t, int32_t, int32_t, void *) =
        (int (*)(int32_t, int32_t, int32_t, void *))symbol(mod, "scePadOpen");
    int (*get_pad)(int32_t, uint32_t, uint32_t) =
        (int (*)(int32_t, uint32_t, uint32_t))symbol(mod, "scePadGetHandle");
    pad->read = (int (*)(int, struct PadData *))symbol(mod, "scePadReadState");
    pad->close = (int (*)(int))symbol(mod, "scePadClose");
    if (!init || !pad->read || ((!open_pad || !pad->close) && !get_pad))
        return "Controller exports unavailable";
    (void)init(); /* a shared loader process can have libScePad initialized */
    if (get_pad) pad->handle = get_pad(user, 0, 0);
    if (pad->handle < 0 && open_pad && pad->close) {
        pad->handle = open_pad(user, 0, 0, NULL);
        pad->owned = pad->handle >= 0;
    }
    return pad->handle < 0 ? "No controller handle in this loader" : NULL;
}

static int sleep_tick(void)
{
    struct timespec request = { .tv_sec = 0, .tv_nsec = 50000000 };
    struct timespec remaining;
    for (;;) {
        long ret = call3(SYS_nanosleep, (long)&request, (long)&remaining, 0);
        if (ret != -EINTR) return ret == 0;
        request = remaining;
    }
}

static int firmware(char text[6])
{
    uint32_t version = 0;
    int (*update)(uint32_t *) = (int (*)(uint32_t *))kernel_export("sysKernelGetUpdVersion");
    if (update && update(&version) == 0 && menu_format_firmware(version, text)) return 1;
    int (*ctl)(const char *, void *, size_t *, const void *, size_t) =
        (int (*)(const char *, void *, size_t *, const void *, size_t))kernel_export("sysctlbyname");
    size_t bytes = sizeof(version);
    return ctl && ctl("machdep.upd_version", &version, &bytes, NULL, 0) == 0 &&
           bytes == sizeof(version) && menu_format_firmware(version, text);
}

static int free_mib(uint64_t *mib)
{
    union { struct statfs fs; unsigned char space[1024]; } out;
    zero_bytes(&out, sizeof(out));
    if (call3(SYS_statfs, (long)"/data", (long)&out, 0) != 0 ||
        out.fs.f_version != STATFS_VERSION || out.fs.f_bsize == 0)
        return 0;
    uint64_t blocks = out.fs.f_bavail > 0 ? (uint64_t)out.fs.f_bavail : 0;
    if (blocks > UINT64_MAX / out.fs.f_bsize) return 0;
    *mib = (blocks * out.fs.f_bsize) >> 20;
    return 1;
}

/* Local IPv4 only; no sockets or outgoing requests. */
static int read_ipv4(char address[16])
{
    int module = load_module("libSceNetCtl.sprx", "/system/common/lib/libSceNetCtl.sprx");
    if (module < 0) return 0;
    int (*info)(int, void *) = (int (*)(int, void *))symbol(module, "sceNetCtlGetInfo");
    if (!info) return 0;
    _Alignas(8) char record[256]; /* OrbisNetCtlInfo: IP field starts at byte 0 */
    zero_bytes(record, sizeof(record));
    int ret = info(14, record);
    if (ret != 0) {
        int (*init)(void) = (int (*)(void))symbol(module, "sceNetCtlInit");
        void (*term)(void) = (void (*)(void))symbol(module, "sceNetCtlTerm");
        if (!init || !term || init() != 0) return 0;
        zero_bytes(record, sizeof(record));
        ret = info(14, record);
        term();
    }
    if (ret != 0 || !menu_valid_ipv4(record)) return 0;
    for (unsigned i = 0; i < 16; ++i) address[i] = record[i];
    return 1;
}

static void show_system_info(void)
{
    char message[160], version[6], address[16];
    uint64_t mib;
    struct Text text = { message, sizeof(message) };
    append(&text, "System info\nFW: ");
    append(&text, firmware(version) ? version : "unavailable");
    append(&text, " | /data: ");
    if (free_mib(&mib)) {
        append_number(&text, mib);
        append(&text, " MiB free");
    } else {
        append(&text, "unavailable");
    }
    append(&text, "\nIPv4: ");
    append(&text, read_ipv4(address) ? address : "unavailable");
    (void)toast(message);
}

static void run_action(enum MenuItem item)
{
    if (item == MENU_SYSTEM_INFO) show_system_info();
    if (item == MENU_TEST_TOAST) (void)toast(TEST_TEXT);
    if (item == MENU_TEST_FILE) {
        long ret = write_once(MARKER, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW,
                              0644, TEST_TEXT, sizeof(TEST_TEXT) - 1);
        if (ret == 0) (void)toast("Test file written:\n" MARKER);
        else if (ret == -EEXIST) (void)toast("Test file already exists; left unchanged.");
        else (void)toast("Could not write the test file in /data.");
    }
}

static void unavailable(const char *reason)
{
    char message[128];
    struct Text text = { message, sizeof(message) };
    append(&text, TITLE "\n");
    append(&text, reason);
    append(&text, ". Launcher closed.");
    (void)toast(message);
}

/* Just like the original raw test: the loader calls bin_entry at byte zero. */
__attribute__((section(".text.entry"), used, visibility("hidden"))) int bin_entry(void)
{
    struct Menu menu = { MENU_SYSTEM_INFO, MENU_BUTTONS };
    if (show_menu(menu.item) != 0) return 1;
    struct Pad pad;
    pad.handle = -1;
    pad.owned = 0;
    const char *reason = pad_start(&pad);
    if (reason) {
        unavailable(reason);
        return 2;
    }

    struct PadData sample;
    zero_bytes(&sample, sizeof(sample));
    unsigned lost = 0, cooldown = 15; /* 50 ms ticks */
    int redraw = 0, result = 0;
    for (;;) {
        sample.connected = 0;
        sample.buttons = 0;
        if (pad.read(pad.handle, &sample) < 0 || !sample.connected) {
            menu.held = MENU_BUTTONS; /* don't trigger a held button on reconnect */
            if (++lost >= 160) { reason = "Controller not responding"; result = 3; break; }
        } else {
            lost = 0;
            enum MenuEvent event = menu_update(&menu, sample.buttons);
            if (event == MENU_QUIT) break;
            if (event == MENU_SELECT) {
                run_action(menu.item);
                redraw = 1;
                cooldown = 64; /* let the action toast show first */
            } else if (event == MENU_REDRAW) {
                redraw = 1;
            }
        }
        if (cooldown) --cooldown;
        if (redraw && !cooldown) {
            if (show_menu(menu.item) == 0) {
                redraw = 0;
                cooldown = 15;
            } else {
                cooldown = 20; /* transient notification contention; retry gently */
            }
        }
        if (!sleep_tick()) { reason = "Controller polling could not sleep"; result = 4; break; }
    }
    /* Close only a handle opened by us; don't tear down shared services. */
    if (pad.owned) (void)pad.close(pad.handle);
    if (reason) unavailable(reason);
    else (void)toast(TITLE "\nClosed.");
    return result;
}
