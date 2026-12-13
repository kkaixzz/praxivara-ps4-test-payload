/*
 * praxivara-ps4-test-payload
 *
 * Minimal PS4 homebrew payload (ELF) built with the open-source
 * ps4-payload-sdk (https://github.com/ps4-payload-dev/sdk).
 *
 * What it does: when an ELF loader (elfldr, GoldHEN, ...) runs this file on a
 * jailbroken PS4, it shows the system notification popup "Test from praxivara"
 * and then exits.
 */

#include <stddef.h>
#include <string.h>

/* Text shown in the on-screen notification popup. */
#define NOTIFY_TEXT "Test from praxivara"

/*
 * Layout of the request structure expected by the kernel notification service.
 * The first 45 bytes are unused/reserved, the text follows as a C string.
 */
typedef struct notify_request {
  char reserved[45];
  char message[3075];
} notify_request_t;

/* Provided by libkernel on the console (resolved at load time by the SDK). */
int sceKernelSendNotificationRequest(int, notify_request_t *, size_t, int);

int main(void) {
  notify_request_t req;

  /* Zero everything so the reserved bytes and string terminator are clean. */
  memset(&req, 0, sizeof req);

  /* Copy the text, always leaving room for the terminating NUL. */
  strncpy(req.message, NOTIFY_TEXT, sizeof req.message - 1);

  /* Ask the system to pop up the notification. */
  return sceKernelSendNotificationRequest(0, &req, sizeof req, 0);
}
