# Design research notes

These notes capture outside technical references used to guide the concurrency
work. They are supporting evidence, not a reason to copy a design without
testing it here.

## Single-producer ring buffer

The LMAX Disruptor documentation describes a preallocated bounded ring buffer
and emphasizes the single-producer case because it avoids producer contention.
That maps well to this project because one ingress thread routes orders and each
worker has one queue consumer.

Reference: https://lmax-exchange.github.io/disruptor/files/Disruptor-1.0.pdf

Decision for TradeSim: use a simple SPSC ring buffer first. Do not introduce a
general MPMC lock-free queue while the topology is still one producer and one
consumer per worker.

## Allocation discipline

The C++ Core Guidelines recommend avoiding unnecessary heap allocation and
point out that allocation and deallocation can be inefficient in hot code.

Reference: https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines?lang=en

Decision for TradeSim: remove the temporary match vector from the threaded hot
path before attempting more advanced synchronization. Keep the reference API
for correctness tests while using a direct fill callback in the worker path.

## What the sources do not prove

Neither source proves that a ring buffer or direct callback will improve this
specific engine. The benchmark and fill-equivalence tests remain the authority.
The current measurements show improvement from about 695K to about 729K at 1M
orders under the tested 16 worker and 64 symbol setup, which is about 1.07x.
