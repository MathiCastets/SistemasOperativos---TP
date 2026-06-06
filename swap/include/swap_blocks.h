#ifndef SWAP_BLOCKS_H
#define SWAP_BLOCKS_H

#include <stdio.h>

int swap_init_file(const char* path, size_t size, size_t blk_size);
int swap_write_block(int bloque, const char* data);
int swap_read_block(int bloque, char* buffer);
void swap_close();

#endif