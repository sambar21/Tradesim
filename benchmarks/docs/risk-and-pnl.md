# Risk and P&L semantics

## Position limit

`--position-limit N` applies a symmetric per-client per-symbol limit. A buy
projects a positive position and a sell projects a negative position. An order
is rejected when the absolute projected position exceeds `N`.

This first version checks the complete incoming order before matching. It is a
conservative admission rule and does not reserve risk for resting orders. That
reservation model is intentionally deferred until cancellation and order
ownership are refactored in the reference engine phase.

## Aggregate notional circuit breaker

`--notional-limit N` rejects an order when current executed notional plus the
order's full estimated notional exceeds `N`. The check is conservative because
the order may only partially fill. The breaker tracks executed notional through
the existing money-transferred counter.

Rejections are counted by stable reason code. `--risk-report` prints the total
and per-reason counts at the end of the run.

## Mark-to-market P&L

`--pnl-csv PATH` writes one event for each fill participant. Cash changes by the
trade notional, the position changes by the fill quantity, and the latest trade
price becomes the symbol mark. The ledger reports:

`cash + position * latest_mark`

This is a simple zero-initial-cash model suitable for comparing engine state.
Fees are not included in the current P&L ledger and will be made explicit when
the accounting model is refactored.
