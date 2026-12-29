```
   █████████  █████ ██████   ██████    ███████   
  ███▒▒▒▒▒███▒▒███ ▒▒██████ ██████   ███▒▒▒▒▒███ 
 ███     ▒▒▒  ▒███  ▒███▒█████▒███  ███     ▒▒███
▒███          ▒███  ▒███▒▒███ ▒███ ▒███      ▒███
▒███    █████ ▒███  ▒███ ▒▒▒  ▒███ ▒███      ▒███
▒▒███  ▒▒███  ▒███  ▒███      ▒███ ▒▒███     ███ 
 ▒▒█████████  █████ █████     █████ ▒▒▒███████▒  
  ▒▒▒▒▒▒▒▒▒  ▒▒▒▒▒ ▒▒▒▒▒     ▒▒▒▒▒    ▒▒▒▒▒▒▒   
```

<b>G</b>eneric <b>I</b>nterchangeable <b>M</b>onadic <b>O</b>perations

<p>
  <a href="https://app.codacy.com/gh/DNKpp/gimo/dashboard">
    <img src="https://app.codacy.com/project/badge/Grade/5951aba9d82f4fd1a18351275c50d0dc" alt="Codacy Grade">
  </a>
  &nbsp;&nbsp;
  <a href="https://app.codacy.com/gh/DNKpp/gimo/dashboard">
    <img src="https://app.codacy.com/project/badge/Coverage/5951aba9d82f4fd1a18351275c50d0dc" alt="Codacy Coverage">
  </a>
  &nbsp;&nbsp;
  <a href="https://codecov.io/gh/DNKpp/gimo">
    <img src="https://codecov.io/gh/DNKpp/gimo/graph/badge.svg" alt="Codecov">
  </a>
  &nbsp;&nbsp;
  <a href="https://coveralls.io/github/DNKpp/gimo">
    <img src="https://coveralls.io/repos/github/DNKpp/gimo/badge.svg" alt="Coveralls">
  </a>
</p>

---

## Table of Contents

