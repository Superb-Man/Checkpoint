#ifndef CKPT_H
#define CKPT_H

/* one line of /proc/self/maps parsed */
struct memory_region {
    void* start_addr;
    void* end_addr;
    int   is_r;
    int   is_w;
    int   is_x;
};

/* maps.c */
int  parse_mem(char* line, struct memory_region* mr);
void print_process_memory(void);

/* cp.c */
void checkpoint(void);

#endif /* CKPT_H */
