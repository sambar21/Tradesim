# Benchmark plan

Status: baseline harness implemented; engine instrumentation pending.

## Objective

Measure whether engine changes improve throughput and tail latency under a
repeatable workload that resembles an exchange gateway: multiple symbols,
multiple clients, mixed buy/sell flow, partial fills, and a hot-symbol case.

The benchmark must compare implementations using the same generated input,
seed, machine, compiler settings, and run protocol.

## Measurement stages

1. **CLI baseline** - current single-threaded executable, end-to-end wall-clock
   throughput. This establishes a reproducible reference, not a final claim.
2. **Instrumented single-threaded engine** - per-order latency and fill/risk
   counters through a native benchmark adapter.
3. **Threaded engine** - the same workload and adapter with concurrency enabled.
4. **Stress and soak** - larger workloads, hot-symbol contention, and repeated
   runs to expose tail behavior and stability problems.

## Workload model

The generator uses deterministic pseudorandom data. Each order contains the
legacy CLI fields: timestamp, client, side, symbol, dollar price, share
quantity, and duration.

- symbols: configurable; default 16
- clients: configurable; default 256
- order sides: 50/50 buy and sell
- price: symbol-centered random walk with bounded spread
- quantity: 1–500 shares
- duration: mostly persistent, with a small IOC/expiry mix
- timestamps: nondecreasing simulated exchange time
- seed: fixed by configuration and recorded in every result

The generator also supports a hot-symbol profile later. That profile is
important because symbol sharding can scale well when symbols are independent,
while a single hot book exposes lock contention and queueing.

## Metrics

For the CLI stage:

- wall-clock duration
- completed process status
- orders submitted
- orders/second
- input bytes and SHA-256 workload identity
- stdout/stderr sizes and engine exit code

For the native adapter stage:

- accepted/rejected orders
- fills and traded quantity
- p50, p99, and p999 per-order latency
- matching, risk-check, and accounting substage latency
- peak queue depth and worker utilization

The current native timing hook measures the engine processing interval and
writes one row per order. Its scope and limitations are documented in
`benchmarks/docs/latency-design.md`.

No performance claim is valid unless the result records machine, compiler/build
label, build type, workload seed, order count, and engine revision.

## Reporting rules

- Warmups are excluded from reported runs.
- Use at least three measured repetitions for development comparisons.
- Report median throughput across repetitions and the full latency percentiles.
- Compare against the same baseline workload, not a newly generated workload.
- Treat a failed or partially processed run as invalid evidence.
- Keep raw JSON results; derived charts can be regenerated.

## Acceptance gates

Before claiming improvement:

1. Correctness tests pass on deterministic replay.
2. Baseline and candidate process the same number of orders and produce the
   same trade/accounting invariants.
3. The candidate has no unexplained rejected or dropped orders.
4. Throughput and latency are reported with environment metadata.
5. A 1M-order run completes successfully before using the 1M+ claim.

Correctness tests are required before each benchmark comparison. The current
suite and its coverage are documented in `tests/README.md` and
`benchmarks/docs/test-plan.md`.
