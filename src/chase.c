#include "memprobe.h"
#include <stdlib.h>

/* =========================================================================
 * build_chain
 * ========================================================================= */
void *build_chain(void *buf, size_t n_nodes, size_t stride)
{
    if (n_nodes == 0)
        return NULL;

    /* 1. Allocate temporary index array */
    size_t *order = malloc(n_nodes * sizeof(size_t));
    if (!order)
        return NULL;

    /* 2. Fill with 0..n_nodes-1 */
    for (size_t i = 0; i < n_nodes; i++) {
        order[i] = i;
    }

    /* 3. Sattolo shuffle
     *
     * Loop from n_nodes-1 down to 1
     * Pick j such that j < i
     * Swap order[i] and order[j]
     */
    for (size_t i = n_nodes - 1; i > 0; i--) {
        size_t j = rand() % i;

        size_t tmp = order[i];
        order[i] = order[j];
        order[j] = tmp;
    }

    /* 4. Link shuffled nodes */
    for (size_t k = 0; k < n_nodes - 1; k++) {

        void *current =
            (char *)buf + order[k] * stride;

        void *next =
            (char *)buf + order[k + 1] * stride;

        /*
         * Store next pointer inside current node.
         *
         * Think about how:
         * p = *(void **)p;
         *
         * later reads that pointer.
         */
        *(void **)current = next;
    }

    /* 5. Close final cycle */

    void *last =
        (char *)buf + order[n_nodes - 1] * stride;

    void *first =
        (char *)buf + order[0] * stride;

    *(void **)last = first;

    free(order);

    return first;
}

/* =========================================================================
 * chase_ns_per_access
 * ========================================================================= */
double chase_ns_per_access(void *start, size_t n_accesses)
{
    const int repeats = 5;

    double best = 1e100;

    /*
     * 1. Warm-up pass
     *
     * Touch each node once before timing.
     */
    void *w = start;
    size_t wn = n_accesses;

    while (wn--) {
        w = *(void **)w;
    }

    __asm__ volatile("" : : "r"(w) : "memory");

    for (int r = 0; r < repeats; r++) {

        void *p = start;

        /*
         * 2. Get start timestamp
         */
        double t0 = now_seconds();

        size_t n = n_accesses;

        while (n--) {
            p = *(void **)p;
        }

        /*
         * Prevent optimisation
         */
        __asm__ volatile("" : : "r"(p) : "memory");

        /*
         * 3. Get end timestamp
         */
        double t1 = now_seconds();

        /*
         * 4. Compute elapsed ns
         */
        double ns_per_access =
            ((t1 - t0) * 1e9) / n_accesses;

        if (ns_per_access < best)
            best = ns_per_access;
    }

    return best;
}
