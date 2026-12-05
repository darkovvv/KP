#include "output.h"
#include <stdlib.h>

void benchmark(bool csv);

void demo(const Method &method, size_t bytes) {
    Allocator *a = openPool(method);
    print(method.name);
    print("\t");
    void *ptr = method.alloc(a, bytes);
    if (!ptr) {
        print("no block\n");
    } else {
        memset(ptr, 42, bytes);
        print("block=");
        number(method.blockSize(a, ptr));
        method.free(a, ptr);
        void *again = method.alloc(a, bytes);
        print(again == ptr ? "  reused=yes\n" : "  reused=no\n");
        method.free(a, again);
    }
    closePool(a);
}

int main(int argc, char **argv) {
    if (argc == 2 && !strcmp(argv[1], "bench")) {
        benchmark(false);
    } else if (argc == 2 && !strcmp(argv[1], "csv")) {
        benchmark(true);
    } else if (argc == 1 || (argc == 3 && !strcmp(argv[1], "demo"))) {
        size_t bytes = 64;
        if (argc == 3) {
            char *end;
            errno = 0;
            bytes = strtoul(argv[2], &end, 10);
            if (errno || *end || !bytes || argv[2][0] < '0' || argv[2][0] > '9')
                fail("Expected a positive integer");
        }
        print("Requested bytes: ");
        number(bytes);
        print("\n");
        demo(MK, bytes);
        demo(Power, bytes);
    } else {
        fail("Usage: ./allocator [demo bytes | bench | csv]");
    }
}
