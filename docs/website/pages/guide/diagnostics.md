# Diagnostics

Every algorithm has certain requirements for the input, the action and the result.
The most important ones are described on the page of the respective algorithm, but there is no need to know them all by heart:
*gimo* names the one, which isn't met.

## Pipelines { #pipelines }

In the following example, the alternative is a string literal and thus not of the value-type:

```cpp
std::optional<std::string> const name{};
auto const result = gimo::apply(name, gimo::value_or("unknown"));
```

This is rejected with a message, which states the actual reason:

```text
error: static assertion failed: The value_or(_else) algorithm requires an alternative of exactly the observable's value-type.
```

It's usually followed or preceded by further notes of the compiler, so searching for `static assertion failed` is a good start.

These messages are available, when a pipeline is executed via `gimo::apply` or `operator>>=`.
If the pipeline is invoked directly (i.e. `pipeline(input)`) or by another function, the compiler just reports that there is no matching call,
as the pipeline is not invocable with unsuitable inputs.
In that case, there are two options:

- Temporarily execute the pipeline via `gimo::apply(input, pipeline)`.
- Hand over `gimo::apply(pipeline)` instead of the plain pipeline (e.g. to an algorithm of the standard library).
  The resulting function object also reports the reason.

## Checking in advance { #checking }

Generic code can determine, whether an input is suitable, without causing an error:

```cpp
--8<-- "examples/diagnostics.cpp:processable-by"
```

See `gimo::processable_by` for details.

## Custom types { #custom-types }

A specialization of `gimo::traits` may be verified on its own, before the type is used in any pipeline.
Just check the concept, which has the same name as the declared category:

```cpp
static_assert(gimo::optional_like<my::Maybe<int>>);
```

If the category's promise isn't kept, the message names the missing part:

```text
error: static assertion failed: An optional-like requires a from_value in the gimo::traits, which accepts the value and returns the optional-like.
```

All requirements are listed in [Custom Types](custom-types.md#categories).
