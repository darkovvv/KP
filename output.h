#pragma once
#include "memory.h"
#include <errno.h>
#include <string.h>
#include <unistd.h>

inline void print(const char *text) {
    size_t left = strlen(text);
    while (left) {
        ssize_t n = write(1, text, left);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) fail("write failed");
        left -= n;
        text += n;
    }
}

inline void number(size_t n) {
    char text[32] = {};
    int pos = 31;
    do {
        text[--pos] = char('0' + n % 10);
        n /= 10;
    } while (n);
    print(text + pos);
}

inline void ratio(size_t sum, size_t count) {
    size_t value = (sum * 100 + count / 2) / count;
    number(value / 100);
    print(value % 100 < 10 ? ".0" : ".");
    number(value % 100);
}
