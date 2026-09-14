# Benchmark issues log

## BL-001 - No Windows build toolchain detected

**Observed:** `make` and `g++` are not available in the current environment.

**Impact:** The checked-in binary cannot be rebuilt or trusted as a current
Windows benchmark executable. It may be a binary for another platform.

**Disposition:** The harness accepts an explicit executable and records launch
failures. Install/configure a supported C++ toolchain before collecting valid
baseline numbers.

## BL-002 - Existing CLI has no latency instrumentation

**Observed:** The executable reads stdin and prints aggregate output; it does
not expose per-order timing or concurrent execution.

**Impact:** The first harness can measure only end-to-end throughput.

**Disposition:** Add a native benchmark adapter after deterministic correctness
tests. Do not manufacture percentile latency from wall-clock duration.

## BL-003 - No existing benchmark or test suite

**Observed:** The repository contains the implementation and sample text files,
but no automated test or performance framework.

**Impact:** Performance work currently lacks a correctness guardrail.

**Disposition:** Build the deterministic replay tests alongside the next engine
refactor, before introducing thread-pool behavior.

## BL-004 - Managed Python temp directory permissions

**Observed:** Python could create a temporary directory but could not write or
clean files under the environment's default temp location.

**Impact:** The first harness smoke test failed before launching the engine.

**Disposition:** Benchmark workloads are now written beside their JSON result
under `benchmarks/results`, making the exact input persistent and replayable.

## BL-005 - Legacy C++11 flag incompatible with available Windows headers

**Observed:** Clang failed inside the installed MSVC standard library because
the headers use C++14/17 language features.

**Impact:** The original project could not be rebuilt with the available native
toolchain.

**Disposition:** The Makefile now targets C++17. The project code itself did not
need a language-level rewrite for this change.

## BL-006 - POSIX `getopt.h` unavailable on Windows

**Observed:** After the language standard was corrected, compilation stopped at
`#include <getopt.h>`.

**Impact:** The project was not portable to the selected Windows toolchain.

**Disposition:** Replaced the small option parser with standard C++ logic while
preserving `-v`, `-m`, `-p`, `-t`, `-g SYMBOL` and their long forms.

## BL-007 - No compiler was initially installed

**Observed:** `g++`, `clang++`, `cl`, and `cmake` were initially unavailable;
WSL enumeration was denied by the managed environment.

**Impact:** No fresh native executable or valid performance baseline could be
produced at the start of the work.

**Disposition:** LLVM/Clang 22.1.8 was installed through Windows Package
Manager. The engine now builds and the 100K/1M baseline runs are recorded.

## BL-008 - Instrumentation changes the measured hot path

**Observed:** Native latency recording writes one sample per order and adds
clock calls to `process_order`.

**Impact:** Instrumented throughput is lower and cannot be compared directly
with the original uninstrumented baseline.

**Disposition:** The benchmark runner records whether latency output was
requested. Throughput comparisons use matching instrumentation settings, while
latency claims use the native samples.

## BL-009 - Original project description was broader than the implementation

**Observed:** The desired resume bullets implied risk controls, live P&L, a
thread pool, and 2.3x improvement, but the repository initially had none of
those features or measurements.

**Impact:** Implementing everything at once would make the project difficult to
validate and would risk unsupported resume claims.

**Disposition:** The scope is now a staged single-process exchange core with a
reference implementation, explicit risk and accounting phases, symbol-owned
concurrency, and evidence gates before each resume claim.

## BL-010 - Current risk checks do not reserve resting-order exposure

**Observed:** The first risk phase checks the incoming order against current
position and executed notional, but the current book does not expose a
reservation lifecycle for open orders.

**Impact:** A client can submit multiple resting orders whose combined future
fills would exceed a limit.

**Disposition:** The first implementation uses conservative full-order checks
and documents the limitation. Reservation-aware checks are scheduled after
cancel and order ownership support are added.

## BL-011 - Aggregate accounting used 32 bit counters

**Observed:** Trade totals, transfers, commissions, and client transfer values
were stored as `int`.

**Impact:** Larger replay workloads could overflow monetary totals and produce
invalid benchmark or accounting results.

**Disposition:** Aggregate money, quantity, position, and P&L values now use
64 bit types. The `--verify` mode checks conservation after each order.

## BL-012 - Cancellation initially regressed order parsing

**Observed:** Adding the `timestamp CANCEL order_id` command consumed the client
name twice for normal order lines.

**Impact:** The existing sample replay failed before matching began.

**Disposition:** The parser now treats the second token as either the command
`CANCEL` or the client name, and the full correctness suite runs after parser
changes.

## BL-013 - Aggregate equivalence was too weak for first threaded check

**Observed:** The first threaded smoke check compared only trade count, shares,
and notional. A fill ordering difference remained hidden.

**Impact:** Aggregate totals could pass while price-time fill sequencing was
wrong.

**Disposition:** Both engines now export fill streams. The equivalence test
compares incoming order ID, participant IDs, symbol, quantity, and price while
preserving the fill sequence for one incoming order.

## BL-014 - Initial worker pool does not yet include shared account state

**Observed:** The first threaded executable owns matching books and produces
equivalent fills, but its accounting output is limited to aggregate notional.

**Impact:** It cannot yet support the full risk, P&L, cancellation, or concurrent
latency resume claims.

**Disposition:** Treat it as a matching-only prototype. Integrate a shared
ledger and routed lifecycle events before claiming final threaded throughput.

## BL-015 - First batching implementation regressed throughput

**Observed:** Batch size 256 produced lower throughput than the earlier
single-order queue prototype on the 1M workload.

**Impact:** A structural optimization did not automatically improve the engine.

**Disposition:** Batch size is configurable, per-worker fill buffers remain in
place, and tuning evidence is recorded. The current default is 32, pending
further optimization of order and fill allocation.

The complete chronological history is maintained in `docs/work-log.md`.

## BL-016 - SPSC and direct matching improved throughput but did not approach 2.3x

**Observed:** The preallocated SPSC queue and direct fill callback improved the
best 1M result to about 729K orders per second.

**Impact:** The result is about 1.07x over the 677K reference, so the target
2.3x improvement remains well beyond the current evidence.

**Disposition:** Keep profiling before adding more concurrency complexity. The
next focus is worker utilization, routing distribution, and order-book data
structure costs.

## BL-017 - CLI and native measurements answer different questions

**Observed:** The CLI reference measured about 677K orders per second, while
the native typed reference measured about 1.37M on the same order stream.

**Impact:** Mixing these baselines would produce an invalid speedup claim.

**Disposition:** Results now label the measurement boundary explicitly. The
2.34x result is currently an engine-level matching result, not a full end-to-end
exchange process result.
