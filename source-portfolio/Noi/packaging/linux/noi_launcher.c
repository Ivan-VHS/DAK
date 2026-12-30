#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int executable_directory(char *out, size_t out_size) {
    char path[PATH_MAX];
    ssize_t length = readlink("/proc/self/exe", path, sizeof(path) - 1);
    if (length < 0 || (size_t)length >= sizeof(path) - 1) return -1;
    path[length] = '\0';
    char *slash = strrchr(path, '/');
    if (!slash) return -1;
    *slash = '\0';
    if (strlen(path) + 1 > out_size) return -1;
    memcpy(out, path, strlen(path) + 1);
    return 0;
}

int main(int argc, char **argv) {
    char root[PATH_MAX];
    char python_path[PATH_MAX * 2];
    if (executable_directory(root, sizeof(root)) != 0) {
        fputs("Noi: cannot locate application directory.\n", stderr);
        return 2;
    }
    if (snprintf(python_path, sizeof(python_path), "%s/src", root) >= (int)sizeof(python_path)) {
        fputs("Noi: application path is too long.\n", stderr);
        return 2;
    }
    if (setenv("PYTHONPATH", python_path, 1) != 0) {
        perror("Noi: cannot set PYTHONPATH");
        return 2;
    }
    const char *python = getenv("NOI_PYTHON");
    if (!python || !*python) python = "python3";

    char **args = calloc((size_t)argc + 3, sizeof(char *));
    if (!args) {
        perror("Noi: allocation failed");
        return 2;
    }
    args[0] = (char *)python;
    args[1] = "-m";
    args[2] = "noi";
    for (int i = 1; i < argc; ++i) args[i + 2] = argv[i];
    args[argc + 2] = NULL;
    execvp(python, args);
    fprintf(stderr, "Noi: could not start %s: %s\n", python, strerror(errno));
    free(args);
    return 127;
}
