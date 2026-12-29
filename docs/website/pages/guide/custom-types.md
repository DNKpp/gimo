# Custom Types

Any movable type can be used with *gimo*, by specializing `gimo::traits`.
The specialization declares the kind of the type via a category tag, which also states its value- and error-type.
For a typical optional-like type, that's already sufficient:

```cpp
--8<-- "examples/custom_nullable.cpp:custom-traits"
```

## Categories { #categories }

Every category promises certain properties, which are verified as soon as the type is used with *gimo*;
a broken promise is reported with a message, which names the missing part (see [Diagnostics](diagnostics.md#custom-types)).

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

The [examples](https://github.com/DNKpp/gimo/blob/main/examples/custom_nullable.cpp) contain the complete code,
and the [std::expected](https://github.com/DNKpp/gimo/blob/main/include/gimo_ext/std-expected.hpp) extension shows the
integration of an *expected-like* type.

## Rebinding

Some algorithms change the value- or error-type, but keep the kind of type: e.g., a `my::Maybe<int>` becomes a `my::Maybe<std::string>`.
To support them, the traits may additionally declare one or both of these member templates:

- `rebind_value<V>` yields the type with the value-type `V`. For a *fallible*, `V` may also be `void`.
- `rebind_error<E>` yields the type with the error-type `E`.

Everything else must remain unchanged (see `gimo::rebindable_value_to` and `gimo::rebindable_error_to`).

Rebinding is optional. Without it, these algorithms are just not available and the compiler names the reason.
The algorithms ending with `_as` don't require it, as they receive the resulting type explicitly.

## Intentionally Rejected Types

Some types are intentionally rejected:

- **Optional references** (aka "views", e.g. [`std::optional<T&>`][std::optional]), as they require a dedicated treatment, which is not available yet.
- **Proxies** (e.g. iterators of [`std::vector<bool>`][std::vector<bool>]), as they are neither the actual value nor independent of their source.
- **Pointers without a single accessible value**, i.e. pointers to `void` and smart pointers to arrays.

[std::optional]: https://en.cppreference.com/cpp/utility/optional
[std::vector<bool>]: https://en.cppreference.com/cpp/container/vector_bool
