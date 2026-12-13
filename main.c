/* Minimal PS4 homebrew. Both formats write a marker, then request a toast. */
#include <fcntl.h>
#include <stddef.h>
#include <stdint.h>

#define TEXT "Test from praxivara"
#define MARKER "/data/praxivara-test.txt"
#define ICON "cxml://psnotification/tex_default_icon_notification"

/* User-mode toast layout: https://github.com/OSM-Made/PS4-Notify */
typedef struct {
    int32_t type;
    uint32_t reserved[3];
    int32_t target_id;
    uint32_t reserved2[6];
    uint8_t use_icon;
    char message[0x400];
    char icon_uri[0x800];
    uint8_t tail[3];
} OrbisNotificationRequest;

_Static_assert(sizeof(OrbisNotificationRequest) == 0xc30, "request size");
_Static_assert(offsetof(OrbisNotificationRequest, target_id) == 0x10, "target ID");
_Static_assert(offsetof(OrbisNotificationRequest, use_icon) == 0x2c, "icon flag");
_Static_assert(offsetof(OrbisNotificationRequest, message) == 0x2d, "message");
_Static_assert(offsetof(OrbisNotificationRequest, icon_uri) == 0x42d, "icon URI");

#define TOAST { .type = 0, .target_id = -1, .use_icon = 1, \
                .message = TEXT, .icon_uri = ICON }

#ifdef RAW_BIN
#include <sys/syscall.h>

/* The raw format has no CRT or imported symbols. Request only normal file
 * operations; if the loader context denies access, return an error. */
static inline long file_call(long number, long a, long b, long c)
{
    __asm__ volatile("syscall\n\tjnc 1f\n\tneg %%rax\n1:"
                     : "+a"(number) : "D"(a), "S"(b), "d"(c)
                     : "rcx", "r11", "cc", "memory");
    return number;
}

static int write_once(const char *path, int flags, int mode,
                      const void *data, size_t len)
{
    long fd = file_call(SYS_open, (long)path, flags, mode);
    if (fd < 0) return 1;
    long n = file_call(SYS_write, fd, (long)data, (long)len);
    long closed = file_call(SYS_close, fd, 0, 0);
    return n != (long)len || closed != 0;
}

__attribute__((section(".text.entry"), used))
int bin_entry(void)
{
    static const OrbisNotificationRequest request = TOAST;
    int marker = write_once(MARKER, O_WRONLY | O_CREAT | O_TRUNC | O_NOFOLLOW,
                            0644, TEXT, sizeof(TEXT) - 1);
    /* This is the user-mode toast endpoint used by the libkernel wrapper.
     * Send one whole request even if the marker failed. */
    int toast = write_once("/dev/notification0", O_WRONLY | O_NONBLOCK, 0,
                           &request, sizeof(request));
    return marker | (toast << 1);
}
#else
#include <stdio.h>
#include <unistd.h>

/* This import is supplied by libkernel through the payload SDK. */
extern int sceKernelSendNotificationRequest(int, void *, size_t, int);

int main(void)
{
    OrbisNotificationRequest request = TOAST;
    int marker = 1;
    int fd = open(MARKER, O_WRONLY | O_CREAT | O_TRUNC | O_NOFOLLOW, 0644);
    if (fd < 0) {
        perror(MARKER);
    } else {
        ssize_t n = write(fd, TEXT, sizeof(TEXT) - 1);
        int closed = close(fd);
        marker = n != (ssize_t)(sizeof(TEXT) - 1) || closed != 0;
        if (marker) fprintf(stderr, "Incomplete write to %s\n", MARKER);
    }
    int toast = sceKernelSendNotificationRequest(0, &request, sizeof(request), 0);
    if (toast != 0) fprintf(stderr, "Notification result: %d\n", toast);
    return marker | ((toast != 0) << 1);
}
#endif
