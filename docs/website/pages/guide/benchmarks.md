# Benchmarks

In many cases, *gimo* knows the state of an observable after a step and can thus skip the check of the next one
(see [Zero Cost Abstraction](motivation.md#zero-cost-abstraction)).
How much of this is still visible in the generated code, is up to the compiler.
This page gives an overview of what to expect.

It intentionally describes just trends instead of exact numbers, as these differ between machines, compilers and even small changes of the code.
The actual results are [available for each run](#results).

## What is measured {#scenarios}

Each scenario is implemented in several ways, which all yield the same result:

- **handwritten**: plain branches without any monadic operation; this is the baseline.
- **std**: the member functions of [`std::optional`][std::optional].
- **gimo**: the equivalent pipeline, which is either composed on each invocation or once as a `constexpr` variable.

The scenarios consist of chains of `and_map`, `and_then` and `or_else`, and a mixture of them.
They process `int` and `std::string` values, whereby all, half or none of the inputs contain a value.

These are micro-benchmarks: most operations take just a few nanoseconds or even less.
As soon as the actions do some actual work, the differences are usually negligible.

## Trends {#trends}

| Compiler | *gimo* compared to `std::optional` |
|----------|------------------------------------|
| Clang | On par or faster in almost all scenarios. The fewer inputs contain a value, the bigger the advantage usually is. |
| clang-cl | Mostly on par. |
| GCC 16 | On par or faster in most scenarios. |
| GCC 12 - 15 | Slower for small types like `std::optional<int>`; see [below](#gcc). Mostly on par or faster for `std::string`. |
| MSVC | On par or faster for `int`. Some of the `std::string` scenarios are slower, mainly `and_then` with empty inputs. |

Whether a pipeline is composed on each invocation or stored as a `constexpr` variable makes no notable difference.
So, there is no need to extract pipelines just for performance reasons.

### GCC prior to version 16 {#gcc}

These versions have difficulties with small, trivially copyable types like `std::optional<int>`:
when a pipeline is inlined, redundant copies of the result may remain, which costs a few nanoseconds per execution.
GCC 14 is affected the most, as this also applies to pipelines, which mix several algorithms.

This is only relevant, if the resulting optional is stored or returned as a whole, and most likely just noticeable in very hot loops.
The result is of course correct in any case.

## Accessing the results {#results}

The benchmarks are executed for each pull request and each push to the main branch, with several versions of GCC, Clang and MSVC:

1. Open the [benchmarks workflow](https://github.com/DNKpp/gimo/actions/workflows/benchmarks.yml) on GitHub.
2. Select one of the runs.
3. The summary page of that run contains the results of all compilers, one section per job.

The column `relative` compares each implementation with the handwritten one: `100%` is equally fast, and higher values are faster.

!!! note
    The benchmarks run on shared machines. Thus, only compare the results within the same table, but not across several jobs or runs.

## Running them locally {#local}

The benchmarks require a compiler and standard library, which support the monadic operations of `std::optional` (C++23).

```bash
cmake -S . -B build -D CMAKE_BUILD_TYPE=Release -D GIMO_BUILD_BENCHMARKS=ON
cmake --build build --target gimo-benchmarks --config Release
```

[std::optional]: https://en.cppreference.com/cpp/utility/optional
