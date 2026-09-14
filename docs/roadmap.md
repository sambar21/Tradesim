# Implementation roadmap

This roadmap is intentionally limited to the smallest project that supports a
credible exchange-engine resume project.

The detailed performance rework needed for the 2.3x stretch target is in
`docs/major-rework-plan.md`.

## Phase 0: baseline and build hygiene

Status: complete.

- build the legacy engine with a supported Windows toolchain
- preserve a deterministic sample replay
- create the benchmark runner
- record 100K and 1M baseline results
- add initial correctness tests

Exit gate: clean build, passing replay tests, and reproducible baseline JSON.

## Phase 1: reference engine cleanup

Status: in progress. Numeric hardening, input validation, and invariant
verification are complete.

Goal: make the single-threaded engine a trustworthy correctness oracle.

- replace temporary match vectors with direct fill emission
- add order cancellation and order lookup
- make price and quantity types explicit
- remove console output from the matching path
- add invariant checks for book quantity and fill conservation

Exit gate: deterministic replay produces the same expected fills and accounting
after each refactor.

## Phase 2: risk and accounting

Status: complete for the first scoped version.

Goal: add the resume-worthy trading controls without building a full account
system.

- per-client, per-symbol position limits
- aggregate gross-notional circuit breaker
- explicit reject reasons and counters
- cash and position ledger
- realized and mark-to-market P&L after every fill

Exit gate: accepted orders, rejected orders, positions, and P&L are covered by
focused tests and replay invariants. The current implementation uses
conservative full-order admission checks and documents the missing resting-order
reservation model.

## Phase 3: native latency and benchmark adapter

Status: partially complete.

- native per-order timing is implemented
- p50, p99, and p999 extraction is implemented
- add fill, rejection, queue-depth, and worker metrics
- add a machine-readable fill and accounting output for equivalence tests

Exit gate: one command produces throughput, tail latency, counters, and the
workload identity.

## Phase 4: bounded symbol-partitioned concurrency

The detailed design is in `docs/threaded-design.md`. The implementation must
pass equivalence tests before throughput is compared.

Goal: test a practical parallel design with clear ownership.

- fixed worker pool
- bounded per-worker queues
- stable symbol routing
- backpressure measurement
- one-worker control run
- multi-symbol and hot-symbol stress runs

Exit gate: threaded output matches the reference engine and performance is
reported for at least three worker configurations.

## Phase 5: evidence and resume packaging

- rerun the exact baseline and threaded workloads
- report median throughput across repetitions
- report p50, p99, and p999 latency
- explain hardware, compiler, build flags, and workload mix
- update the resume draft with measured numbers only

Exit gate: every resume claim links to a result file and a documented test
configuration.
