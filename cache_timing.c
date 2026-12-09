#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <time.h>

volatile uint32_t result;

double now(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec + t.tv_nsec / 1e9;
}

void benchmark(size_t bytes) {
    size_t n = bytes / sizeof(uint32_t);
    uint32_t *a = malloc(bytes);
    uint32_t *order = malloc(bytes);

    if (!a || !order) {
        printf("Memory allocation failed\n");
        free(a);
        free(order);
        exit(1);
    }

    for (size_t i = 0; i < n; i++)
        order[i] = i;

    for (size_t i = n - 1; i > 0; i--) {
        size_t j = rand() % (i + 1);
        uint32_t temp = order[i];
        order[i] = order[j];
        order[j] = temp;
    }

    for (size_t i = 0; i < n; i++)
        a[order[i]] = order[(i + 1) % n];

    uint32_t index = 0;
    size_t accesses = 10000000;

    for (size_t i = 0; i < n; i++)
        index = a[index];

    double start = now();

    for (size_t i = 0; i < accesses; i++)
        index = a[index];

    double elapsed = now() - start;
    result = index;

    printf("Working set: %zu KB\n", bytes / 1024);
    printf("Time: %.6f seconds\n", elapsed);
    printf("Average latency: %.2f ns/access\n\n",
           elapsed * 1e9 / accesses);

    free(a);
    free(order);
}

int main(void) {
    srand(42);

    printf("=== CACHE TIMING EXPERIMENT ===\n\n");

    for (int i = 1; i <= 5; i++) {
        printf("Trial %d\n", i);
        benchmark(16 * 1024);
        benchmark(64 * 1024 * 1024);
    }

    return 0;
}
