# memprobe: Measuring Memory Hierarchies Across Three Processor Architectures

**Teniola Oluwaseyitan** · CS 321 · Fall 2026 · [github.com/Teniola473/memprobe](https://github.com/Teniola473/memprobe)


## 1. What I measured and how

This project measures memory hierarchy behaviour on three different systems: an x86-64 Linux virtual machine, an Arm64 Linux virtual machine running on Microsoft Cobalt hardware, and an Arm64 Apple virtual machine. The goal was to estimate cache-line size, cache capacities, and memory access latencies using dependent pointer chasing.

The benchmark uses a randomly ordered pointer chain. Each node contains a pointer to the next node, and each load depends on the result of the previous load:

```c
p = *(void **)p;
```

This dependency prevents the processor from issuing multiple memory accesses in parallel and therefore measures latency rather than throughput. A sequential array walk would allow the hardware prefetcher to predict future accesses, making the measurements less representative of true memory latency.

The random pointer chain is generated using Sattolo's algorithm. Unlike a normal shuffle, Sattolo's algorithm creates a single cycle containing every node exactly once. This avoids creating multiple disconnected cycles and guarantees that traversing the chain eventually visits every node in the data structure.

Each timing measurement begins with a warm-up pass. The warm-up touches every node once before timing starts, ensuring that page faults and first-touch allocation overhead do not affect the measured results. Compiler barriers were placed both after the warm-up pass and after the timed loop to prevent the optimizer from removing the pointer chase.

For every measurement point, the benchmark was repeated five times. The minimum result was recorded rather than the average. Noise in a shared virtual machine can only increase execution time, not reduce it below the true latency. Taking the minimum therefore provides the best estimate of uncontended hardware behaviour.

Two experiments were performed.

### Stride sweep

The first experiment measured cache-line behaviour by varying the spacing between consecutive nodes while keeping the overall memory footprint fixed at 256 MiB.

Stride values ranged from 8 bytes to 1024 bytes. A stride of 4 bytes was not possible because the stored pointers themselves occupy 8 bytes. The benchmark used a two-level structure consisting of randomly ordered blocks containing sequential nodes. This design was chosen because a fully random chain would produce a flat curve and would not reveal cache-line behaviour.

Early versions of the benchmark used 1 KiB blocks. However, the resulting measurements showed the cost increasing almost linearly with stride rather than flattening near the cache-line size. Investigation showed that the hardware stream prefetcher was successfully predicting accesses inside the sequential blocks. The benchmark was therefore modified to use groups of 128 bytes, preventing the prefetcher from following long streams of neighbouring cache lines.

### Working-set sweep

The second experiment measured cache capacities and latency plateaus by fixing the stride at 128 bytes and varying the total working-set size.

Working-set sizes ranged from 1 KiB to 256 MiB. Each size increased by a factor of 1.25 relative to the previous size. Using powers of two would have produced large gaps and made it harder to identify cache boundaries accurately.

For very small working sets, a single traversal would have contained too few accesses to measure accurately. Therefore, the benchmark used the larger of either the node count or two million accesses. Small working sets were traversed many times, while large working sets were traversed at least once around the complete chain.

Data collection was performed across six working-set runs and five stride-sweep runs between 29 November and 3 December 2026. All measurements were collected on GitHub Actions runners. An unexpected complication was that the x86 runner pool contained multiple processor models, including AMD EPYC 9V74, AMD EPYC 9V45, AMD EPYC 7763 and Intel Xeon Platinum 8573C systems.

## 2. Results

### Cache-line size

The stride sweep showed a clear knee on all three architectures.

| Architecture | Measured line-size knee |
|---|---|
| x86_64-linux | ~128 B |
| arm64-linux (Cobalt) | ~128 B |
| arm64-apple | ~128 B |

The Apple result agrees with the reported 128-byte cache line. However, both x86 and Cobalt report 64-byte cache lines in system information. The most likely explanation is neighbouring-line prefetching. At a stride of 64 bytes, the measured latency was approximately half of full DRAM latency, suggesting that the adjacent cache line was fetched automatically and made effectively free.

The Intel Xeon run provided additional evidence for this interpretation. Unlike the AMD runs, the Intel result flattened at 64 bytes rather than 128 bytes. This demonstrates that the benchmark is capable of revealing a 64-byte line size and that the 128-byte knee observed elsewhere reflects processor behaviour rather than a flaw in the code.

### Working-set sweep

The working-set sweep produced staircase-shaped latency curves corresponding to successive cache levels.

#### x86_64-linux

The x86 results showed four distinct regions corresponding to L1, L2, L3, and DRAM.

- L1 latency approximately 1 ns
- L2 latency approximately 3-4 ns
- L3 latency approximately 13 ns
- DRAM latency ranged from approximately 96 ns to 154 ns across runs. The lower values were observed on the EPYC 7763 runs, while the higher values appeared on the EPYC 9V74 and 9V45 runs.

The first L1 knee appeared near 32-48 KiB depending on which physical processor backed the virtual machine.

One unexpected result was that the x86 runner did not always provide the same hardware. Across different runs the benchmark executed on AMD EPYC 9V74, AMD EPYC 9V45, AMD EPYC 7763, and Intel Xeon Platinum 8573C systems. The wider shaded bands in the x86 graphs therefore represent both measurement variability and genuine architectural differences.

#### arm64-linux (Microsoft Cobalt)

The Cobalt machine displayed stable L1 and L2 plateaus across runs.

- L1 latency approximately 1.2 ns
- L2 latency approximately 4 ns
- Memory latency approximately 100-140 ns

The expected 128 MiB shared cache was not clearly visible. Instead, latency began increasing significantly around 8-12 MiB. This suggests that a virtual machine may not have access to the entire shared cache capacity or that cache sharing between tenants obscures the true boundary.

#### arm64-apple

The Apple machine appeared to have one fewer clearly visible cache level.

- L1 latency approximately 1 ns
- L2 latency approximately 6-8 ns
- Memory latency approximately 100-200 ns

The transition out of the large shared L2 cache occurred much earlier than the reported 12 MiB capacity in several runs. Some runs suggested a knee around 3-6 MiB, while others extended close to 12 MiB. The Apple measurements also showed substantially larger run-to-run variation than the other platforms.

### Summary Table

| Architecture | Line size | First knee | Fastest | Slowest |
|---|---|---|---|---|
| x86_64-linux | ~128 B observed | ~32-48 KiB | ~1.16 ns | ~141.8 ns |
| arm64-linux | ~128 B observed | ~64 KiB | ~1.18 ns | ~140.5 ns |
| arm64-apple | ~128 B observed | ~128 KiB | ~1.02 ns | ~168.4 ns |

![Comparison](site/plots/comparison.png)

## 3. Comparison

The three platforms show noticeably different memory hierarchies.

Apple provides the largest L1 cache, with a capacity near 128 KiB. Cobalt sits in the middle with 64 KiB, while the AMD and Intel systems typically provide between 32 KiB and 48 KiB. This difference appears clearly in the position of the first latency knee and is consistent with the processor specifications.

Apple also appears to have fewer visible hierarchy levels than the other systems. The x86 processor presents distinct L1, L2, and L3 plateaus before reaching DRAM. Apple instead transitions from L1 into a large shared cache and then directly into memory. This creates a simpler staircase shape with fewer clearly defined plateaus.

L1 latencies were similar on all three architectures. The fastest x86 measurements were slightly below 1 ns on the EPYC 9V45 runs, but the Intel Xeon run reached about 1.62 ns. Apple was typically close to 1 ns, and Cobalt was around 1.18 ns. As a result, there is no single x86 L1 latency, because the x86 results actually came from several different processors.

One potentially interesting difference appeared in the stride sweep. The AMD and Cobalt runs continued increasing in latency up to approximately 128 bytes, while the single Intel Xeon run flattened at 64 bytes. This is consistent with the possibility that neighbouring-line prefetching affects the AMD and Cobalt systems differently, but the evidence is limited because only one Intel run was collected. The result is suggestive rather than conclusive and should be interpreted as a possible architectural difference rather than a firmly established one.

## 4. Average memory access time

Average Memory Access Time (AMAT) can be estimated using:

$$
\text{AMAT} = \text{Hit Time} + \text{Miss Rate} \times \text{Miss Penalty}
$$

A multilevel cache hierarchy extends this recursively:

$$
\text{AMAT} = t_{L1} + MR_{L1}\Big(t_{L2} + MR_{L2}\big(t_{L3} + MR_{L3}\, t_{\text{DRAM}}\big)\Big)
$$

Using measured latencies from the benchmark and assuming a 95% L1 hit rate, 90% L2 hit rate, and 95% L3 hit rate gives an estimated AMAT of only a few nanoseconds on modern processors despite DRAM latencies exceeding 100 ns.

The result is highly sensitive to the assumed hit rates. Increasing the L1 miss rate by only a few percentage points causes a much larger increase in AMAT because each miss exposes significantly slower levels of the hierarchy. As a result, real application behaviour depends more heavily on locality of reference than on raw DRAM latency alone.

## 5. What these measurements cannot support

All measurements were collected on shared GitHub Actions virtual machines. As a result, some conclusions are more reliable than others.

All measurements were collected on shared virtual machines. As a result, some conclusions are much stronger than others.

The strongest conclusions involve private caches. L1 and L2 latency measurements were extremely stable across repeated runs. In several cases, repeated measurements differed by less than one percent. This indicates that private cache measurements are reliable and largely unaffected by other users.

The weakest conclusions involve shared cache capacity and DRAM latency. The widest shaded bands always appeared at the right side of the graphs where memory accesses leave the private caches. On Apple, some working-set sizes differed by more than an order of magnitude between runs. Similar effects appeared on both x86 and Cobalt near the largest working sets.

The benchmark can therefore support statements about the overall shape of the memory hierarchy but cannot determine exact cache capacities with high confidence. Shared caches may be partitioned, oversubscribed, or partially hidden by the hypervisor. Likewise, memory latency measurements include contention from other virtual machines using the same hardware.

The reported cycles-per-access values should also be interpreted carefully because they depend on an assumed clock frequency of 3 GHz. Clock frequency was not measured directly, and modern processors may change frequency dynamically during execution.

Another limitation is that the stride benchmark cannot distinguish perfectly between a true 128-byte cache line and a 64-byte cache line combined with aggressive neighbouring-line prefetching. Additional hardware counters or lower-level processor instrumentation would be required to separate these effects.

Finally, only a small number of runs were collected over a period of several days. Repeated measurements showed that some apparent differences disappeared when the experiment was repeated. For example, one AMD EPYC 7763 run appeared to show significantly lower DRAM latency than another run on the same processor. This demonstrates why single measurements should not be treated as definitive evidence.

Overall, the measured hierarchy shapes and relative trends are reliable. Exact capacities, exact latencies, and detailed explanations for architectural behaviour require dedicated hardware and stronger control of the measurement environment than was available in a shared cloud VM.

## 6. References

- Null, L., & Lobur, J. *The Essentials of Computer Organization and Architecture*, Sections 6.1-6.4.
- Bryant, R. E., & O'Hallaron, D. *Computer Systems: A Programmer's Perspective*, Chapter 6.
- Sattolo, S. (1986). An algorithm to generate a random cyclic permutation. *Information Processing Letters*, 22(6), 315-317.
- CS 321 Project Specification: memprobe.
- GitHub Actions runner system information collected in `machine.txt` files committed under `data/`.

AI assistance was used to explain concepts, review code, and provide writing feedback.
