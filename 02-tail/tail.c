#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

void err(const char *action, const char *target) {
    char buf[512];
    int n = snprintf(buf, sizeof(buf), "./tail: %s '%s': %s\n", action, target, strerror(errno));
    if (n > 0) fwrite(buf, 1, n, stderr);
}

int write_all(const char *buf, ssize_t len) {
    for (ssize_t sent = 0; sent < len; ) {
        ssize_t w = write(1, buf + sent, len - sent);
        if (w < 0) {
            err("error writing", "standard output");
            return -1;
        }
        sent += w;
    }
    return 0;
}

int main(int argc, char const *argv[]) {
    int status = 0, has_output = 0;

    for (int i = 1; i < argc; i++) {
        int fd = open(argv[i], O_RDONLY);
        if (fd < 0) {
            char msg[512];
            int n = snprintf(msg, sizeof(msg), "./tail: cannot open '%s' for reading: %s\n", argv[i], strerror(errno));
            if (n > 0) fwrite(msg, 1, n, stderr);
            status = 1;
            continue;
        }

        char c;
        if (read(fd, &c, 0) < 0) {
            err("error reading", argv[i]);
            close(fd);
            status = 1;
            continue;
        }

        off_t size = lseek(fd, 0, SEEK_END);
        if (size < 0) {
            err("error reading", argv[i]);
            close(fd);
            status = 1;
            continue;
        }

        off_t pos = size;
        int lines = 0;
        while (pos > 0) {
            pos = lseek(fd, -1, SEEK_CUR);
            if (read(fd, &c, 1) < 0) break;
            lseek(fd, -1, SEEK_CUR);

            if (c == '\n' && pos != size - 1 && ++lines == 10) {
                lseek(fd, 1, SEEK_CUR);
                break;
            }
        }

        if (argc > 2) {
            if (has_output && write_all("\n", 1) < 0) { close(fd); return 1; }
            if (write_all("==> ", 4) < 0 || write_all(argv[i], strlen(argv[i])) < 0 || write_all(" <==\n", 5) < 0) {
                close(fd);
                return 1;
            }
            has_output = 1;
        }

        char buf[4096];
        ssize_t r;
        while ((r = read(fd, buf, sizeof(buf))) > 0) {
            if (write_all(buf, r) < 0) { close(fd); return 1; }
        }
        if (r < 0) {
            err("error reading", argv[i]);
            status = 1;
        }
        close(fd);
    }
    return status;
}
