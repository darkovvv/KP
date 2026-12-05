#include "memory.h"
#include <stdint.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

const Method MK = {"MK", mk::createMemoryAllocator, mk::alloc,
                   mk::free, mk::blockSize};
const Method Power = {"Power", power::createMemoryAllocator, power::alloc,
                      power::free, power::blockSize};

void fail(const char *text) {
    write(2, text, strlen(text));
    write(2, "\n", 1);
    _exit(1);
}

Allocator *initPool(void *memory, size_t bytes) {
    long value = sysconf(_SC_PAGESIZE);
    if (value <= 0 || !memory || memory == MAP_FAILED) return nullptr;
    size_t page = value;
    if ((uintptr_t)memory % page || bytes % page) return nullptr;
    if (bytes < 2 * page || bytes > PTRDIFF_MAX) return nullptr;
    if (sizeof(Allocator) > page || (page & (page - 1))) return nullptr;

    Allocator *a = (Allocator *)memory;
    a->data = (char *)memory;
    a->page = page;
    a->pages = bytes / page;
    a->first = 1;
    a->sizes = nullptr;
    for (List &list : a->lists) list.head = nullptr;
    return a;
}

Allocator *openPool(const Method &method) {
    void *ptr = mmap(nullptr, poolSize, PROT_READ | PROT_WRITE,
                     MAP_ANONYMOUS | MAP_PRIVATE, -1, 0);
    if (ptr == MAP_FAILED) fail("mmap failed");
    Allocator *a = method.create(ptr, poolSize);
    if (!a) {
        munmap(ptr, poolSize);
        fail("Invalid pool");
    }
    return a;
}

void closePool(Allocator *a) {
    if (munmap(a->data, a->pages * a->page) != 0) fail("munmap failed");
}

int sizeClass(size_t bytes) {
    int index = 4;
    while ((size_t(1) << index) < bytes) index++;
    return index;
}

void List::push(void *ptr) {
    memcpy(ptr, &head, sizeof(head));
    head = ptr;
}

void *List::pop() {
    void *ptr = head;
    memcpy(&head, ptr, sizeof(head));
    return ptr;
}

void List::split(char *start, size_t bytes, size_t step) {
    for (size_t pos = 0; pos < bytes; pos += step) push(start + pos);
}
