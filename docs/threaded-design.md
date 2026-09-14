# Threaded engine design

## Goal

Add concurrency without changing matching semantics. The threaded engine must
produce the same accepted orders, rejection reasons, fills, positions, cash,
and P&L as the single-threaded reference for the same ordered replay.

## Ownership model

Each symbol is assigned to exactly one worker. A worker owns the order book and
the symbol mark. Orders for that symbol are processed in ingress order. No two
workers mutate the same symbol book.

The shared ledger owns cross-symbol client cash, positions, risk counters, and
aggregate notional. It uses a short critical section around admission and fill
updates. Matching itself remains outside that critical section.

## Queue model

- one fixed worker thread per configured worker slot
- bounded queues with explicit capacity
- preallocated per-worker queues to avoid queue allocation
- stable symbol-to-worker hashing
- a completion queue for fills and metrics
- backpressure counters when a queue is full

The first implementation will use standard mutex and condition-variable based
queues. Lock-free queues are out of scope until profiling shows queue locking
is the dominant cost.

## Event ordering

The ingress sequence number is preserved in every order. Each symbol worker
processes its own sequence subsequence in order. This is enough to preserve
price-time priority within each symbol. Cross-symbol fill order is not used to
define matching priority.

## Risk ordering

Risk admission occurs before routing. The shared ledger reserves the projected
position and notional under one lock. A rejected order never enters a worker
queue. When a resting order is cancelled or expires, its reservation is
released.

## Measurement cases

The threaded benchmark must include:

1. one worker, threaded plumbing enabled
2. two workers with evenly distributed symbols
3. one worker per hot symbol group
4. many symbols with one deliberately hot symbol

The one-worker case separates thread-pool overhead from parallel speedup. The
hot-symbol case prevents a misleading claim based only on embarrassingly
parallel symbol distribution.

An earlier batched queue experiment was slower because vector movement and
allocation outweighed the synchronization saved. That experiment remains in
the benchmark history. The current implementation uses one preallocated SPSC
queue per worker instead.

## Completion gates

The threaded engine is not benchmark-ready until:

- reference and threaded outputs match on deterministic replay
- queue capacity and rejection behavior are tested
- no order is lost or processed twice
- latency samples include queue wait and engine processing time separately
- 100K and 1M runs complete with three valid repetitions

The current prototype has completed only the matching and fill-equivalence
portion of these gates. Its first 1M result is about 695K orders per second,
which is about 1.03x the 677K single-threaded baseline.

The current implementation now uses a preallocated SPSC ring buffer for each
worker and a direct fill callback that avoids the temporary match vector in the
worker path. The best current 1M result is about 729K orders per second with 16
workers and 64 symbols, or about 1.07x the baseline.
