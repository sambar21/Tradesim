# TradeSim work log

This is the chronological record of implementation problems, investigation,
solutions, and remaining limitations. It complements the decision log, which
captures durable design choices.

## 2026-09-13: repository setup

Problem: the repository folder was empty and the first clone attempt was blocked
by the sandbox network policy.

Solution: requested network access and cloned the repository into the workspace.

Result: repository available on the `main` branch at the initial commit.

## 2026-09-13: initial assessment

Problem: the desired resume bullets described a threaded exchange engine with
risk, P&L, and latency, but the repository was a small single-threaded CLI
simulator.

Solution: audited the source and separated the existing behavior from the
desired behavior. Created a staged scope, architecture, roadmap, and resume
draft.

Result: the project boundary now excludes networking, persistence, market data,
and unsupported exchange features.

## 2026-09-13: missing native toolchain

Problem: `g++`, `clang++`, `cl`, and `make` were unavailable. WSL was also
blocked by the managed environment.

Solution: installed LLVM/Clang through Windows Package Manager after approval.

Result: fresh native builds and valid benchmark runs became possible.

## 2026-09-13: C++11 build failure

Problem: Clang failed inside the installed MSVC standard library because the
legacy C++11 flag did not support the headers.

Solution: changed the project build target to C++17.

Result: compilation advanced into project source code.

## 2026-09-13: non-portable command parsing

Problem: `getopt.h` was unavailable on Windows, and the original option string
contained spaces.

Solution: replaced it with a small standard-library parser while preserving the
existing short and long options.

Result: the engine compiled on Windows without changing normal CLI behavior.

## 2026-09-13: benchmark temporary directory permissions

Problem: Python could create a default temporary directory but could not write
or clean files inside it in the managed environment.

Solution: preserved generated workloads beside benchmark JSON results in the
workspace.

Result: exact workload inputs are retained for replay and the harness no longer
depends on the restricted system temp location.

## 2026-09-13: baseline harness

Problem: no benchmark or test framework existed.

Solution: created a deterministic Python workload generator, JSON result schema,
warmups, repeated runs, environment metadata, and workload hashes.

Result: recorded valid 100K and 1M single-threaded baselines.

## 2026-09-13: native latency measurement

Problem: total process time could not provide p50, p99, or p999 per-order
latency.

Solution: added monotonic timing around `Market::process_order` and CSV output
when explicitly enabled.

Result: native latency samples and percentile reporting are available. Timing
recording remains separate from uninstrumented throughput runs because it adds
overhead.

## 2026-09-13: risk and P&L scope

Problem: the desired risk and P&L claims had no implementation.

Solution: added conservative full-order position checks, an aggregate executed
notional breaker, rejection reasons, cash and position tracking, marks, and a
fill-level P&L CSV ledger.

Result: risk and P&L tests pass. Resting-order risk reservation and fee-aware
P&L remain explicit follow-up items.

## 2026-09-13: 32 bit accounting risk

Problem: money, transfer, commission, and aggregate quantity counters used
32 bit integers and could overflow at larger scale.

Solution: widened accounting and aggregate state to 64 bit values and added
optional cash and position conservation invariants.

Result: 1M-order replay runs with verification enabled and the accounting tests
pass.

## 2026-09-13: cancellation parser regression

Problem: adding `timestamp CANCEL order_id` initially consumed the client name
twice for normal orders.

Solution: treated the second token as either `CANCEL` or the client name and
reran the complete replay suite.

Result: cancellation and all previous order parsing tests pass.

## 2026-09-13: first threaded equivalence issue

Problem: the first threaded comparison matched aggregate trade totals but did
not prove fill ordering. A tie-breaker reversed two fills from one incoming
order.

Solution: added fill CSV output to both engines and compared participant IDs,
prices, quantities, symbols, and sequence order.

Result: reference and threaded fill streams now match on the deterministic
fixture.

## 2026-09-13: first threaded performance result

Problem: the first worker pool did not produce the desired speedup.

Solution: measured one, two, and four worker configurations instead of assuming
parallelism would improve throughput.

Result: four workers reached about 695K orders per second at 1M orders versus
about 677K for the reference. The result is about 1.03x, not 2.3x.

## 2026-09-13: batching experiment

Problem: per-order queue synchronization and shared fill collection were likely
coordination bottlenecks.

Solution: added configurable batched dispatch and per-worker fill buffers.

Result: fill equivalence remained correct, but batch size 32 measured about
645K orders per second at 1M orders on the current machine. The optimization
was slower than the earlier prototype, so allocation and matching-path costs
need profiling before more architectural changes.

## Ongoing rule

Every future implementation change must add a work-log entry when it exposes a
new problem, resolves an existing problem, changes a measured result, or
changes the intended architecture.

## 2026-09-13: design research and SPSC queue

Research: the LMAX Disruptor material emphasizes preallocated bounded ring
buffers and the single-producer case. The C++ Core Guidelines emphasize
avoiding unnecessary allocation in hot code. The source links and limits are
recorded in `docs/design-research.md`.

Solution: replaced the mutex queue with a preallocated SPSC ring buffer and kept
the direct fill callback in the worker path.

Result: reference and threaded fill streams still match. The best measured 1M
result is about 729K orders per second, or about 1.07x the reference baseline.

## 2026-09-13: major rework plan

Problem: incremental queue and callback optimizations improved throughput but
left the system far below the 2.3x target.

Solution: defined a larger staged rework covering a frozen oracle, native
in-memory benchmark path, zero-allocation hot path, price-level order books,
owned risk and accounting state, worker utilization, and concurrent latency.

Result: the plan is recorded in `docs/major-rework-plan.md` with correctness
gates, performance gates, and explicit rules against changing the workload to
manufacture a speedup.

## 2026-09-13: native benchmark adapter

Problem: CLI timing included parsing, string conversion, process startup, and
console behavior, making it difficult to isolate engine overhead.

Solution: added a native benchmark that loads typed orders once, replays them
in memory, computes a canonical fill digest, and compares reference and
threaded modes on the same input.

Result: the native reference measured about 1.37M orders per second. The
eight-worker threaded engine measured about 3.21M, or about 2.34x, with matching
fill digests. This is a qualified matching-only result until threaded risk, P&L,
cancellation, and concurrent latency are integrated.
