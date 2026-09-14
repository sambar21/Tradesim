# Native latency measurement

## What is measured

When enabled, the engine records elapsed time around one
`Market::process_order` call. The clock is `std::chrono::steady_clock`, so the
measurement is monotonic and is not affected by wall clock adjustments.

The interval includes order book lookup, matching, trade accounting, and the
decision to rest or discard the remaining quantity. It does not include stdin
parsing or process startup. This is the correct boundary for comparing engine
implementations, but it is not a complete exchange gateway latency measure.

## Output format

The option `--latency-csv PATH` writes one header followed by one row per order:

```text
order_id,latency_ns
```

Timing is disabled unless this option is supplied, so normal execution does not
allocate the timing vector or write timing files.

The Python benchmark runner reads the CSV and reports nearest-rank p50, p99,
and p999 values in nanoseconds. It also records the sample count so missing or
partial instrumentation cannot look like valid evidence.

## Initial smoke evidence

The first instrumented smoke run processed 5,000 orders in two valid
repetitions. The recorded result is
`benchmarks/results/run-20260913-172232.json`, with raw samples under
`benchmarks/results/latency-smoke/`.

This is instrumentation validation only. It is not a concurrency result and
should not be compared directly with the uninstrumented throughput baseline
because recording a CSV row adds overhead.
