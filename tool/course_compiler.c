#define _POSIX_C_SOURCE 200809L

#include <ctype.h>
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <process.h>
#include <windows.h>
#else
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

#ifndef LOGIC_HOST_C_COMPILER_PATH
#define LOGIC_HOST_C_COMPILER_PATH "cc"
#endif

#ifndef LOGIC_RUNTIME_SOURCE_PATH
#define LOGIC_RUNTIME_SOURCE_PATH "course_runtime.c"
#endif

#ifndef LOGIC_HOST_COMPILER_MSVC
#define LOGIC_HOST_COMPILER_MSVC 0
#endif

static const char *const expected_lines[] = {
    "process constant_value",
    "output value 1"
};

static char *trim_line(char *line)
{
    while (isspace((unsigned char)*line)) {
        line++;
    }

    char *end = line + strlen(line);
    while (end > line && isspace((unsigned char)end[-1])) {
        *--end = '\0';
    }
    return line;
}

static bool validate_source(const char *path)
{
    FILE *file = fopen(path, "r");
    if (file == NULL) {
        fprintf(stderr, "%s: cannot open source: %s\n", path, strerror(errno));
        return false;
    }

    char line[256];
    size_t line_number = 0;
    size_t statement_number = 0;
    bool valid = true;

    while (fgets(line, sizeof(line), file) != NULL) {
        line_number++;
        if (strchr(line, '\n') == NULL && !feof(file)) {
            fprintf(stderr, "%s:%zu: line is too long\n", path, line_number);
            valid = false;
            break;
        }

        char *statement = trim_line(line);
        if (*statement == '\0') {
            continue;
        }

        if (statement_number >=
            sizeof(expected_lines) / sizeof(expected_lines[0])) {
            fprintf(stderr, "%s:%zu: unexpected extra statement\n",
                    path, line_number);
            valid = false;
            break;
        }

        if (strcmp(statement, expected_lines[statement_number]) != 0) {
            fprintf(stderr, "%s:%zu: expected '%s'\n",
                    path, line_number, expected_lines[statement_number]);
            valid = false;
            break;
        }
        statement_number++;
    }

    if (valid && ferror(file)) {
        fprintf(stderr, "%s: error while reading source\n", path);
        valid = false;
    }
    if (fclose(file) != 0) {
        fprintf(stderr, "%s: error while closing source: %s\n",
                path, strerror(errno));
        valid = false;
    }

    if (valid &&
        statement_number != sizeof(expected_lines) / sizeof(expected_lines[0])) {
        fprintf(stderr, "%s: expected %zu statements, found %zu\n",
                path,
                sizeof(expected_lines) / sizeof(expected_lines[0]),
                statement_number);
        valid = false;
    }
    return valid;
}

static bool compile_native(const char *output_path)
{
#ifdef _WIN32
#if LOGIC_HOST_COMPILER_MSVC
    size_t output_option_size = strlen(output_path) + sizeof("/Fe:");
    char *output_option = malloc(output_option_size);
    if (output_option == NULL) {
        fprintf(stderr, "out of memory preparing compiler arguments\n");
        return false;
    }
    snprintf(output_option, output_option_size, "/Fe:%s", output_path);
    const char *arguments[] = {
        LOGIC_HOST_C_COMPILER_PATH,
        "/nologo",
        "/O2",
        "/std:c11",
        LOGIC_RUNTIME_SOURCE_PATH,
        output_option,
        NULL
    };
    intptr_t result = _spawnvp(_P_WAIT, LOGIC_HOST_C_COMPILER_PATH, arguments);
    free(output_option);
#else
    const char *arguments[] = {
        LOGIC_HOST_C_COMPILER_PATH,
        "-std=c11",
        "-O2",
        LOGIC_RUNTIME_SOURCE_PATH,
        "-o",
        output_path,
        "-lm",
        NULL
    };
    intptr_t result = _spawnvp(_P_WAIT, LOGIC_HOST_C_COMPILER_PATH, arguments);
#endif
    if (result == -1) {
        fprintf(stderr, "cannot start host C compiler '%s': %s\n",
                LOGIC_HOST_C_COMPILER_PATH, strerror(errno));
        return false;
    }
    if (result != 0) {
        fprintf(stderr, "host C compiler failed with exit code %lld\n",
                (long long)result);
        return false;
    }
#else
    char *const arguments[] = {
        (char *)LOGIC_HOST_C_COMPILER_PATH,
        "-std=c11",
        "-O2",
        (char *)LOGIC_RUNTIME_SOURCE_PATH,
        "-o",
        (char *)output_path,
        "-lm",
        NULL
    };

    pid_t child = fork();
    if (child < 0) {
        fprintf(stderr, "cannot start host C compiler: %s\n", strerror(errno));
        return false;
    }
    if (child == 0) {
        execvp(LOGIC_HOST_C_COMPILER_PATH, arguments);
        fprintf(stderr, "cannot execute host C compiler '%s': %s\n",
                LOGIC_HOST_C_COMPILER_PATH, strerror(errno));
        _exit(127);
    }

    int status;
    while (waitpid(child, &status, 0) < 0) {
        if (errno != EINTR) {
            fprintf(stderr, "cannot wait for host C compiler: %s\n",
                    strerror(errno));
            return false;
        }
    }
    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
        if (WIFSIGNALED(status)) {
            fprintf(stderr, "host C compiler terminated by signal %d\n",
                    WTERMSIG(status));
        } else if (WIFEXITED(status)) {
            fprintf(stderr, "host C compiler failed with exit code %d\n",
                    WEXITSTATUS(status));
        } else {
            fprintf(stderr, "host C compiler did not exit normally\n");
        }
        return false;
    }
#endif
    return true;
}

int main(int argc, char **argv)
{
    if (argc != 4 || strcmp(argv[2], "-o") != 0) {
        fprintf(stderr, "usage: %s <course.logic> -o <native-program>\n",
                argv[0]);
        return 2;
    }

    if (!validate_source(argv[1])) {
        return 1;
    }
    if (!compile_native(argv[3])) {
        return 1;
    }

    printf("compiled %s -> %s\n", argv[1], argv[3]);
    return 0;
}
