#include "memory.h"
#include <stdint.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

void check(bool ok) {
    if (!ok) fail("Check failed");
}

void checkBlocks(const Method &method) {
    Allocator *a = openPool(method);
    method.free(a, nullptr);
    check(!method.alloc(a, 0));
    check(!method.alloc(a, SIZE_MAX));
    check(!method.alloc(a, poolSize + 1));

    size_t p = a->page;
    size_t sizes[] = {1, 15, 16, 17, 47, 48, 49, 63, 64, 65, 256, 511,
                      p - 1, p, p + 1, 2 * p, 2 * p + 1, 5 * p};
    const int count = sizeof(sizes) / sizeof(sizes[0]);
    void *blocks[count];
    for (int i = 0; i < count; i++) {
        void *ptr = method.alloc(a, sizes[i]);
        check(ptr && (uintptr_t)ptr % alignof(max_align_t) == 0);
        check((char *)ptr >= a->data);
        check((char *)ptr + sizes[i] <= a->data + poolSize);
        memset(ptr, i + 1, sizes[i]);
        blocks[i] = ptr;
    }
    for (int i = 0; i < count; i++) {
        unsigned char *ptr = (unsigned char *)blocks[i];
        for (size_t j = 0; j < sizes[i]; j++) check(ptr[j] == i + 1);
        method.free(a, ptr);
    }
    void *ptr = method.alloc(a, 64);
    check(ptr != nullptr);
    method.free(a, ptr);
    void *again = method.alloc(a, 64);
    check(again == ptr);
    method.free(a, again);
    closePool(a);
}

void checkFull(const Method &method, size_t expected) {
    Allocator *a = openPool(method);
    void *first = method.alloc(a, 64);
    check(first != nullptr);
    size_t count = 1;
    while (method.alloc(a, 64)) {
        count++;
        check(count <= poolSize / 64);
    }
    check(count == expected);
    check(!method.alloc(a, 64));
    method.free(a, first);
    check(method.alloc(a, 64) == first);
    check(!method.alloc(a, 64));
    closePool(a);
}

void checkPages() {
    Allocator *pool = openPool(MK);
    size_t p = pool->page;
    void *a = mk::alloc(pool, 3 * p);
    void *b = mk::alloc(pool, 4 * p);
    void *c = mk::alloc(pool, 3 * p);
    check(a && b && c);
    memset(c, 55, 3 * p);
    mk::free(pool, a);
    mk::free(pool, b);
    void *joined = mk::alloc(pool, 7 * p);
    check(joined == a);
    memset(joined, 33, 7 * p);
    check(*(char *)c == 55);
    mk::free(pool, joined);
    mk::free(pool, c);
    closePool(pool);
}

void checkInput(const Method &method, size_t page) {
    size_t bytes = 2 * page;
    void *ptr = mmap(nullptr, bytes, PROT_READ | PROT_WRITE,
                     MAP_ANONYMOUS | MAP_PRIVATE, -1, 0);
    check(ptr != MAP_FAILED);
    check(!method.create(nullptr, bytes));
    check(!method.create(ptr, page));
    check(!method.create((char *)ptr + 1, bytes));
    memset(ptr, 77, bytes);
    Allocator *a = method.create(ptr, bytes);
    check(a != nullptr);
    void *block = method.alloc(a, 16);
    check(block != nullptr);
    method.free(a, block);
    closePool(a);
}

int main() {
    checkBlocks(MK);
    checkBlocks(Power);
    size_t page = sysconf(_SC_PAGESIZE);
    checkInput(MK, page);
    checkInput(Power, page);
    size_t table = sizeof(Allocator) + poolSize / page * sizeof(size_t);
    size_t pages = (table + page - 1) / page;
    checkFull(MK, (poolSize - pages * page) / 64);
    checkFull(Power, (poolSize - page) / 128);
    checkPages();
    Allocator *pool = openPool(MK);
    Allocator *other = openPool(Power);
    void *a = mk::alloc(pool, 64);
    void *b = power::alloc(other, 64);
    check(a && b);
    check(mk::blockSize(pool, a) == 64);
    check(power::blockSize(other, b) == 128);
    mk::free(pool, a);
    power::free(other, b);
    closePool(pool);
    closePool(other);
    const char text[] = "OK: MK and Power\n";
    return write(1, text, sizeof(text) - 1) != sizeof(text) - 1;
}
