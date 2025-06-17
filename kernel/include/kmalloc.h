#ifndef KMALLOC_H
#define KMALLOC_H

#include <stddef.h>

void* kmalloc(size_t size);
void kfree(void* ptr);
void kmem_init(void);

#endif