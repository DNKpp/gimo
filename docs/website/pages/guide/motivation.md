# Motivation

Although C++23 introduces monadic operations for std::optional (and std::expected) as member functions,
their real-world usability is still quite limited.

In the following sections, I’ll explain the general idea behind *gimo*.

## Genericity

The C++ standard library is well known for its generic algorithms,
which decouple concrete container implementations from the operations performed on them.
For example, there is no `std::vector::find`,
because [`std::find`][std::find] (and, since C++20, [`std::ranges::find`][std::ranges::find]) already solves the problem generically.

There is no need to reimplement the same algorithm for each container
if the actual goal is simply to perform a linear search.
Doing so would only result in more code, without any real benefit.

This is exactly what I’d like to have for monadic operations.
Therefore, *gimo* provides its [algorithms](../reference/index.md#algorithms) for all *observable* types out of the box.

Providing these operations as free functions also enables customization.
Users can add their own algorithms where needed, without being constrained by member functions.

## Interchangeability

C++ has a long history, and many codebases already use their own optional- or expected-like types.
Each of these typically has to implement monadic operations on its own.
Even when such operations exist, it is currently impossible to mix different vocabulary types within a single pipeline.

*gimo* makes it possible to build pipelines that involve different closure types.
Consider a case where we want to use both [`std::optional`][std::optional] and
[nonstd-lite/optional-lite](https://github.com/nonstd-lite/optional-lite) in the same pipeline.
With the integrations for both types included, the following just works:

```cpp
--8<-- "examples/interchangeability.cpp:interchangeability"
```

Note that *optional-lite* is just an alias for [`std::optional`][std::optional] since C++17, unless its own implementation is selected via
`optional_CONFIG_SELECT_OPTIONAL`, as done in the [complete example](https://github.com/DNKpp/gimo/blob/main/examples/interchangeability.cpp).

## Zero Cost Abstraction

This section describes more of a nice side effect,
but it’s something I like to point out in discussions,
because it supports the idea that monadic operations should be free functions.

Consider the following snippet, where several transform operations are composed in a single pipeline:
```cpp
--8<-- "examples/zero_cost_abstraction.cpp:std-transform-chain"
```

The final result is not particularly surprising.
However, if we look a bit closer at what happens under the hood, some inefficiencies become apparent.

We start with a non-empty [`std::optional`][std::optional] and call transform.
This operation checks whether the optional contains a value and then applies the function.
The second transform has to perform the same emptiness check again,
even though the first transform can never change that invariant.
Each operation is fully isolated, and no information is propagated between them.

Written by hand, the equivalent branching structure looks like this:

```cpp
--8<-- "examples/zero_cost_abstraction.cpp:std-equivalent"
```

Every further operation adds another intermediate optional and another branch.

Now let’s look at the same example using gimo:
```cpp
--8<-- "examples/zero_cost_abstraction.cpp:gimo-map-chain"
```

Here, the first `and_map` still needs to evaluate emptiness.
However, once that information is known, it can be forwarded to the next operation.

In fact, this closely resembles the following rewritten code,
which users may have in mind when constructing the pipeline.

```cpp
--8<-- "examples/zero_cost_abstraction.cpp:gimo-equivalent"
```

How well this works out in practice depends on the compiler; see [Benchmarks](benchmarks.md) for an overview.

Note that these optimizations depend on the specific algorithm, as each has different semantic properties.
For instance, `or_else` preserves the state when its input holds a value,
allowing this information to be propagated.
Since the fallback action is not guaranteed to produce a result with a value,
the next operation must still perform its own check.

[std::find]: https://en.cppreference.com/cpp/algorithm/find
[std::optional]: https://en.cppreference.com/cpp/utility/optional
[std::ranges::find]: https://en.cppreference.com/cpp/algorithm/ranges/find
