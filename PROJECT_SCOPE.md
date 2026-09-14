# TradeSim project scope

## Project goal

TradeSim is a research-grade C++ exchange matching engine and benchmark
simulator. It models the critical path from order admission through risk checks,
price-time matching, fills, position updates, and mark-to-market reporting.

The project is intentionally scoped as a single-process exchange core. It is
not intended to become a full brokerage platform, exchange gateway, or trading
strategy system.

## The user story

An exchange operator needs to process a deterministic stream of orders for
multiple symbols. Each order must be validated, matched according to price-time
priority, and reflected in client positions and P&L. The operator also needs
evidence about throughput, tail latency, and the behavior of risk controls under
load.

## In scope

- Limit orders with buy and sell sides.
- Price-time priority within each symbol.
- Partial fills, IOC orders, expiration, and cancellation.
- Per-client positions and cash balances.
- Per-symbol position limits.
- Aggregate gross-notional circuit breaker.
- Deterministic replay from a recorded order stream.
- Single-threaded reference implementation.
- Thread-pool implementation partitioned by symbol ownership.
- Throughput and p50, p99, p999 latency measurements.
- Correctness invariants and repeatable benchmark evidence.

## Explicitly out of scope

- Network protocols such as FIX, OUCH, or WebSocket.
- Persistent databases, recovery logs, and exchange-grade fault tolerance.
- Market data dissemination and subscriber fanout.
- Matching auctions, derivatives, options, or complex order types.
- A real brokerage account system or real money movement.
- Lock-free data structures without a measured need.
- Claims about production exchange capacity beyond the documented test machine.

## Definition of done

The project is complete when:

1. The reference engine passes deterministic behavior tests.
2. The threaded engine produces the same fills, positions, and P&L as the
   reference engine for the same replay.
3. Risk rejection reasons and counters are observable.
4. The benchmark suite runs 1M orders and records valid throughput results.
5. Native timing reports p50, p99, and p999 engine latency.
6. A concurrency comparison documents workload, hardware, compiler, and build
   flags.
7. The README and resume draft match measured behavior rather than intended
   behavior.
