#include "memory.h"

namespace power {

struct alignas(max_align_t) Header {
    int index;
};

Allocator *createMemoryAllocator(void *realMemory, size_t memorySize) {
    return initPool(realMemory, memorySize);
}

void *alloc(Allocator *a, size_t bytes) {
    if (!bytes || bytes > a->pages * a->page - sizeof(Header)) return nullptr;
    int index = sizeClass(bytes + sizeof(Header));
    size_t block = size_t(1) << index;
    List &list = a->lists[index];

    if (!list.head) {
        size_t pages = block < a->page ? 1 : block / a->page;
        if (pages > a->pages - a->first) return nullptr;
        char *start = a->data + a->first * a->page;
        list.split(start, pages * a->page, block);
        a->first += pages;
    }

    Header *header = (Header *)list.pop();
    header->index = index;
    return header + 1;
}

void *free(Allocator *a, void *ptr) {
    if (!ptr) return nullptr;
    Header *header = (Header *)ptr - 1;
    a->lists[header->index].push(header);
    return nullptr;
}

size_t blockSize(Allocator *, void *ptr) {
    Header *header = (Header *)ptr - 1;
    return size_t(1) << header->index;
}

}
