# Correctness test plan

The correctness suite is a gate before performance claims. It currently runs
the CLI with deterministic input and checks exact or invariant-based output.

Covered behaviors:

- reference sample replay
- price-time priority at one price level
- partial fills and aggregate trade accounting
- immediate-or-cancel behavior
- expiry of resting orders
- position limit rejection
- aggregate notional limit rejection
- mark-to-market P&L ledger output
- cancellation of a resting order
- malformed side, price, and quantity rejection
- cash and position conservation invariants
- reference versus threaded fill-stream equivalence

Required next cases:

- self-trade prevention
- multiple symbols under interleaved input
- median and midpoint behavior at timestamp boundaries
- rejected risk orders once risk controls exist
- P&L and mark price invariants once accounting exists

The expected outputs are fixtures rather than generated during a test run. This
keeps a behavior change visible in code review.
