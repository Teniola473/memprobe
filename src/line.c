/* ===========================================================================
 *  line.c -- cache line size by stride sweep.   YOU IMPLEMENT cmd_line.
 *
 *  IDEA: allocate a buffer bigger than the last-level cache. Chase it with
 *  node spacing (stride) of 4, 8, 16 ... 1024 bytes. While the stride is
 *  SMALLER than a cache line, several nodes share one line and one miss, so
 *  the cost per access is low. Once the stride reaches the line size, every
 *  access needs its own line. The curve flattens there.
 *
 *  WHAT YOU EXPECT TO SEE: a rise that levels off at 64 bytes on x86-64 and
 *  on most Arm server parts, and at 128 bytes on Apple Silicon. Do not
 *  assume -- measure it, then compare with what `memprobe verify` reports.
 *
 *  WRITE one CSV row per stride:   stride_bytes,ns_per_access,reps
 * ======================================================================== */
#include "memprobe.h"
#include <stdlib.h>

int cmd_line(const char *csv_path)
{
    FILE *csv = open_csv(csv_path, "stride_bytes,ns_per_access,reps");
    if (csv_path && !csv)
        return 1;

    const size_t size = 256ULL * 1024 * 1024; /* 256 MiB */

    for (size_t stride = 8; stride <= 1024; stride *= 2) {

        size_t block_size = (stride < 128) ? 128 : stride;

        void *buf = alloc_aligned(block_size, size);
        if (!buf) {
            if (csv)
                fclose(csv);
            return 1;
        }

        /* Number of nodes in the entire buffer at this stride */
        size_t n_accesses = size / stride;

        /* Level 1: random chain of blocks */
        void *first =
            build_chain(buf, size / block_size, block_size);

        if (!first) {
            free_aligned(buf);
            if (csv)
                fclose(csv);
            return 1;
        }

        /* Level 2: link nodes inside each block */
        void *block = first;
        size_t n_blocks = size / block_size;

        for (size_t b = 0; b < n_blocks; b++) {

            /* Save next block before overwriting anything */
            void *next_block = *(void **)block;

            char *base = (char *)block;
            size_t nodes_per_block = block_size / stride;

            for (size_t i = 0; i + 1 < nodes_per_block; i++) {
                void *current = base + i * stride;
                void *next = base + (i + 1) * stride;

                *(void **)current = next;
            }

            if (nodes_per_block > 1) {
                void *last_node =
                    base + (nodes_per_block - 1) * stride;

                *(void **)last_node = next_block;
            }

            block = next_block;
        }

        double ns = chase_ns_per_access(first, n_accesses);

        printf("%zu,%.3f,%d\n",
               stride,
               ns,
               5);

        if (csv) {
            fprintf(csv,
                    "%zu,%.3f,%d\n",
                    stride,
                    ns,
                    5);
        }

        free_aligned(buf);
    }

    if (csv)
        fclose(csv);

    return 0;
}
