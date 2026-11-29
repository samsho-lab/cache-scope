# Cache Scope

Compare FIFO, LRU, and bucketed LFU using the same reproducible workload.

**Focus:** C++ / performance engineering · **Status:** working, scoped portfolio prototype

## The engineering problem

The highest hit ratio does not automatically produce the lowest overhead. Cache Scope measures both against a hot set that shifts halfway through the trace, exposing policy adaptation and bookkeeping costs.

## Run it

A C++17 compiler and Python 3.12+. No third-party dependencies.

From this repository's root:

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror cache_scope.cpp -o cache_scope
python3 benchmark.py
```

## What it demonstrates

- FIFO/LRU using a list plus hash index; LFU using frequency buckets with LRU tie-breaking.
- Average O(1) lookup/update under hash-table assumptions.
- Five runs per policy with median nanoseconds per request and exact hit counts.
- Randomized comparisons against an independent Python reference.

## Design decisions

The timed loop excludes trace parsing and process startup, and includes cache allocation/eviction work. All runs start cold. The benchmark uses one workload and one capacity; results are observations about that experiment, not a universal policy ranking.

The main implementation starts in [`cache_scope.cpp`](cache_scope.cpp). Sample inputs contain synthetic data.

## Test it

```sh
python3 -m unittest discover -v
```

144 combinations of seeded traces, capacities, and policies checked against a reference, plus empty and invalid inputs. Compilation uses warnings as errors.

## Limits

Single thread, keys only, fixed entry capacity, no actual value storage or memory budget, no frequency aging, no hardware performance counters. Trace input is loaded into RAM. Machine scheduling and compiler choices affect timings. The policies are educational implementations rather than a drop-in production cache.

## A useful next experiment

Add scan-heavy and Zipfian workloads, capacity sweeps, bytes-per-entry measurements, and repeated trials across machines before recommending a policy.
