# Lockfree Queue Benchmark

Benchmark suite comparing **concurrent queue implementations** and concurrency patterns:

- Mutex-protected queue
- Boost.Lockfree queue
- SPSC (single-producer single-consumer) ring buffer (atomic)
- MPSC (multi-producer single-consumer) ticketed queue (atomic)
- SPMC (single-producer multi-consumer) ticketed queue (atomic)
- MPMC (multi-producer multi-consumer) bounded queue (Vyukov-style)

The benchmark runs tests for thread counts (1, 2, 4, 8, 16) and outputs a CSV file (`results/results.csv`) with mean execution times and other statistics.

## Build

Requires **CMake** and **Boost** (for `boost::lockfree`):

```bash
git clone https://github.com/leonardorufino/lockfree-queue-benchmark
cd lockfree-queue-benchmark
cmake -B build
cmake --build build -j
```

## Run Benchmark
```bash
./build/lockfree-queue-benchmark
```

- Results are written to `results/results.csv`.
- Summary statistics are also printed to stdout.

## Generate Charts
Use the Python script to generate plots from the CSV:

```bash
pip install pandas matplotlib seaborn
python3 scripts/plot_results.py --csv results/results.csv --outdir results/plots
```

- Line/dot plots show execution time vs threads per queue type.
- Bar charts compare queue types for the same producer/consumer counts.

## Notes
- Each test uses a fixed total number of messages (configurable in queue_benchmark.cpp) to ensure fair comparison.
- The first iteration of each configuration is treated as a warm-up and discarded. Measured runs are averaged.
- The default queue capacity is 65536 (a power of two value is required for the same tests). Ensure capacity is large enough for your workload.
- For accurate results, consider pinning threads to cores, disabling turbo boost/frequency scaling, and running on an isolated machine.
