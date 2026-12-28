/* Ning: fixed userspace-reboot helper. No shell or caller-supplied commands. */
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/sysctl.h>
#include <sys/types.h>
#include <unistd.h>

extern int reboot3(uint64_t flags, ...);
#define C27_USERSPACE_REBOOT UINT64_C(0x2000000000000000)

/* Caller check: only SpringBoard may trigger the fixed reboot action.
   Resolve the parent executable via KERN_PROCARGS2 and require the
   SpringBoard bundle binary; arbitrary local processes (any uid) that
   exec this setuid helper directly are refused. */
static int C27ParentIsSpringBoard(void) {
    pid_t parent = getppid();
    if (parent <= 1) return 0;
    int mib[3] = {CTL_KERN, KERN_PROCARGS2, (int)parent};
    size_t size = 0;
    if (sysctl(mib, 3, NULL, &size, NULL, 0) != 0 || size < sizeof(int) + 2 || size > 65536) return 0;
    char buffer[65536];
    if (size > sizeof(buffer) || sysctl(mib, 3, buffer, &size, NULL, 0) != 0) return 0;
    /* Layout: int argc, then NUL-terminated executable path. */
    const char *path = buffer + sizeof(int);
    size_t max = size - sizeof(int);
    size_t len = 0;
    while (len < max && path[len]) len++;
    if (len == 0 || len == max) return 0;
    static const char suffix[] = "/SpringBoard.app/SpringBoard";
    size_t slen = sizeof(suffix) - 1;
    return len >= slen && memcmp(path + len - slen, suffix, slen) == 0;
}

int main(int argc, char **argv) {
    if (argc != 2 || strcmp(argv[1], "--userspace")) {
        fprintf(stderr, "C27PowerHelper: expected --userspace\n");
        return 64;
    }
    if (!C27ParentIsSpringBoard()) {
        fprintf(stderr, "C27PowerHelper: caller is not SpringBoard\n");
        return 77;
    }
    /* RootHide performs setuid check-in before main. Do not assume it worked. */
    if (geteuid() != 0) {
        fprintf(stderr, "C27PowerHelper: root unavailable uid=%u euid=%u\n", (unsigned)getuid(), (unsigned)geteuid());
        return 77;
    }
    if (getuid() != 0 && setuid(0) != 0) {
        fprintf(stderr, "C27PowerHelper: setuid failed errno=%d\n", errno);
        return 78;
    }
    if (getuid() != 0 || geteuid() != 0) {
        fprintf(stderr, "C27PowerHelper: root identity not established\n");
        return 79;
    }
    if (reboot3(C27_USERSPACE_REBOOT) != 0) {
        fprintf(stderr, "C27PowerHelper: userspace reboot failed errno=%d (%s)\n", errno, strerror(errno));
        return 80;
    }
    return 0;
}
