#define _GNU_SOURCE
#include "ckpt.h"

#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <ucontext.h>
#include <signal.h>
#include <sys/syscall.h>
#include <asm/prctl.h>

static volatile sig_atomic_t flag = 0;

void
signal_handler(int signum) {
    (void)signum;
    checkpoint();
}

__attribute__((constructor))
void myconstructor() {
    struct sigaction sa = {0};
    sa.sa_handler = signal_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;

    if (sigaction(SIGUSR2, &sa, NULL) == -1)
        exit(1);
    }

void
checkpoint() {
    // print_process_memory();
    FILE *ifp = NULL;
    FILE *ofp = NULL;
    ifp = fopen("/proc/self/maps", "r");
    ofp = fopen("myckpt", "wb");

    if (ifp == NULL) {
        printf("Error opening memory mapping file: %s\n", strerror(errno));
        exit(1);
    }
    if (ofp == NULL) {
        printf("Error opening output file: %s\n", strerror(errno));
        exit(1);
    }

    unsigned long fs_base;

    syscall(SYS_arch_prctl, ARCH_GET_FS, &fs_base);

    fwrite(&fs_base, sizeof(fs_base), 1, ofp);

    ucontext_t context;

    if(getcontext(&context) == -1) {
        printf("Error in getting context: %s\n", strerror(errno));
        exit(1);
    }

    if (flag == 1) {
        signal(SIGUSR2, signal_handler);
        flag = 0;
        return;
    } else {
        flag++;
    }

    fwrite(&context, sizeof(ucontext_t), 1, ofp);

    char* line = NULL;
    size_t cap = 0;

    while (getline(&line, &cap, ifp) != -1) {

        if (strstr(line, "[vsyscall]") || strstr(line, "[vvar]")
            || strstr(line, "[vvar_sigpage]") || strstr(line, "[vdso]") || strstr(line, "[vvar_vclock]"))
            continue;

        struct memory_region mr;

        // parse the memory here

        if (!parse_mem(line, &mr))
            continue;
            
        unsigned long long start = (unsigned long long)mr.start_addr;
        unsigned long long end = (unsigned long long)mr.end_addr;

        if (start >= 0x05000000 && end <= 0x05400000)
            continue;

        if (!mr.is_r) // memory region not readable
            continue;


        // size of the memeory region
        size_t size = (size_t) (mr.end_addr - mr.start_addr);

        // write the bytes into the image file
        if (fwrite(&mr, sizeof(mr), 1, ofp) != 1 || fwrite(mr.start_addr, 1, size, ofp) != size) {
            printf("Error in memory writing: %s\n", strerror(errno));
            fprintf(stderr, " Write failed error no = %d (%s)\n region %p - %p and size = %zu\n maps line : %s\n",
                                errno, strerror(errno), mr.start_addr, mr.end_addr, size, line);
            exit(1);
        }

    }

    free(line);
    fclose(ifp);
    fclose(ofp);

    printf("Checkpointing done successfully\n");

    return;

}
