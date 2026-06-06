#include "../include/swap_blocks.h"

static FILE* swap_file = NULL;
static size_t block_size = 0;

int swap_init_file(const char* path, size_t size, size_t blk_size) {
    block_size = blk_size;
    swap_file = fopen(path, "r+b");
    if (!swap_file) {
        swap_file = fopen(path, "w+b");
        if (!swap_file) return -1;
        fseek(swap_file, size - 1, SEEK_SET);
        fputc(0, swap_file); 
    }
    return 0;
}

int swap_write_block(int bloque, const char* data) {
    fseek(swap_file, bloque * block_size, SEEK_SET);
    fwrite(data, 1, block_size, swap_file);
    fflush(swap_file);
    printf("## Escritura del bloque: %d\n", bloque);
    return 0;
}

int swap_read_block(int bloque, char* buffer) {
    fseek(swap_file, bloque * block_size, SEEK_SET);
    fread(buffer, 1, block_size, swap_file);
    printf("## Lectura del bloque: %d\n", bloque);
    return 0;
}

void swap_close() {
    if(swap_file) fclose(swap_file);
}