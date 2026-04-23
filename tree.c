#include "types.h"
#include "stat.h"
#include "user.h"
#include "fs.h"

#define MAX_PATH 512

static int
isdot(char *name)
{
    return name[0] == '.' &&
           (name[1] == '\0' || (name[1] == '.' && name[2] == '\0'));
}

static int
count_entries(char *path)
{
    int fd, n = 0;
    struct dirent de;

    fd = open(path, 0);
    if (fd < 0)
        return 0;
    while (read(fd, &de, sizeof(de)) == sizeof(de))
        if (de.inum != 0 && !isdot(de.name))
            n++;
    close(fd);
    return n;
}

static void
tree(char *path, char *prefix)
{
    int fd, total, idx, i, j, pi;
    struct stat st;
    struct dirent de;
    char buf[MAX_PATH];
    char newprefix[MAX_PATH];

    total = count_entries(path);
    if (total == 0)
        return;

    fd = open(path, 0);
    if (fd < 0) {
        printf(2, "tree: cannot open %s\n", path);
        return;
    }

    idx = 0;
    while (read(fd, &de, sizeof(de)) == sizeof(de)) {
        if (de.inum == 0 || isdot(de.name))
            continue;
        idx++;

        if (idx == total)
            printf(1, "%s\\-- %s\n", prefix, de.name);
        else
            printf(1, "%s|-- %s\n", prefix, de.name);

        for (i = 0; path[i]; i++)
            buf[i] = path[i];
        buf[i++] = '/';
        for (j = 0; j < DIRSIZ && de.name[j]; j++)
            buf[i + j] = de.name[j];
        buf[i + j] = '\0';

        if (stat(buf, &st) >= 0 && st.type == T_DIR) {
            for (pi = 0; prefix[pi]; pi++)
                newprefix[pi] = prefix[pi];
            if (idx == total) {
                newprefix[pi++] = ' ';
                newprefix[pi++] = ' ';
                newprefix[pi++] = ' ';
                newprefix[pi++] = ' ';
            } else {
                newprefix[pi++] = '|';
                newprefix[pi++] = ' ';
                newprefix[pi++] = ' ';
                newprefix[pi++] = ' ';
            }
            newprefix[pi] = '\0';
            tree(buf, newprefix);
        }
    }
    close(fd);
}

int
main(int argc, char *argv[])
{
    char *path = (argc < 2) ? "." : argv[1];
    printf(1, "%s\n", path);
    tree(path, "");
    exit();
}
