#include <stdio.h>

int main(int argc, char **argv)
{
    if (argc != 1) {
        fprintf(stderr, "usage: %s\n", argv[0]);
        fprintf(stderr, "status=error\n");
        return 2;
    }

    if (puts("value=1") == EOF || fflush(stdout) != 0) {
        perror("stdout");
        return 1;
    }
    return 0;
}
