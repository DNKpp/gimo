# Differences to the Standard Library

Most algorithms have a counterpart in the standard library, but some have a different name:

| *gimo*          | [`std::optional`][std::optional]                       | [`std::expected`][std::expected]                                   |
|-----------------|--------------------------------------------------------|--------------------------------------------------------------------|
| `and_then`      | [`std::optional::and_then`][std::optional::and_then]   | [`std::expected::and_then`][std::expected::and_then]               |
| `and_map`       | [`std::optional::transform`][std::optional::transform] | [`std::expected::transform`][std::expected::transform]             |
| `or_else`       | [`std::optional::or_else`][std::optional::or_else]     | -                                                                  |
| `or_else_error` | -                                                      | [`std::expected::or_else`][std::expected::or_else]                 |
| `or_map_error`  | -                                                      | [`std::expected::transform_error`][std::expected::transform_error] |
| `value_or`      | [`std::optional::value_or`][std::optional::value_or]   | [`std::expected::value_or`][std::expected::value_or]               |

*gimo* is intentionally stricter in some regards, as silent conversions and references easily lead to surprising or even dangling results.
In others, it's more flexible, as its algorithms are not bound to a single type.

## The alternative is never converted { #conversions }

The standard library converts the alternative of [`std::optional::value_or`][std::optional::value_or] to the value-type, even if information gets lost:

```cpp
--8<-- "examples/std_differences.cpp:std-conversion"
```

With *gimo*, the alternative must be exactly of the value-type:

```cpp
--8<-- "examples/std_differences.cpp:gimo-conversion"
```

The same applies to `value_or_else`, whose action must return exactly the value-type.

If the value shall be converted, state the resulting type explicitly.
That's supported by `and_map_as` and `rewrap_as`, if they are used with a type instead of a template:

```cpp
--8<-- "examples/std_differences.cpp:explicit-conversion"
```

## The result owns its value { #ownership }

If the action of `and_map` returns a reference, the value is forwarded into the new observable:

```cpp
--8<-- "examples/std_differences.cpp:ownership"
```

Since C++26, [`std::optional::transform`][std::optional::transform] yields a [`std::optional<T&>`][std::optional] in that case, which just refers to the value.
Such an optional is dangling as soon as the referred object is gone, e.g. because the pipeline was executed with a temporary.

If the result shall refer to an existing value, use `and_then` and make that decision visible:

```cpp
--8<-- "examples/std_differences.cpp:reference"
```

!!! note

    *gimo* doesn't support view-types (e.g. [`std::optional<T&>`][std::optional]) yet.
    This rule may become a bit more permissive, as soon as it does.

## Observables can be mixed { #mixing }

The member functions of the standard library are bound to their own type:
the actions of [`std::optional::and_then`][std::optional::and_then] and [`std::optional::or_else`][std::optional::or_else] must return a [`std::optional`][std::optional].

`and_then` accepts any observable of the same kind (nullable or fallible) as the input,
and `or_else` any observable with the same value-type:

```cpp
--8<-- "examples/std_differences.cpp:or-else"
```

## Handling an error { #errors }

The action of [`std::expected::or_else`][std::expected::or_else] always receives the error.
*gimo* offers two algorithms instead, so that the same pipeline is usable for nullables and fallibles:

- `or_else` invokes its action without any arguments.
- `or_else_error` provides the error, but is only available for fallibles.

[std::expected]: https://en.cppreference.com/cpp/utility/expected
[std::expected::and_then]: https://en.cppreference.com/cpp/utility/expected/and_then
[std::expected::or_else]: https://en.cppreference.com/cpp/utility/expected/or_else
[std::expected::transform]: https://en.cppreference.com/cpp/utility/expected/transform
[std::expected::transform_error]: https://en.cppreference.com/cpp/utility/expected/transform_error
[std::expected::value_or]: https://en.cppreference.com/cpp/utility/expected/value_or
[std::optional]: https://en.cppreference.com/cpp/utility/optional
[std::optional::and_then]: https://en.cppreference.com/cpp/utility/optional/and_then
[std::optional::or_else]: https://en.cppreference.com/cpp/utility/optional/or_else
[std::optional::transform]: https://en.cppreference.com/cpp/utility/optional/transform
[std::optional::value_or]: https://en.cppreference.com/cpp/utility/optional/value_or
