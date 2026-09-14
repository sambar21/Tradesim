# TradeSim architecture

## Architecture choice

The engine will use symbol ownership rather than shared mutable order books.
Each symbol belongs to one matching worker. An ingress stage validates the
order envelope and routes it to the owning worker. The worker alone mutates the
symbol order book, which keeps matching deterministic and avoids a lock around
the hot path.

The reference implementation remains single-threaded and uses the same order
book and accounting rules. This gives us a correctness oracle for the threaded
implementation.

## Components

### Order ingress

Parses the replay format and assigns a monotonic order ID. It does not perform
matching. Production network adapters are outside this project.

### Risk gate

Runs before an order reaches the book:

- validates symbol, side, price, and quantity
- checks projected per-client symbol position
- checks projected aggregate gross notional
- returns an explicit rejection reason

The risk gate must be deterministic and must not partially mutate positions.

### Symbol router

Maps each symbol to one worker using a stable symbol-to-worker assignment. A
single symbol is never processed concurrently by two workers. This avoids lock
ordering problems and preserves price-time behavior.

### Matching worker

Owns one or more symbol books. It handles expiration, cancellation, matching,
and fill creation. Fills are emitted in deterministic order.

The current cancellation command is `timestamp CANCEL order_id`. The reference
implementation uses lazy removal from priority queues and tracks active order
IDs. The future symbol router will make cancellation ownership direct instead
of scanning books.

### Accounting service

Consumes fills and updates client cash, position, realized P&L, and the latest
mark price. Mark-to-market P&L is calculated from the latest trade price for
each symbol, with an explicit policy for symbols that have no trade yet.

### Metrics sink

Records accepted orders, rejected orders by reason, fills, shares traded,
queue depth, and per-order latency. Metrics are written after the run so the
hot path does not print to the console.

## Concurrency model

The first threaded version will use a fixed worker pool and bounded queues.
There will be no unbounded thread creation. The benchmark will compare:

1. single-threaded reference engine
2. one worker with the same threaded plumbing
3. multiple workers with several symbols
4. multiple workers with one hot symbol

The one-worker threaded case is important because it reveals overhead from
queues and synchronization before we attribute any change to parallelism.

## Correctness contract

For the same ordered input, the reference and threaded implementations must
agree on:

- accepted and rejected order IDs
- rejection reasons
- fill sequence
- fill quantities and prices
- final positions and cash
- realized and unrealized P&L

If a workload is partitioned in a way that changes event order, it is not a
valid comparison for this project.
