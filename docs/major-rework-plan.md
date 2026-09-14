# Major rework plan for the 2.3x target

## Objective

Reach at least 2.3x throughput over the frozen single-threaded reference on
the same 1M-order workload, while preserving fill-level equivalence, risk
behavior, and P&L invariants.

The target is a stretch goal. We will not change the workload or remove
correctness checks to manufacture the number.

## Design principles

- The current engine becomes a permanent correctness oracle.
- Every optimization is measured against the same input hash.
- The hot path must not allocate per order.
- A symbol book has one writer and one owner.
- Cross-symbol state is sharded or updated through explicit ownership.
- Output is buffered locally and merged after processing.
- Lock-free structures are used only where the topology justifies them.
- Each phase has a correctness gate and a performance gate.

## Phase A: freeze the oracle

Before changing matching behavior:

- export a canonical fill stream from the reference engine
- export risk decisions, positions, cash, and P&L snapshots
- add deterministic replay hashes
- save the 1M baseline input and result metadata
- add randomized differential tests for small order streams

Exit gate: the reference replay is deterministic across repeated runs and all
existing tests pass with verification enabled.

## Phase B: build a native benchmark path

The CLI benchmark includes parsing, string construction, and process behavior.
That is useful for end-to-end evidence but noisy for engine optimization.

Add a native benchmark adapter that:

- loads compact typed orders once
- replays the same in-memory order array for every repetition
- measures dispatch, queue wait, matching, risk, accounting, and merge stages
- records per-worker utilization and queue depth
- writes fills and metrics after the timed region

Keep the CLI benchmark as a separate end-to-end test. Use the native adapter to
guide optimization.

Exit gate: CLI and native runs agree on fills and aggregate accounting for the
same typed order stream.

Status: the first native adapter is complete for matching and fill digests. The
native eight-worker result is about 2.34x the native reference. Risk, P&L,
cancellation, stage timings, and worker utilization are still pending.

## Phase C: remove hot-path allocation

The current engine allocates or copies in several places. Replace them in this
order:

1. Replace `priority_queue<Order>` copies with an order record containing a
   stable ID, price, remaining quantity, side, and timestamps.
2. Add an order arena or slab allocator for resting orders.
3. Store order IDs or pointers in price-level containers instead of copying full
   strings and client data.
4. Intern symbol and client identifiers into integer IDs before timing begins.
5. Use preallocated per-worker fill buffers.
6. Keep cancellation and expiration metadata in generation-safe tables.

Exit gate: allocation count per processed order is zero in the timed engine
path, except for explicitly documented capacity growth.

## Phase D: redesign the order book

The current heap model is simple but expensive for a high-rate engine and makes
cancellation lazy.

Use:

- price levels ordered by price
- FIFO intrusive queues within each price level
- direct best bid and best ask references
- an order ID table for cancellation
- an expiration index owned by the symbol worker

This preserves price-time priority while making partial fills and cancellation
operate on stable records instead of copied objects.

Exit gate: randomized differential tests match the frozen reference across
partial fills, equal-price priority, IOC, expiry, cancellation, and self-trade
prevention.

## Phase E: worker and ledger ownership

The final threaded architecture will separate state by ownership:

- ingress owns typed input and sequence assignment
- each symbol worker owns its order books and mark prices
- each worker owns its fill buffer and metrics counters
- client risk state is sharded by client ID
- aggregate notional state uses a dedicated admission shard or sequenced risk
  gate
- accounting updates are applied by ownership, not through one global mutex

Risk reservations must be part of the order lifecycle. Admission reserves the
projected position and notional. Fill, cancellation, and expiration release or
consume the reservation.

Exit gate: the threaded engine matches the reference for fills, rejection
reasons, reservations, positions, cash, and P&L.

## Phase F: remove dispatch bottlenecks

Test these configurations separately:

1. one worker with native typed input
2. one worker with SPSC queues
3. four workers with 16 symbols
4. eight workers with 64 symbols
5. sixteen workers with 256 symbols
6. a hot-symbol workload

Use per-worker SPSC rings and preallocated records. Avoid a global result mutex.
Do not sort all fills globally in the timed region. Preserve sequence metadata
and merge only for reporting.

Exit gate: worker utilization is balanced and queue wait is a minority of total
engine time.

## Phase G: latency and stress evidence

The final latency path must measure two intervals:

- end-to-end order latency from ingress to completion
- engine latency from worker dequeue to completion

Report p50, p99, and p999 for both. Run warmups, three or more measured
repetitions, 1M orders, and a longer soak run. Keep latency instrumentation in
a separate build or sampling mode so throughput numbers are not contaminated.

## Performance gates

| Gate | Required result |
|---|---|
| Reference correctness | 100 percent fill and accounting equivalence |
| Native single-threaded | same or better than current baseline |
| Four workers | measurable improvement with no correctness drift |
| Eight or sixteen workers | at least 1.5x before further optimization |
| Final target | at least 2.3x on the frozen workload |

If the engine reaches 1.8x and profiling shows a hardware or workload ceiling,
we will document the ceiling honestly. If the profile shows avoidable overhead,
we continue the rework.

## What not to do

- Do not claim 2.3x from a different order count or symbol mix.
- Do not compare instrumented latency builds with uninstrumented throughput
  builds.
- Do not add lock-free code without a queue contention measurement.
- Do not discard fill equivalence because aggregate totals match.
- Do not let risk and P&L become a single global mutex in the final design.
