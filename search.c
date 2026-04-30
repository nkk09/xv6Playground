#include "types.h"
#include "stat.h"
#include "user.h"
#include "fcntl.h"

// t is the target

static int contains(char *line, char *t) {
    // returns 1 if line contains t using sliding window method
    int i, j;
    int line_len = strlen(line);
    int t_len = strlen(t);

    if (t_len == 0)
        return 1;

    for (i = 0; i <= line_len - t_len; i++) {
        for (j = 0; j < t_len; j++) {
            if (line[i + j] != t[j])
                break;
        }
        if (j == t_len)
            return 1;
    }

    return 0;
}


void search(int fd, char *t, char *filename) {
    char buf[512];
    char line[512];
    int n, i, j, line_counter;

    j = 0;
    line_counter = 1;

    while ((n = read(fd, buf, sizeof(buf))) > 0) {
        for (i = 0; i < n; i++) {
            if (buf[i] == '\n' || j == 511) {
                line[j] = '\0';

                if (contains(line, t)) {
                    printf(1, "FOUND %s in line %d of %s\n", t, line_counter, filename);
                    return;
                }

                j = 0;
                line_counter++;

            } else {
                line[j++] = buf[i];
            }
        }
    }

    if (j > 0) {
        line[j] = '\0';
        if (contains(line, t)) {
            printf(1, "FOUND %s in line %d of %s\n", t, line_counter, filename);
            return;
        }
    }

    printf(1, "%s NOT FOUND\n", t);
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        printf(2, "Usage: search <filepath> <keyword>\n");
        exit();
    }

    char *filepath = argv[1];
    char *keyword  = argv[2];

    int fd = open(filepath, O_RDONLY);
    if (fd < 0) {
        printf(2, "search: cannot open %s\n", filepath);
        exit();
    }

    search(fd, keyword, filepath);

    close(fd);
    exit();
}