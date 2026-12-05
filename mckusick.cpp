#include "memory.h"
#include <string.h>

namespace mk {

Allocator *createMemoryAllocator(void *realMemory, size_t memorySize) {
    Allocator *a = initPool(realMemory, memorySize);
    if (!a) return nullptr;
    size_t tableBytes = a->pages * sizeof(size_t);
    a->sizes = (size_t *)(a->data + sizeof(Allocator));
    a->first = (sizeof(Allocator) + tableBytes + a->page - 1) / a->page;
    memset(a->sizes, 0, tableBytes);
    return a;
}

char *reserve(Allocator *a, size_t block) {
    size_t need = (block + a->page - 1) / a->page;
    size_t count = 0;
    for (size_t i = a->first; i < a->pages; i++) {
        if (a->sizes[i] == 0) count++;
        else count = 0;
        if (count < need) continue;

        size_t start = i + 1 - need;
        for (size_t j = start; j <= i; j++) a->sizes[j] = block;
        while (a->first < a->pages && a->sizes[a->first]) a->first++;
        return a->data + start * a->page;
    }
    return nullptr;
}

void *alloc(Allocator *a, size_t bytes) {
    if (!bytes || bytes > a->pages * a->page) return nullptr;
    if (bytes > 2 * a->page) {
        size_t pages = (bytes + a->page - 1) / a->page;
        return reserve(a, pages * a->page);
    }

    int index = sizeClass(bytes);
    size_t block = size_t(1) << index;
    List &list = a->lists[index];
    if (!list.head) {
        char *start = reserve(a, block);
        if (!start) return nullptr;
        size_t chunk = block < a->page ? a->page : block;
        list.split(start, chunk, block);
    }
    return list.pop();
}

size_t blockSize(Allocator *a, void *ptr) {
    size_t pos = (char *)ptr - a->data;
    return a->sizes[pos / a->page];
}

void *free(Allocator *a, void *ptr) {
    if (!ptr) return nullptr;
    size_t block = blockSize(a, ptr);
    if (block <= 2 * a->page) {
        a->lists[sizeClass(block)].push(ptr);
    } else {
        size_t start = ((char *)ptr - a->data) / a->page;
        for (size_t i = 0; i < block / a->page; i++) a->sizes[start + i] = 0;
        if (start < a->first) a->first = start;
    }
    return nullptr;
}

}
