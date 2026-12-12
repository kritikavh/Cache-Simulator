/*
 * Cache Simulator in C
 * Algorithms: FIFO, LRU, Random Replacement
 *
 * Compile:
 *   gcc -std=c99 -Wall -Wextra -O2 main.c -o cache
 *
 * Run:
 *   Windows PowerShell: .\cache.exe
 *   Linux/macOS:        ./cache
 */

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define MAX_CAPACITY 1000
#define MAX_REQUESTS 100000

typedef struct {
    int address;
    int occupied;
    unsigned long long inserted_at;
    unsigned long long last_used;
} CacheLine;

typedef enum {
    FIFO,
    LRU,
    RANDOM
} Policy;

typedef struct {
    int hits;
    int misses;
} Statistics;

static int find_address(const CacheLine cache[], int capacity, int address) {
    for (int i = 0; i < capacity; i++) {
        if (cache[i].occupied && cache[i].address == address) {
            return i;
        }
    }
    return -1;
}

static int find_empty_line(const CacheLine cache[], int capacity) {
    for (int i = 0; i < capacity; i++) {
        if (!cache[i].occupied) {
            return i;
        }
    }
    return -1;
}

static int choose_victim(const CacheLine cache[], int capacity, Policy policy) {
    if (policy == RANDOM) {
        return rand() % capacity;
    }

    int victim = 0;

    for (int i = 1; i < capacity; i++) {
        if (policy == FIFO &&
            cache[i].inserted_at < cache[victim].inserted_at) {
            victim = i;
        } else if (policy == LRU &&
                   cache[i].last_used < cache[victim].last_used) {
            victim = i;
        }
    }

    return victim;
}

static void print_cache(const CacheLine cache[], int capacity) {
    printf("  Cache: [");
    for (int i = 0; i < capacity; i++) {
        if (cache[i].occupied) {
            printf("%d", cache[i].address);
        } else {
            printf("-");
        }

        if (i < capacity - 1) {
            printf(" | ");
        }
    }
    printf("]\n");
}

static Statistics simulate(const int requests[], int request_count,
                           int capacity, Policy policy,
                           const char *policy_name) {
    CacheLine *cache = calloc((size_t)capacity, sizeof(CacheLine));
    Statistics stats = {0, 0};

    if (cache == NULL) {
        fprintf(stderr, "Error: unable to allocate cache memory.\n");
        exit(EXIT_FAILURE);
    }

    printf("\n========================================\n");
    printf("%s REPLACEMENT\n", policy_name);
    printf("========================================\n");

    for (int step = 0; step < request_count; step++) {
        int address = requests[step];
        int position = find_address(cache, capacity, address);

        printf("Request %d: %d -> ", step + 1, address);

        if (position != -1) {
            stats.hits++;
            cache[position].last_used = (unsigned long long)step + 1;
            printf("HIT\n");
        } else {
            stats.misses++;

            position = find_empty_line(cache, capacity);

            if (position == -1) {
                position = choose_victim(cache, capacity, policy);
                printf("MISS (replaced %d)\n", cache[position].address);
            } else {
                printf("MISS (used an empty line)\n");
            }

            cache[position].address = address;
            cache[position].occupied = 1;
            cache[position].inserted_at = (unsigned long long)step + 1;
            cache[position].last_used = (unsigned long long)step + 1;
        }

        print_cache(cache, capacity);
    }

    double hit_ratio = (double)stats.hits / request_count;
    double miss_ratio = (double)stats.misses / request_count;

    printf("\n%s RESULTS\n", policy_name);
    printf("Hits       : %d\n", stats.hits);
    printf("Misses     : %d\n", stats.misses);
    printf("Hit ratio  : %.2f (%.2f%%)\n", hit_ratio, hit_ratio * 100.0);
    printf("Miss ratio : %.2f (%.2f%%)\n", miss_ratio, miss_ratio * 100.0);

    free(cache);
    return stats;
}

int main(void) {
    int capacity;
    int request_count;
    int requests[MAX_REQUESTS];

    printf("========== CACHE SIMULATOR ==========\n");

    printf("Enter cache capacity (1-%d): ", MAX_CAPACITY);
    if (scanf("%d", &capacity) != 1 ||
        capacity < 1 || capacity > MAX_CAPACITY) {
        fprintf(stderr, "Invalid cache capacity.\n");
        return EXIT_FAILURE;
    }

    printf("Enter number of memory requests (1-%d): ", MAX_REQUESTS);
    if (scanf("%d", &request_count) != 1 ||
        request_count < 1 || request_count > MAX_REQUESTS) {
        fprintf(stderr, "Invalid number of requests.\n");
        return EXIT_FAILURE;
    }

    printf("Enter %d memory addresses (integers):\n", request_count);
    for (int i = 0; i < request_count; i++) {
        if (scanf("%d", &requests[i]) != 1) {
            fprintf(stderr, "Invalid memory address at position %d.\n", i + 1);
            return EXIT_FAILURE;
        }
    }

    /*
     * Random replacement can produce different results on different runs.
     * This seeds the pseudo-random number generator.
     */
    srand((unsigned int)time(NULL));

    printf("\nInput accepted: capacity = %d, requests = %d\n",
           capacity, request_count);

    Statistics fifo_stats =
        simulate(requests, request_count, capacity, FIFO, "FIFO");

    Statistics lru_stats =
        simulate(requests, request_count, capacity, LRU, "LRU");

    Statistics random_stats =
        simulate(requests, request_count, capacity, RANDOM, "RANDOM");

    printf("\n========================================\n");
    printf("         FINAL COMPARISON\n");
    printf("========================================\n");
    printf("%-12s %-8s %-8s %-12s\n",
           "Algorithm", "Hits", "Misses", "Hit Ratio");

    printf("%-12s %-8d %-8d %.2f%%\n",
           "FIFO", fifo_stats.hits, fifo_stats.misses,
           100.0 * fifo_stats.hits / request_count);

    printf("%-12s %-8d %-8d %.2f%%\n",
           "LRU", lru_stats.hits, lru_stats.misses,
           100.0 * lru_stats.hits / request_count);

    printf("%-12s %-8d %-8d %.2f%%\n",
           "Random", random_stats.hits, random_stats.misses,
           100.0 * random_stats.hits / request_count);

    printf("\nNote: Random replacement may give different results "
           "each time the program runs.\n");

    return EXIT_SUCCESS;
}
