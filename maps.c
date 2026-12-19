#define _GNU_SOURCE
#include "ckpt.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

void
print_process_memory() {
    FILE *ifp = fopen("/proc/self/maps", "r");
    if (ifp == NULL) {
        printf("Error opening memory mapping file: %s\n", strerror(errno));
        exit(1);
    }

    size_t cap = 0;
    char* line = NULL;
    while (getline(&line, &cap, ifp) != -1) {
        printf("%s", line);
    }

    free(line);
    fclose(ifp);

}

int
parse_mem(char* line, struct memory_region* mr) {
    char* ep;
    // printf("line is %s\n", line);
    unsigned long long start = strtoull(line, &ep, 16);
    // printf("start_address is %p\n", (void*)start);
    if (ep == line || *ep != '-')
        return 0;

    // ep is on '-'
    // Now start of end address, advance to 1 byte from ep
    const char* s2 = ep + 1;

    unsigned long long end = strtoull(s2, &ep, 16);
    if (ep == s2 || *ep != ' ')
        return 0;

    const char* perms = ep + 1;              /* e.g. "r-xp" */
    if (strlen(perms) < 4)
        return 0;

    mr->start_addr    = (void* )start;
    mr->end_addr      = (void* )end;
    mr->is_r          = (perms[0] == 'r');
    mr->is_w          = (perms[1] == 'w');
    mr->is_x          = (perms[2] == 'x');

    return 1;
}
