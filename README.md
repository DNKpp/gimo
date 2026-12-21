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

---

## Table of Contents

- [Introduction](#introduction)
- [Algorithms](#algorithms)
  - [Executing Pipelines](#executing-pipelines)
  - [Differences to the Standard Library](#differences)
- [Motivation](#motivation)
  - [Genericity](#genericity)
  - [Interchangeability](#interchangeability)
  - [Zero Cost Abstraction](#zero-cost-abstraction)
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
They work with all *observable* types, i.e. *nullables* like `std::optional` and pointers, *fallibles* like
`std::expected`, or your own types, and can even mix them in a single pipeline.

In the following example, `find_user` returns a raw pointer, while `User::age` is a `std::optional<int>`:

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
(e.g. `std::expected`).

| Algorithm              | Description                                               | `std` equivalent  |
|------------------------|-----------------------------------------------------------|-------------------|
| **On value**           |                                                           |                   |
| `and_then`             | continues with the observable returned by the action      | `and_then`        |
| `and_map`              | replaces the value with the action's result               | `transform`       |
| `and_tap`              | observes the value and passes the input on                | -                 |
| `and_forward`          | hands the value to the action and ends the pipeline       | -                 |
| **On null (or error)** |                                                           |                   |
| `or_else`              | recovers with the observable returned by the action       | `or_else`         |
| `or_tap`               | observes the null-state and passes the input on           | -                 |
| `value_or`             | ends the pipeline with the value or the given alternative | `value_or`        |
| `value_or_else`        | like `value_or`, but creates the alternative on demand    | -                 |
| **On error**           |                                                           |                   |
| `or_else_error`        | like `or_else`, but the action receives the error         | `or_else`         |
| `or_map_error`         | replaces the error with the action's result               | `transform_error` |
| `or_tap_error`         | observes the error and passes the input on                | -                 |

If the value-type is `void` (e.g. `std::expected<void, E>`), the `and_*` actions are invoked without any arguments.
`and_forward`, `value_or` and `value_or_else` are not available in that case, as there is no value to provide.

<a name="executing-pipelines"></a>

### Executing Pipelines

Algorithms are composed via `operator|`. The resulting pipeline can be stored, reused and executed in several ways:

| Expression                     | Description                                                                                              |
|--------------------------------|----------------------------------------------------------------------------------------------------------|
| `input >>= pipeline`           | executes the pipeline                                                                                    |
| `gimo::apply(input, pipeline)` | same as above, as a regular function call                                                                |
| `gimo::apply(pipeline)`        | yields a function object, which executes the pipeline for each input (e.g. for `std::ranges::transform`) |
| `pipeline(input)`              | executes the pipeline, but is just not invocable with unsuitable inputs                                  |

The first three fail with a descriptive message, if the pipeline can not process the input.
The last one is meant for generic code, which has to check for that (e.g. via `std::invocable`).

Note that `operator>>=` does not assign anything to the input, despite its look.

<a name="differences"></a>

### Differences to the Standard Library

*gimo* is intentionally stricter than the standard library in some regards, as silent conversions and references easily
lead to dangling results:

- **Values and errors are never converted.**
  E.g., `value_or("text")` is not applicable on a `std::optional<std::string>`; use `value_or(std::string{"text"})`,
  or `value_or_else`, if the alternative should only be created when it's needed.
- **`and_map` always yields an owning observable.** If the action returns a reference, the value is forwarded into a new
  object, while `std::optional::transform` may yield a `std::optional<T&>` since C++26.
- **`and_map` is not available for pointers**, as storing the result would require a hidden allocation.
  Use `and_then` and return the desired observable (e.g. a `std::optional`).

<a name="motivation"></a>

## Motivation

Although C++23 introduces monadic operations for std::optional (and std::expected) as member functions,
their real-world usability is still quite limited.

In the following sections, I’ll explain the general idea behind *gimo*.

<a name="genericity"></a>
### Genericity

The C++ standard library is well known for its generic algorithms,
which decouple concrete container implementations from the operations performed on them.
For example, there is no `std::vector::find`,
because `std::find` (and, since C++20, `std::ranges::find`) already solves the problem generically.

There is no need to reimplement the same algorithm for each container
if the actual goal is simply to perform a linear search.
Doing so would only result in more code, without any real benefit.

This is exactly what I’d like to have for monadic operations.
Therefore, *gimo* provides its [algorithms](#algorithms) for all *observable* types out of the box.

Providing these operations as free functions also enables customization.
Users can add their own algorithms where needed, without being constrained by member functions.

<a name="interchangeability"></a>
### Interchangeability

C++ has a long history, and many codebases already use their own optional- or expected-like types.
Each of these typically has to implement monadic operations on its own.
Even when such operations exist, it is currently impossible to mix different vocabulary types within a single pipeline.

*gimo* makes it possible to build pipelines that involve different closure types.
Consider a case where we want to use both [std::optional](https://en.cppreference.com/w/cpp/utility/optional.html) and
[nonstd-lite/optional-lite](https://github.com/nonstd-lite/optional-lite) in the same pipeline.
With the integrations for both types included, the following just works:

<!-- snippet: interchangeability.cpp [interchangeability] -->
```cpp
std::optional<std::string> const result = std::optional{1337}
    >>= gimo::and_then([](int const v) { return nonstd::optional<std::string>{std::to_string(v)}; })
      | gimo::or_else([] { return std::optional<std::string>{"fallback"}; });
```

Note that *optional-lite* is just an alias for `std::optional` since C++17, unless its own implementation is selected via
`optional_CONFIG_SELECT_OPTIONAL`, as done in the [complete example](https://github.com/DNKpp/gimo/blob/main/examples/interchangeability.cpp).


<a name="zero-cost-abstraction"></a>
### Zero Cost Abstraction

This section describes more of a nice side effect,
but it’s something I like to point out in discussions,
because it supports the idea that monadic operations should be free functions.

Consider the following snippet, where several transform operations are composed in a single pipeline:
<!-- snippet: zero_cost_abstraction.cpp [std transform chain] -->
```cpp
std::optional<std::string> const result = std::optional{1337}
    .transform([](int const v) { return static_cast<float>(v); })
    .transform([](float const v) { return std::to_string(v); });
```

The final result is not particularly surprising.
However, if we look a bit closer at what happens under the hood, some inefficiencies become apparent.

We start with a non-empty `std::optional` and call transform.
This operation checks whether the optional contains a value and then applies the function.
The second transform has to perform the same emptiness check again,
even though the first transform can never change that invariant.
Each operation is fully isolated, and no information is propagated between them.

Now let’s look at the same example using gimo:
<!-- snippet: zero_cost_abstraction.cpp [gimo map chain] -->
```cpp
std::optional<std::string> const result = std::optional{1337}
    >>= gimo::and_map([](int const v) { return static_cast<float>(v); })
      | gimo::and_map([](float const v) { return std::to_string(v); });
```

Here, the first `and_map` still needs to evaluate emptiness.
However, once that information is known, it can be forwarded to the next operation.

In fact, this closely resembles the following rewritten code,
which users may have in mind when constructing the pipeline.

```cpp
std::optional opt{1337};
if (opt)
{
    auto const f = static_cast<float>(*opt);
    return std::to_string(f);
}

return std::nullopt;
```

Note that these optimizations depend on the specific algorithm, as each has different semantic properties.
For instance, `or_else` preserves the state when its input holds a value,
allowing this information to be propagated.
Since the fallback action is not guaranteed to produce a result with a value,
the next operation must still perform its own check.

<a name="integration"></a>

## Integration

*gimo* is a header-only library, allowing users to easily access all features by simply including the `gimo.hpp` header.

<a name="supported-types"></a>

### Supported Types

The *gimo* core is a type-agnostic framework for free-standing monadic operations.
Support for specific types is available via an opt-in model through the `gimo_ext` directory.
These headers provide the necessary trait specializations to adapt existing types to the gimo pipeline.
For instance, to enable support for `std::optional`, simply include the corresponding adapter:

```cpp
#include <gimo_ext/std-optional.hpp>
```

Currently, the following extensions are provided:

- [std::optional](https://github.com/DNKpp/gimo/blob/main/include/gimo_ext/std-optional.hpp)
- [std::expected](https://github.com/DNKpp/gimo/blob/main/include/gimo_ext/std-expected.hpp)
- [raw-pointers](https://github.com/DNKpp/gimo/blob/main/include/gimo_ext/raw-pointer.hpp)
- [std::unique_ptr](https://github.com/DNKpp/gimo/blob/main/include/gimo_ext/std-unique-ptr.hpp)
- [std::shared_ptr](https://github.com/DNKpp/gimo/blob/main/include/gimo_ext/std-shared-ptr.hpp)
- [std::error_code](https://github.com/DNKpp/gimo/blob/main/include/gimo_ext/std-error-code.hpp)
- [std::errc](https://github.com/DNKpp/gimo/blob/main/include/gimo_ext/std-errc.hpp)
- [std::exception_ptr](https://github.com/DNKpp/gimo/blob/main/include/gimo_ext/std-exception-ptr.hpp)
- [Iterators comparable with `std::default_sentinel`](https://github.com/DNKpp/gimo/blob/main/include/gimo_ext/std-default-sentinel.hpp) (e.g. `std::counted_iterator`, `std::istream_iterator` and, depending on the standard-library version, `std::regex_iterator`)
- [nonstd::optional](https://github.com/DNKpp/gimo/blob/main/include/gimo_ext/optional-lite.hpp) ([optional-lite](https://github.com/nonstd-lite/optional-lite))
- [nonstd::expected](https://github.com/DNKpp/gimo/blob/main/include/gimo_ext/expected-lite.hpp) ([expected-lite](https://github.com/nonstd-lite/expected-lite))
- [tl::optional](https://github.com/DNKpp/gimo/blob/main/include/gimo_ext/tl-optional.hpp) ([TartanLlama/optional](https://github.com/TartanLlama/optional))
- [tl::expected](https://github.com/DNKpp/gimo/blob/main/include/gimo_ext/tl-expected.hpp) ([TartanLlama/expected](https://github.com/TartanLlama/expected))
- [boost::optional](https://github.com/DNKpp/gimo/blob/main/include/gimo_ext/boost-optional.hpp)
- [boost::outcome_v2::result](https://github.com/DNKpp/gimo/blob/main/include/gimo_ext/boost-outcome-result.hpp)
- [boost::system::result](https://github.com/DNKpp/gimo/blob/main/include/gimo_ext/boost-system-result.hpp)

The following types are intentionally rejected:

- `std::optional<T&>` (C++26), `tl::optional<T&>`, `boost::optional<T&>` and `boost::system::result<T&, E>`, as views require a dedicated
  treatment, which is not available yet.
- Raw- and smart-pointers to `void`, as their value is not accessible.
- Smart-pointers to arrays.
- Iterators yielding proxies (e.g. `std::counted_iterator<std::vector<bool>::iterator>`).

<a name="custom-types"></a>

### Custom Types

Any movable type can be used with *gimo*, by specializing `gimo::traits`.
The specialization declares the kind of the type via a category tag, which also states its value- and error-type.
For a typical optional-like type, that's already sufficient:

<!-- snippet: custom_nullable.cpp [custom traits] -->
```cpp
template <typename T>
struct gimo::traits<my::Maybe<T>>
{
    // Declares the kind of the type and its value-type.
    // The tag must be fully qualified, as the member is named `category`, too.
    using category = gimo::category::optional_like<T>;

    static constexpr my::Nothing null{};

    template <typename V>
    using rebind_value = my::Maybe<V>;

    static constexpr my::Maybe<T> from_value(T value)
    {
        return my::Maybe<T>{std::move(value)};
    }
};
```

Every category promises certain properties, which are verified as soon as the type is used with *gimo*;
a broken promise is reported with a message, which names the missing part.

| Category              | Describes                                                     | Requires                                                                                                     |
|-----------------------|---------------------------------------------------------------|--------------------------------------------------------------------------------------------------------------|
| `nullable<V>`         | a type, which either has a value or is *null* (e.g. pointers) | `null`, a readable value                                                                                     |
| `optional_like<V>`    | a *nullable*, which owns its value                            | additionally, the value is readable in every value-category, `from_value(value)`                             |
| `fallible<V, E>`      | a type, which either has a value or an error                  | `has_value`, a readable error, a readable value (if `V` is `void`: a value, which is **not** readable)       |
| `expected_like<V, E>` | a *fallible*, which owns its (non-`void`) value and its error | additionally, value and error are readable in every value-category, `from_value(value)`, `from_error(error)` |
| `status_like<E>`      | a *fallible* without a value, which owns its error            | additionally, the error is readable in every value-category, `from_value()`, `from_error(error)`             |

`null` must be equality-comparable with, constructible from and assignable to the type (see `gimo::null_for`).
Values and errors must be readable as exactly the declared types, as they are never implicitly converted.
They, and the state of a *fallible*, are looked up in the following order:

| Hook        | Lookup order                                                         |
|-------------|----------------------------------------------------------------------|
| value       | `traits::value(obj)`, member `operator*`, ADL `value(obj)`           |
| error       | `traits::error(obj)`, member `error()`, ADL `error(obj)`             |
| `has_value` | `traits::has_value(obj)`, member `has_value()`, ADL `has_value(obj)` |

`null`, `from_value` and `from_error` are only looked up in the traits.
The traits may additionally declare the following members, which just enable more algorithms:

| Member            | Required for   |
|-------------------|----------------|
| `rebind_value<V>` | `and_map`      |
| `rebind_error<E>` | `or_map_error` |

The rebound type must be the same kind of type, just with the new value- or error-type (e.g. `my::Maybe<V>`).

The [examples](https://github.com/DNKpp/gimo/blob/main/examples/custom_nullable.cpp) contain the complete code,
and the [std::expected](https://github.com/DNKpp/gimo/blob/main/include/gimo_ext/std-expected.hpp) extension shows the
integration of an *expected-like* type.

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


