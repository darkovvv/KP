#include "output.h"
#include <stdint.h>
#include <time.h>

const int repeats = 9;
const int maxCount = 65536;
size_t sizes[maxCount];
int order[maxCount];
void *blocks[maxCount];

struct Case {
    const char *name;
    int count;
    int loops;
};

struct Result {
    size_t payload;
    size_t alloc[repeats];
    size_t release[repeats];
};

uint32_t seed;

uint32_t randomValue() {
    seed ^= seed << 13;
    seed ^= seed >> 17;
    seed ^= seed << 5;
    return seed;
}

void prepare(int test, int count) {
    seed = 214;
    for (int i = 0; i < count; i++) {
        if (test == 0) sizes[i] = 48;
        if (test == 1) sizes[i] = 64;
        if (test == 2) sizes[i] = 1 + randomValue() % 256;
        if (test == 3) sizes[i] = 16u << (randomValue() % 8);
        if (test == 4) sizes[i] = 9000;
        order[i] = i;
    }
    for (int i = count - 1; i > 0; i--) {
        int j = randomValue() % (i + 1);
        int temp = order[i];
        order[i] = order[j];
        order[j] = temp;
    }
}

size_t now() {
    timespec t;
    if (clock_gettime(CLOCK_MONOTONIC, &t)) fail("clock_gettime failed");
    return size_t(t.tv_sec) * 1000000000 + t.tv_nsec;
}

size_t fill(const Method &method, int count) {
    Allocator *a = openPool(method);
    size_t bytes = 0;
    int i = 0;
    while (method.alloc(a, sizes[i])) {
        bytes += sizes[i];
        i = (i + 1) % count;
    }
    closePool(a);
    return bytes;
}

void measure(const Method &method, Allocator *a, Case test, Result &r, int run) {
    size_t alloc = 0, release = 0;
    for (int loop = 0; loop < test.loops; loop++) {
        size_t start = now();
        for (int i = 0; i < test.count; i++) {
            blocks[i] = method.alloc(a, sizes[i]);
            if (!blocks[i]) fail("Benchmark pool exhausted");
        }
        size_t middle = now();
        for (int i = 0; i < test.count; i++) method.free(a, blocks[order[i]]);
        size_t end = now();
        alloc += middle - start;
        release += end - middle;
    }
    r.alloc[run] = alloc;
    r.release[run] = release;
}

size_t median(size_t *times) {
    for (int i = 1; i < repeats; i++) {
        size_t value = times[i];
        int j = i;
        while (j > 0 && times[j - 1] > value) {
            times[j] = times[j - 1];
            j--;
        }
        times[j] = value;
    }
    return times[repeats / 2];
}

void report(Case test, const char *name, Result &r, bool csv) {
    size_t ops = test.count * test.loops;
    if (!csv) {
        print(test.name);
        print("\t");
        print(name);
        print("\t");
        ratio(r.payload * 100, poolSize);
        print("\t");
        ratio(median(r.alloc), ops);
        print("\t");
        ratio(median(r.release), ops);
        print("\n");
        return;
    }
    for (int i = 0; i < repeats; i++) {
        print(test.name);
        print(",");
        print(name);
        print(",");
        number(i + 1);
        print(",");
        number(r.payload);
        print(",");
        number(poolSize);
        print(",");
        number(ops);
        print(",");
        number(r.alloc[i]);
        print(",");
        number(r.release[i]);
        print("\n");
    }
}

void benchmark(bool csv) {
    Case tests[] = {
        {"48", 65536, 4}, {"64", 65536, 4}, {"1-256", 65536, 4},
        {"powers", 8192, 16}, {"9000", 1024, 64}
    };
    if (csv)
        print("case,method,run,payload,pool,ops,alloc_ns,free_ns\n");
    else
        print("Bytes\tMethod\tUse %\tAlloc\tFree\t(ns/op)\n");

    for (int i = 0; i < 5; i++) {
        Case test = tests[i];
        prepare(i, test.count);
        Result m, p;
        m.payload = fill(MK, test.count);
        p.payload = fill(Power, test.count);
        Allocator *a = openPool(MK);
        Allocator *b = openPool(Power);
        measure(MK, a, test, m, 0);
        measure(Power, b, test, p, 0);
        for (int run = 0; run < repeats; run++) {
            if (run % 2 == 0) {
                measure(MK, a, test, m, run);
                measure(Power, b, test, p, run);
            } else {
                measure(Power, b, test, p, run);
                measure(MK, a, test, m, run);
            }
        }
        closePool(a);
        closePool(b);
        report(test, MK.name, m, csv);
        report(test, Power.name, p, csv);
    }
}
