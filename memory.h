#pragma once
#include <stddef.h>

constexpr size_t poolSize = 32 * 1024 * 1024;

struct List {
    void *head;
    void push(void *ptr);
    void *pop();
    void split(char *start, size_t bytes, size_t step);
};

struct Allocator {
    char *data;
    size_t page;
    size_t pages;
    size_t first;
    size_t *sizes;
    List lists[8 * sizeof(size_t)];
};

namespace mk {
    Allocator *createMemoryAllocator(void *realMemory, size_t memorySize);
    void *alloc(Allocator *a, size_t bytes);
    void *free(Allocator *a, void *ptr);
    size_t blockSize(Allocator *a, void *ptr);
}

namespace power {
    Allocator *createMemoryAllocator(void *realMemory, size_t memorySize);
    void *alloc(Allocator *a, size_t bytes);
    void *free(Allocator *a, void *ptr);
    size_t blockSize(Allocator *a, void *ptr);
}

struct Method {
    const char *name;
    Allocator *(*create)(void *, size_t);
    void *(*alloc)(Allocator *, size_t);
    void *(*free)(Allocator *, void *);
    size_t (*blockSize)(Allocator *, void *);
};

extern const Method MK, Power;

Allocator *initPool(void *memory, size_t bytes);
Allocator *openPool(const Method &method);
void closePool(Allocator *a);
int sizeClass(size_t bytes);
void fail(const char *text);
