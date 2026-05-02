/* Assignment 3 - child1: categorize files in a directory by extension. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/dir.h>

#define MAX_EXCLUDED 64
#define MAX_EXT_LEN 32

char excluded[MAX_EXCLUDED][MAX_EXT_LEN];
int excluded_count = 0;

void read_exclude_file(char *filepath)
{
    int fd = open(filepath, O_RDONLY);
    if (fd < 0) {
        perror("open exclude file");
        exit(1);
    }

    char buf[4096];
    int n = read(fd, buf, sizeof(buf) - 1);
    if (n < 0) {
        perror("read");
        close(fd);
        exit(1);
    }
    buf[n] = '\0';
    close(fd);

    char token[MAX_EXT_LEN];
    int tlen = 0;
    int i;

    for (i = 0; i <= n; i++) {
        if (buf[i] == ' ' || buf[i] == '\n' || buf[i] == '\t' || buf[i] == '\r' || buf[i] == '\0') {
            if (tlen > 0) {
                token[tlen] = '\0';
                char *ext = token;
                if (ext[0] == '.')
                    ext++;
                if (strlen(ext) > 0 && excluded_count < MAX_EXCLUDED) {
                    strcpy(excluded[excluded_count], ext);
                    excluded_count++;
                }
                tlen = 0;
            }
        } else {
            if (tlen < MAX_EXT_LEN - 1)
                token[tlen++] = buf[i];
        }
    }
}

int is_excluded(char *ext)
{
    int i;
    for (i = 0; i < excluded_count; i++) {
        if (strcmp(ext, excluded[i]) == 0)
            return 1;
    }
    return 0;
}

char *get_extension(char *filename)
{
    char *dot = strrchr(filename, '.');
    if (dot == NULL || dot == filename)
        return NULL;
    return dot + 1;
}

int main(int argc, char *argv[])
{
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <directory> <exclude-file>\n", argv[0]);
        exit(1);
    }

    char *dirpath = argv[1];
    char *exclude_path = argv[2];

    read_exclude_file(exclude_path);

    DIR *dir = opendir(dirpath);
    if (dir == NULL) {
        perror("opendir");
        exit(1);
    }

    /* extract just the filename of the exclude file so we don't move it */
    char *exclude_name = strrchr(exclude_path, '/');
    if (exclude_name != NULL)
        exclude_name++;
    else
        exclude_name = exclude_path;

    struct dirent *entry;
    struct stat st;
    char src_path[4096];
    char dst_dir[4096];
    char dst_path[4096];

    printf("Child 1 (PID=%d): categorizing files in %s\n", getpid(), dirpath);

    for (entry = readdir(dir); entry != NULL; entry = readdir(dir)) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
            continue;

        if (strcmp(entry->d_name, exclude_name) == 0)
            continue;

        snprintf(src_path, sizeof(src_path), "%s/%s", dirpath, entry->d_name);

        if (stat(src_path, &st) != 0)
            continue;

        if (S_ISDIR(st.st_mode))
            continue;

        char *ext = get_extension(entry->d_name);
        if (ext == NULL)
            continue;

        if (is_excluded(ext))
            continue;

        snprintf(dst_dir, sizeof(dst_dir), "%s/%s", dirpath, ext);
        if (stat(dst_dir, &st) != 0) {
            if (mkdir(dst_dir, 0755) != 0) {
                perror("mkdir");
                continue;
            }
        }

        snprintf(dst_path, sizeof(dst_path), "%s/%s", dst_dir, entry->d_name);
        if (rename(src_path, dst_path) != 0) {
            perror("rename");
        }
    }

    closedir(dir);

    printf("Child 1 (PID=%d): done.\n", getpid());
    return 0;
}
