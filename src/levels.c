/* ===========================================================================
 *  levels.c -- cache capacities and latencies.  YOU IMPLEMENT cmd_levels.
 *
 *  IDEA: fix the node spacing at one cache line. Sweep the WORKING SET from
 *  about 1 KiB up to 256 MiB, multiplying by 1.25 each step (doubling is too
 *  coarse to locate a 32 KiB L1). Plot ns per access against working set.
 *
 *  WHAT YOU EXPECT TO SEE: flat PLATEAUS where the working set still fits in
 *  a level, separated by KNEES where it stops fitting. Plateau height is
 *  that level's latency; knee position is roughly that level's capacity.
 *
 *  A REAL HIERARCHY SPANS A LARGE RANGE -- roughly 1 ns in L1 up to 80-100 ns
 *  in DRAM. If your fastest and slowest differ by less than about 3x, the
 *  prefetcher is still winning and your chain is probably not random.
 *
 *  WRITE:  working_set_bytes,ns_per_access,cycles_per_access,reps
 *  (cycles = ns * assumed_GHz; state the frequency you assumed in REPORT.md)
 * ======================================================================== */
#include "memprobe.h"
#include <stdlib.h>

int cmd_levels(const char *csv_path)
{
    FILE *csv = open_csv(
        csv_path,
        "working_set_bytes,ns_per_access,cycles_per_access,reps");

    if (csv_path && !csv)
        return 1;

    const size_t stride = 128;
    const size_t max = 256ULL * 1024 * 1024; /* 256 MiB */
    const double ghz = 3.0;

    void *buf = alloc_aligned(128, max);
    if (!buf) {
        if (csv)
            fclose(csv);
        return 1;
    }

    for (double ws = 1024.0; ws <= (double)max; ws *= 1.25) {

        size_t bytes = (size_t)ws;

        size_t n_nodes = bytes / stride;
        if (n_nodes < 2)
            continue;

        void *first = build_chain(buf, n_nodes, stride);

        if (!first) {
            free_aligned(buf);

            if (csv)
                fclose(csv);

            return 1;
        }

        size_t n_accesses =
            (n_nodes > 2000000) ? n_nodes : 2000000;

        double ns =
            chase_ns_per_access(first, n_accesses);

        double cycles = ns * ghz;

        printf("%zu,%.3f,%.1f,%d\n",
               bytes,
               ns,
               cycles,
               5);

        if (csv) {
            fprintf(csv,
                    "%zu,%.3f,%.1f,%d\n",
                    bytes,
                    ns,
                    cycles,
                    5);
        }
    }

    free_aligned(buf);

    if (csv)
        fclose(csv);

    return 0;
}
