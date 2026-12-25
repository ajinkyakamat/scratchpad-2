#include <stdio.h>
#include <string.h>

static const char *commands[] = {
    "help",
    "status",
    "start",
    "stop",
    "restart",
    "config",
    NULL
};

static const char *config_options[] = {
    "--set",
    "--get",
    "--list",
    NULL
};

static void print_matches(const char *prefix, const char *items[]) {
    size_t n = strlen(prefix);

    for (int i = 0; items[i] != NULL; i++) {
        if (strncmp(items[i], prefix, n) == 0) {
            puts(items[i]);
        }
    }
}

static int complete_command(int argc, char **argv) {
    const char *cur = "";

    if (argc > 0) {
        cur = argv[argc - 1];
    }

    if (argc >= 2 && strcmp(argv[0], "config") == 0) {
        print_matches(cur, config_options);
        return 0;
    }

    print_matches(cur, commands);
    return 0;
}

int main(int argc, char **argv) {
    if (argc >= 2 && strcmp(argv[1], "__complete") == 0) {
        return complete_command(argc - 2, argv + 2);
    }

    /*
      Normal program logic here.
    */

    printf("normal mycli execution\n");
    return 0;
}