- [Introduction](#introduction)
- [Algorithms](#algorithms)
  - [Executing Pipelines](#executing-pipelines)
  - [Differences to the Standard Library](#differences)
- [Motivation](#motivation)
- [Integration](#integration)
  - [Supported Types](#supported-types)
  - [Custom Types](#custom-types)
  - [Portability](#portability)
  - [CMake](#cmake)
  - [Single-Header](#single-header)

---

<a name="introduction"></a>
## Introduction

*gimo* is a small C++20 library that provides reusable monadic operations as free functions.
They work with all *observable* types, i.e. *nullables* like [`std::optional`][std::optional] and pointers, *fallibles* like
[`std::expected`][std::expected], or your own types, and can even mix them in a single pipeline.

In the following example, `find_user` returns a raw pointer, while `User::age` is a [`std::optional<int>`][std::optional]:

<!-- snippet: introduction.cpp [introduction] -->

```cpp
std::string describe_age(int const id)
{
    return find_user(id)
       >>= gimo::and_then(&User::age)
         | gimo::and_map([](int const age) { return std::to_string(age) + " years"; })
         | gimo::value_or_else([] { return std::string{"unknown"}; });
}
```

More examples can be found in the [examples](https://github.com/DNKpp/gimo/tree/main/examples) directory
and in the [documentation](https://dnkpp.github.io/gimo/).

<a name="algorithms"></a>

## Algorithms

The names follow a simple scheme: `and_*` algorithms run their action on a value, `or_*` algorithms on null.
Algorithms ending with `_error` additionally provide the error to the action and are only available for *fallible* types
(e.g. [`std::expected`][std::expected]).

| Algorithm                                                                         | Description                                               | `std` equivalent  |
|-----------------------------------------------------------------------------------|-----------------------------------------------------------|-------------------|
| **On value**                                                                      |                                                           |                   |
| [`and_then`](https://dnkpp.github.io/gimo/reference/gimo/and_then.html)           | continues with the observable returned by the action      | `and_then`        |
| [`and_map`](https://dnkpp.github.io/gimo/reference/gimo/and_map.html)             | replaces the value with the action's result               | `transform`       |
| [`and_map_as`](https://dnkpp.github.io/gimo/reference/index.html#algorithms)      | like `and_map`, but into an explicitly given observable   | -                 |
| [`and_tap`](https://dnkpp.github.io/gimo/reference/gimo/and_tap.html)             | observes the value and passes the input on                | -                 |
| [`and_forward`](https://dnkpp.github.io/gimo/reference/gimo/and_forward.html)     | hands the value to the action and ends the pipeline       | -                 |
| **On null (or error)**                                                            |                                                           |                   |
| [`or_else`](https://dnkpp.github.io/gimo/reference/gimo/or_else.html)             | recovers with the observable returned by the action       | `or_else`         |
| [`or_tap`](https://dnkpp.github.io/gimo/reference/gimo/or_tap.html)               | observes the null-state and passes the input on           | -                 |
| [`value_or`](https://dnkpp.github.io/gimo/reference/gimo/value_or.html)           | ends the pipeline with the value or the given alternative | `value_or`        |
| [`value_or_else`](https://dnkpp.github.io/gimo/reference/gimo/value_or_else.html) | like `value_or`, but creates the alternative on demand    | -                 |
| **On error**                                                                      |                                                           |                   |
| [`or_else_error`](https://dnkpp.github.io/gimo/reference/gimo/or_else_error.html) | like `or_else`, but the action receives the error         | `or_else`         |
| [`or_map_error`](https://dnkpp.github.io/gimo/reference/gimo/or_map_error.html)   | replaces the error with the action's result               | `transform_error` |
| [`or_map_error_as`](https://dnkpp.github.io/gimo/reference/index.html#algorithms) | like `or_map_error`, but into an explicit fallible        | -                 |
| [`or_tap_error`](https://dnkpp.github.io/gimo/reference/gimo/or_tap_error.html)   | observes the error and passes the input on                | -                 |
| [`drop_error_as`](https://dnkpp.github.io/gimo/reference/index.html#algorithms)   | drops the error, resulting in an explicit nullable        | -                 |
| [`drop_value`](https://dnkpp.github.io/gimo/reference/gimo/drop_value.html)       | drops the value, but still tells success from error       | -                 |
| [`drop_value_as`](https://dnkpp.github.io/gimo/reference/index.html#algorithms)   | like `drop_value`, but into an explicit fallible          | -                 |
| **On both**                                                                       |                                                           |                   |
| [`rewrap_as`](https://dnkpp.github.io/gimo/reference/index.html#algorithms)       | puts value or error into an explicitly given observable   | -                 |

If the value-type is `void` (e.g. [`std::expected<void, E>`][std::expected]), the `and_*` actions are invoked without any arguments.
`and_forward`, `value_or` and `value_or_else` are not available in that case, as there is no value to provide.

<a name="executing-pipelines"></a>

### Executing Pipelines

Algorithms are composed via `operator|`. The resulting pipeline can be stored, reused and executed in several ways:

| Expression                     | Description                                                                                                                        |
|--------------------------------|------------------------------------------------------------------------------------------------------------------------------------|
| `input >>= pipeline`           | executes the pipeline                                                                                                              |
| `gimo::apply(input, pipeline)` | same as above, as a regular function call                                                                                          |
| `gimo::apply(pipeline)`        | yields a function object, which executes the pipeline for each input (e.g. for [`std::ranges::transform`][std::ranges::transform]) |
| `pipeline(input)`              | executes the pipeline, but is just not invocable with unsuitable inputs                                                            |

The first three fail with a descriptive message, if the pipeline can not process the input.
The last one is meant for generic code, which has to check for that (e.g. via [`std::invocable`][std::invocable]).

Note that `operator>>=` does not assign anything to the input, despite its look.

<a name="differences"></a>

### Differences to the Standard Library

*gimo* is intentionally stricter than the standard library in some regards, as silent conversions and references easily
lead to dangling results. E.g., `value_or("text")` is not applicable on a [`std::optional<std::string>`][std::optional].
See the [documentation](https://dnkpp.github.io/gimo/reference/differences.html) for all differences.

<a name="motivation"></a>

## Motivation

Although C++23 introduces monadic operations for [`std::optional`][std::optional] and [`std::expected`][std::expected] as member functions, their usability is still quite limited:
every type has to implement them on its own, and different types can not be mixed within a single pipeline.
*gimo* provides them as generic algorithms instead, just like [`std::find`][std::find] works for all containers.
As a nice side effect, chained operations don't repeat unnecessary checks.

The [guide](https://dnkpp.github.io/gimo/guide/motivation.html) explains the idea in detail.

<a name="integration"></a>

## Integration

*gimo* is a header-only library, allowing users to easily access all features by simply including the `gimo.hpp` header.

<a name="supported-types"></a>

### Supported Types

The *gimo* core is a type-agnostic framework for free-standing monadic operations.
Support for specific types is available via an opt-in model through the `gimo_ext` directory.
These headers provide the necessary trait specializations to adapt existing types to the gimo pipeline.
For instance, to enable support for [`std::optional`][std::optional], simply include the corresponding adapter:

```cpp
#include <gimo_ext/std-optional.hpp>
```

Extensions are available for many common types, for example:

- **Standard library:** [`std::optional`][std::optional], [`std::expected`][std::expected], smart pointers, [`std::error_code`][std::error_code]
- **Boost:** `boost::optional`, `boost::system::result`, Boost.Outcome
- **Other libraries:** `tl::optional`/`tl::expected`, optional-lite/expected-lite
- **Beyond the obvious:** raw pointers and iterators comparable with [`std::default_sentinel`][std::default_sentinel]

See the [integrations](https://dnkpp.github.io/gimo/integration/index.html) for the complete list.

<a name="custom-types"></a>

### Custom Types

Any movable type can be used with *gimo*, by specializing `gimo::traits`.
The [guide](https://dnkpp.github.io/gimo/guide/custom-types.html) explains, how that's done.

<a name="portability"></a>

### Portability

The *gimo* framework is architected for broad compatibility with any C++20-conforming compiler,
maintaining strict independence from underlying hardware architectures or operating systems.
The library has been verified across various environments, including Windows, macOS,
and major Linux distributions (Ubuntu, Debian) on both `x86_64` and `x86_32` platforms.

#### Minimum Toolchain Requirements

The library is verified to work with the following compiler versions.
While older versions supporting C++20 may work, these represent the minimums confirmed by the current test suite:

- **GCC:** 10.2+
- **Clang:** 16+
- **MSVC:** v143+ (Visual Studio 2022)

<a name="cmake"></a>

### CMake

The integration into a CMake project is straight-forward.

```cmake
target_link_libraries(<your_target_name> PUBLIC gimo::gimo)
```

Users can either select a commit in the **main** branch or a version tag and utilize the CMake ``FetchContent`` module:

```cmake
include(FetchContent)

FetchContent_Declare(gimo
    GIT_REPOSITORY https://github.com/DNKpp/gimo
    GIT_TAG v0.5.0 # or <commit_hash>
)

FetchContent_MakeAvailable(gimo)
# do not forget linking via target_link_libraries as shown above
```

As an alternative, I recommend using [CPM](https://github.com/cpm-cmake/CPM.cmake),
which is a convenient wrapper based on the ``FetchContent`` feature:

```cmake
include(CPM.cmake) # or include(get_cpm.cmake)

CPMAddPackage("gh:DNKpp/gimo@0.5.0") # or gh:DNKpp/gimo#<commit_hash>
# do not forget linking via target_link_libraries as shown above
```

<a name="single-header"></a>

### Single-Header

For convenience, an amalgamated version is available
via [gimo-amalgamate.hpp](https://github.com/DNKpp/gimo/blob/amalgamate/gimo-amalgamate.hpp).
This file tracks the current state of the main branch as a single, self-contained header.
Please note that extensions found in `gimo_ext` are excluded from this file and must be included separately.

[std::default_sentinel]: https://en.cppreference.com/cpp/iterator/default_sentinel
[std::error_code]: https://en.cppreference.com/cpp/error/error_code
[std::expected]: https://en.cppreference.com/cpp/utility/expected
[std::find]: https://en.cppreference.com/cpp/algorithm/find
[std::invocable]: https://en.cppreference.com/cpp/concepts/invocable
[std::optional]: https://en.cppreference.com/cpp/utility/optional
[std::ranges::transform]: https://en.cppreference.com/cpp/algorithm/ranges/transform
