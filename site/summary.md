# Measurement summary

Pooled across every committed run. Latencies from shared
virtual machines: treat the spread as real uncertainty.

| architecture   |   runs |   fastest ns |   slowest ns |   ratio | first knee   | worst run-to-run spread   |
|:---------------|-------:|-------------:|-------------:|--------:|:-------------|:--------------------------|
| arm64-apple    |      6 |         1.02 |        168.4 |   165.3 | 5.9 MiB      | 17.0x                     |
| arm64-linux    |      6 |         1.18 |        140.5 |   119.2 | 9.2 MiB      | 3.3x                      |
| x86_64-linux   |      6 |         1.16 |        141.8 |   121.8 | 14.3 MiB     | 6.1x                      |
