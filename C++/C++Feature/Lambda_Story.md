- [C++ Lambda Evolution with Full Examples (C++03 to C++20)](#c-lambda-evolution-with-full-examples-c03-to-c20)
  - [1. C++03: Before Lambdas](#1-c03-before-lambdas)
    - [Example: Functor](#example-functor)
    - [Why was this inconvenient?](#why-was-this-inconvenient)
  - [2. C++11: Basic Lambda Expressions](#2-c11-basic-lambda-expressions)
    - [Basic syntax](#basic-syntax)
  - [3. What Is a Lambda Internally?](#3-what-is-a-lambda-internally)
  - [4. Lambda Capture](#4-lambda-capture)
  - [5. Capture by Value](#5-capture-by-value)
  - [6. Capture by Reference](#6-capture-by-reference)
    - [Lifetime danger](#lifetime-danger)
  - [7. Default Capture](#7-default-capture)
    - [`[=]`: Capture used local variables by value](#-capture-used-local-variables-by-value)
    - [`[&]`: Capture used local variables by reference](#-capture-used-local-variables-by-reference)
    - [Mixing capture modes](#mixing-capture-modes)
  - [8. `mutable` Lambdas](#8-mutable-lambdas)
    - [Stateful lambda](#stateful-lambda)
  - [9. Capturing Class Members and `this`](#9-capturing-class-members-and-this)
    - [Lifetime problem](#lifetime-problem)
    - [Important `[=]` and `this` detail](#important--and-this-detail)
  - [10. C++14: Init Capture](#10-c14-init-capture)
    - [Fixing class-member lifetime](#fixing-class-member-lifetime)
  - [11. C++14: Move Capture](#11-c14-move-capture)
  - [12. C++14: Generic Lambdas](#12-c14-generic-lambdas)
    - [Perfect forwarding with a generic lambda](#perfect-forwarding-with-a-generic-lambda)
  - [13. C++17: `constexpr` Lambdas](#13-c17-constexpr-lambdas)
  - [14. C++17: Capture `*this`](#14-c17-capture-this)
    - [`[this]` versus `[*this]`](#this-versus-this)
    - [Limitation](#limitation)
  - [15. C++20: Explicit Template Parameter Lists](#15-c20-explicit-template-parameter-lists)
    - [Why does this matter?](#why-does-this-matter)
  - [16. C++20: Lambdas with Concepts](#16-c20-lambdas-with-concepts)
  - [17. Critical Lambda Lifetime Rule](#17-critical-lambda-lifetime-rule)
  - [18. Embedded-System Example](#18-embedded-system-example)
  - [19. Lambda vs Functor](#19-lambda-vs-functor)
  - [20. Complete Lambda Evolution](#20-complete-lambda-evolution)
  - [21. Complete Mental Model](#21-complete-mental-model)
  - [22. Interview Questions and Answers](#22-interview-questions-and-answers)
    - [Q1. Is a lambda a function?](#q1-is-a-lambda-a-function)
    - [Q2. Where are captured variables stored?](#q2-where-are-captured-variables-stored)
    - [Q3. What is the difference between `[x]` and `[&x]`?](#q3-what-is-the-difference-between-x-and-x)
    - [Q4. Why is `mutable` needed?](#q4-why-is-mutable-needed)
    - [Q5. What is dangerous about `[this]`?](#q5-what-is-dangerous-about-this)
    - [Q6. What is the difference between `[this]` and `[*this]`?](#q6-what-is-the-difference-between-this-and-this)
    - [Q7. Why was init capture introduced?](#q7-why-was-init-capture-introduced)
    - [Q8. What is a generic lambda?](#q8-what-is-a-generic-lambda)
    - [Q9. How is a C++20 template lambda different?](#q9-how-is-a-c20-template-lambda-different)
    - [Q10. Can a lambda be converted to a function pointer?](#q10-can-a-lambda-be-converted-to-a-function-pointer)
    - [Q11. What is the type of a lambda?](#q11-what-is-the-type-of-a-lambda)
  - [Final Interview-Level Concept](#final-interview-level-concept)

# C++ Lambda Evolution with Full Examples (C++03 to C++20)

## 1. C++03: Before Lambdas

Before C++11, STL algorithms commonly used function pointers or **function objects (functors)**.

### Example: Functor

```cpp
#include <iostream>
#include <vector>
#include <algorithm>

struct PrintFunctor
{
    void operator()(int x) const
    {
        std::cout << x << '\n';
    }
};

int main()
{
    std::vector<int> numbers;
    numbers.push_back(10);
    numbers.push_back(20);
    numbers.push_back(30);

    std::for_each(numbers.begin(), numbers.end(), PrintFunctor());
}
```

Output:

```text
10
20
30
```

### Why was this inconvenient?

For a small operation such as printing one integer, we had to define an entire type:

```cpp
struct PrintFunctor
{
    void operator()(int x) const
    {
        std::cout << x << '\n';
    }
};
```

This requires:

- A separate class or structure declaration
- An explicit `operator()`
- Callable logic separated from where it is used
- Unnecessary boilerplate for very small operations

This was one motivation for introducing lambdas.

---

## 2. C++11: Basic Lambda Expressions

C++11 introduced lambda expressions, allowing a callable to be written directly where it is used.

```cpp
#include <iostream>
#include <vector>
#include <algorithm>

int main()
{
    std::vector<int> numbers = {10, 20, 30};

    std::for_each(
        numbers.begin(),
        numbers.end(),
        [](int x)
        {
            std::cout << x << '\n';
        }
    );
}
```

Output:

```text
10
20
30
```

### Basic syntax

```cpp
[capture-list](parameters) -> return_type
{
    // body
};
```

Example:

```cpp
auto add = [](int a, int b) -> int
{
    return a + b;
};

std::cout << add(10, 20); // 30
```

The return type can usually be inferred:

```cpp
auto add = [](int a, int b)
{
    return a + b;
};
```

---

## 3. What Is a Lambda Internally?

A lambda expression creates an object of a **unique, unnamed closure type** generated by the compiler.

```cpp
auto print = [](int x)
{
    std::cout << x;
};
```

This can be understood approximately as:

```cpp
class CompilerGeneratedClosure
{
public:
    void operator()(int x) const
    {
        std::cout << x;
    }
};
```

Calling:

```cpp
print(10);
```

conceptually invokes:

```cpp
print.operator()(10);
```

> **Interview point:** A lambda is like a small object created automatically by the compiler. This object contains the lambda code and any variables it capturesect of a unique compiler-generated **closure type**.

---

## 4. Lambda Capture

A lambda can capture variables from its enclosing scope.

The following code does not compile because `multiplier` is not captured:

```cpp
#include <iostream>

int main()
{
    int multiplier = 10;

    auto multiply = [](int x)
    {
        return x * multiplier; // Error: multiplier is not captured
    };

    std::cout << multiply(5);
}
```

---

## 5. Capture by Value

Use `[variable]` to capture a variable by value.

```cpp
#include <iostream>

int main()
{
    int multiplier = 10;

    auto multiply = [multiplier](int x)
    {
        return x * multiplier;
    };

    std::cout << multiply(5);
}
```

Output:

```text
50
```

Conceptually, the closure object stores its own value:

```text
Closure object
+-------------------+
| multiplier = 10   |
+-------------------+
```

A useful mental model is:

```cpp
class Closure
{
    int multiplier;

public:
    // Constructor and operator() generated conceptually
};
```

The exact implementation is compiler-defined, but this mental model is useful.

---

## 6. Capture by Reference

Use `[&variable]` to capture a variable by reference.

```cpp
#include <iostream>

int main()
{
    int count = 0;

    auto increment = [&count]()
    {
        ++count;
    };

    increment();
    increment();

    std::cout << count;
}
```

Output:

```text
2
```

The lambda modifies the original variable.

### Lifetime danger

Reference capture becomes dangerous if the closure outlives the captured variable:

```cpp
auto createLambda()
{
    int x = 10;

    return [&x]()
    {
        return x;
    };
}
```

After `createLambda()` returns, `x` no longer exists. Calling the returned lambda accesses a dangling reference and causes **undefined behavior**.

---

## 7. Default Capture

### `[=]`: Capture used local variables by value

```cpp
#include <iostream>

int main()
{
    int a = 10;
    int b = 20;

    auto sum = [=]()
    {
        return a + b;
    };

    std::cout << sum();
}
```

Output:

```text
30
```

`[=]` does not necessarily mean that every local variable is physically copied. Only variables that are actually used and require capture become captures.

### `[&]`: Capture used local variables by reference

```cpp
#include <iostream>

int main()
{
    int value = 10;

    auto change = [&]()
    {
        value = 100;
    };

    change();
    std::cout << value;
}
```

Output:

```text
100
```

### Mixing capture modes

```cpp
int a = 10;
int b = 20;
int c = 0;

auto calculate = [=, &c]()
{
    c = a + b;
};
```

Here `a` and `b` are captured by value, while `c` is captured by reference.

Similarly:

```cpp
[&, a]
```

means default reference capture, but `a` is explicitly captured by value.

---

## 8. `mutable` Lambdas

By-value captures normally cannot be modified because a lambda's generated `operator()` is `const` by default.

```cpp
int x = 10;

auto change = [x]()
{
    ++x; // Error
};
```

Conceptually, the generated call operator is:

```cpp
void operator()() const;
```

Use `mutable` to modify the lambda's internal copy:

```cpp
#include <iostream>

int main()
{
    int x = 10;

    auto change = [x]() mutable
    {
        ++x;
        std::cout << "Lambda x = " << x << '\n';
    };

    change();
    std::cout << "Original x = " << x << '\n';
}
```

Output:

```text
Lambda x = 11
Original x = 10
```

The closure's internal copy changed; the original variable did not.

### Stateful lambda

```cpp
#include <iostream>

int main()
{
    auto counter = [count = 0]() mutable
    {
        return ++count;
    };

    std::cout << counter() << '\n';
    std::cout << counter() << '\n';
    std::cout << counter() << '\n';
}
```

Output:

```text
1
2
3
```

Stateful lambdas are useful for counters, callbacks, generators, state machines, and event processing.

---

## 9. Capturing Class Members and `this`

Inside a non-static member function, using a member such as `name` means using `this->name`.

```cpp
struct Person
{
    std::string name;

    auto getPrinter()
    {
        return [this]()
        {
            std::cout << name;
        };
    }
};
```

The closure stores the `this` pointer, not an independent copy of `name`.

### Lifetime problem

```cpp
#include <functional>
#include <iostream>
#include <string>

struct Person
{
    std::string name;

    std::function<void()> getPrinter()
    {
        return [this]()
        {
            std::cout << name;
        };
    }
};

int main()
{
    auto printer = Person{"John"}.getPrinter();
    printer(); // Undefined behavior
}
```

Flow:

```text
Create temporary Person
          |
       getPrinter()
          |
Lambda stores this pointer
          |
Temporary Person is destroyed
          |
     printer() called
          |
 Dangling this pointer
          |
  Undefined behavior
```

### Important `[=]` and `this` detail

> [=] does not copy the whole class object.
> If the lambda uses a class member, it may use the this pointer to reach the original object. If that object is destroyed, the lambda can become unsafe. Use [*this] if you want the lambda to keep its own copy of the object.

 **in C++11 you can use this, but you cannot use [*this] capture.**

---

## 10. C++14: Init Capture

C++14 introduced **init capture**, also called generalized lambda capture.

Syntax:

```cpp
[name = expression]
```

Example:

```cpp
int x = 10;

auto lambda = [value = x]()
{
    std::cout << value;
};
```

Here, `value` becomes state owned by the closure.

### Fixing class-member lifetime

```cpp
#include <functional>
#include <iostream>
#include <string>

struct Person
{
    std::string name;

    std::function<void()> getPrinter()
    {
        return [nameCopy = name]()
        {
            std::cout << nameCopy;
        };
    }
};

int main()
{
    auto printer = Person{"John"}.getPrinter();
    printer();
}
```

Output:

```text
John
```

The lambda owns `nameCopy`, so destroying the original `Person` does not invalidate it.

---

## 11. C++14: Move Capture

A `std::unique_ptr` cannot be copied:

```cpp
std::unique_ptr<int> ptr(new int(10));

auto lambda = [ptr]()
{
};
```

This fails because the copy constructor of `std::unique_ptr` is deleted.

Use init capture and `std::move`:

```cpp
#include <iostream>
#include <memory>
#include <utility>

int main()
{
    auto ptr = std::make_unique<int>(100);

    auto lambda = [p = std::move(ptr)]()
    {
        std::cout << *p;
    };

    lambda();
}
```

Output:

```text
100
```

Ownership moves into the closure. The original `ptr` becomes null.

This pattern is useful for:

- Asynchronous work
- Thread callbacks
- Resource ownership
- Task queues
- RAII-based designs

> A lambda that owns a `std::unique_ptr` is move-only because its closure contains a move-only member.

---

## 12. C++14: Generic Lambdas

C++14 introduced `auto` parameters:

```cpp
#include <iostream>

int main()
{
    auto print = [](const auto& value)
    {
        std::cout << value << '\n';
    };

    print(10);
    print(3.14);
    print("Hello");
}
```

Output:

```text
10
3.14
Hello
```

Conceptually, the closure type has a templated call operator:

```cpp
class Closure
{
public:
    template<typename T>
    void operator()(const T& value) const
    {
        std::cout << value << '\n';
    }
};
```

The operator is a member of the closure type, not a generated free function.

### Perfect forwarding with a generic lambda

```cpp
#include <utility>

auto wrapper = [](auto&& value)
{
    process(std::forward<decltype(value)>(value));
};
```

`auto&&` can act as a forwarding reference in a generic lambda. This pattern is common in generic libraries and callback adapters.

---

## 13. C++17: `constexpr` Lambdas

C++17 expanded the compile-time use of lambdas.

```cpp
constexpr auto square = [](int x)
{
    return x * x;
};

static_assert(square(5) == 25);
```

A `constexpr`-capable lambda can be evaluated at compile time when it is used in a constant-expression context and all constant-expression requirements are satisfied.

It does not always execute at compile time:

```cpp
int x;
std::cin >> x;
std::cout << square(x); // Runtime evaluation
```

Because `x` is obtained at runtime, this call is evaluated at runtime.

---

## 14. C++17: Capture `*this`

C++17 introduced:

```cpp
[*this]
```

This captures a copy of the current object rather than only storing its `this` pointer.

```cpp
#include <iostream>

struct Data
{
    int value;

    auto get()
    {
        return [*this]()
        {
            std::cout << value;
        };
    }
};

int main()
{
    auto f = Data{100}.get();
    f();
}
```

Output:

```text
100
```

### `[this]` versus `[*this]`

```text
[this]                         [*this]
-------                        -------
Stores a pointer               Stores an object copy
Depends on original object     Owns independent state
Can become dangling            Survives original destruction
Does not copy the object       Requires copying the object
```

### Limitation

`[*this]` requires the object to be copyable in the relevant context. If the class contains a `std::unique_ptr` or another non-copyable member, copying the complete object may not be possible.

---

## 15. C++20: Explicit Template Parameter Lists

C++14 generic lambda:

```cpp
[](auto value)
{
    // ...
}
```

C++20 explicit template lambda:

```cpp
[]<typename T>(T value)
{
    // ...
}
```

Example:

```cpp
#include <iostream>

int main()
{
    auto add = []<typename T>(T a, T b)
    {
        return a + b;
    };

    std::cout << add(10, 20) << '\n';
    std::cout << add(1.5, 2.5) << '\n';
}
```

Output:

```text
30
4
```

### Why does this matter?

In this generic lambda:

```cpp
[](auto a, auto b)
{
    return a + b;
}
```

`a` and `b` may have different deduced types.

In this template lambda:

```cpp
[]<typename T>(T a, T b)
{
    return a + b;
}
```

both arguments must deduce consistently for the same `T`. This gives the programmer more control over relationships between parameter types.

---

## 16. C++20: Lambdas with Concepts

C++20 concepts make generic lambdas more expressive.

```cpp
#include <concepts>
#include <iostream>

int main()
{
    auto square = []<std::integral T>(T value)
    {
        return value * value;
    };

    std::cout << square(10);
}
```

 An abbreviated constrained form can also be used:

```cpp
auto square = [](std::integral auto value)
{
    return value * value;
};
```

This combines:

- Generic lambdas
- Concepts
- Compile-time constraints
- Clearer diagnostics and interfaces

---

## 17. Critical Lambda Lifetime Rule

> **A closure may live longer than the objects or variables it references.**

Dangerous code:

```cpp
auto createCallback()
{
    int value = 100;

    return [&value]()
    {
        std::cout << value;
    };
}
```

After the function returns, `value` is destroyed and the returned lambda contains a dangling reference.

Safer code:

```cpp
auto createCallback()
{
    int value = 100;

    return [value]()
    {
        std::cout << value;
    };
}
```

Now the closure owns its own copy.

---

## 18. Embedded-System Example

For embedded C++, lambda lifetime matters in callback registration, event queues, worker threads, and asynchronous device handling.

```cpp
#include <iostream>

class CanController
{
private:
    int rxCount = 0;

public:
    auto getReceiveHandler()
    {
        return [this](int canId)
        {
            ++rxCount;
            std::cout << "CAN ID: " << canId << '\n';
        };
    }
};
```

This callback contains `this`. It becomes unsafe if the callback is stored by another task, interrupt/event dispatcher, driver manager, or queue and the `CanController` object is destroyed first.

Possible design approaches include:

- Guaranteeing that `CanController` outlives every registered callback
- Explicitly unregistering the callback during destruction
- Capturing required immutable state by value
- Using `std::weak_ptr` when shared ownership is appropriate
- Avoiding heap-based ownership in constrained embedded systems by using static or externally managed lifetimes

---

## 19. Lambda vs Functor

| Property | Functor | Lambda |
|---|---|---|
| Syntax | More verbose | Compact |
| Named type | Explicitly declared | Compiler-generated closure type |
| `operator()` | Written manually | Generated from lambda body |
| Stateful | Yes | Yes |
| Capture syntax | No; state is stored manually | Yes |
| Generic behavior | Class templates or templated `operator()` | Generic/template lambdas |
| STL algorithms | Excellent | Excellent |
| Callbacks | Excellent | Excellent |
| Local one-off operation | Often verbose | Excellent |

A lambda is best understood as convenient syntax for creating **closure objects**, not merely as an anonymous function.

---

## 20. Complete Lambda Evolution

| Standard | Feature | Main benefit |
|---|---|---|
| C++03 | Functors | Stateful callable objects |
| C++11 | Lambda expressions | Local anonymous callable syntax |
| C++11 | Capture | Access enclosing variables |
| C++11 | `mutable` | Modify value-captured closure state |
| C++14 | Init capture | Initialize closure state explicitly |
| C++14 | Move capture | Capture move-only resources |
| C++14 | Generic lambda | Templated behavior through `auto` |
| C++17 | `constexpr` lambda improvements | Compile-time evaluation when valid |
| C++17 | `[*this]` | Capture the current object by value |
| C++20 | Explicit template parameter list | Precise generic lambda templates |
| C++20 | Concepts with lambdas | Constrained generic callables |

---

## 21. Complete Mental Model

Consider:

```cpp
int factor = 10;

auto multiply = [factor](int value)
{
    return value * factor;
};
```

It can be understood approximately as:

```cpp
class CompilerGeneratedClosure
{
private:
    int factor;

public:
    CompilerGeneratedClosure(int f)
        : factor(f)
    {
    }

    int operator()(int value) const
    {
        return value * factor;
    }
};
```

Then:

```cpp
auto multiply = CompilerGeneratedClosure(10);
```

and:

```cpp
multiply(5);
```

conceptually means:

```cpp
multiply.operator()(5);
```

Result:

```text
50
```

The complete mental model is:

```text
Lambda expression
       |
Compiler creates a unique closure type
       |
Capture list determines closure state
       |
Lambda expression creates a closure object
       |
operator() executes the lambda body
```

---

## 22. Interview Questions and Answers

### Q1. Is a lambda a function?

Not exactly. A lambda expression creates a **closure object** of a unique unnamed closure type.

### Q2. Where are captured variables stored?

Value captures conceptually become data members of the closure object. The exact implementation is controlled by the compiler.

### Q3. What is the difference between `[x]` and `[&x]`?

- `[x]` captures `x` by value.
- `[&x]` captures `x` by reference.
- Changes through `[&x]` affect the original object.
- Changes to a mutable value capture affect only the closure's copy.

### Q4. Why is `mutable` needed?

A lambda's generated call operator is normally `const`. `mutable` removes that implicit `const` from `operator()`, allowing value-captured closure state to change.

### Q5. What is dangerous about `[this]`?

It captures the pointer to the current object. If the object is destroyed before the lambda runs, the closure contains a dangling pointer and using it causes undefined behavior.

### Q6. What is the difference between `[this]` and `[*this]`?

- `[this]` stores the current object's pointer.
- `[*this]` stores a copy of the current object.
- The difference is fundamentally about ownership and lifetime.

### Q7. Why was init capture introduced?

It enables expressions such as `[x = expression]`, including moving resources into closure state with `[p = std::move(ptr)]`.

### Q8. What is a generic lambda?

A C++14 lambda using `auto` parameters. Its closure type effectively contains a templated `operator()`.

### Q9. How is a C++20 template lambda different?

C++20 provides an explicit template parameter list:

```cpp
[]<typename T>(T value)
{
}
```

This gives direct control over template parameters, constraints, and relationships between argument types.

### Q10. Can a lambda be converted to a function pointer?

A non-capturing lambda can generally be converted to a compatible function pointer:

```cpp
int (*operation)(int, int) = [](int a, int b)
{
    return a + b;
};
```

A capturing lambda cannot be converted this way because it carries closure state.

### Q11. What is the type of a lambda?

Every lambda expression has its own unique, unnamed closure type, even if two lambdas have identical source code.

```cpp
auto a = []() {};
auto b = []() {};

// decltype(a) and decltype(b) are different types.
```

---

## Final Interview-Level Concept

```text
C++03: Functors
       |
C++11: Lambdas, captures, and mutable
       |
C++14: Init capture, move capture, and generic lambdas
       |
C++17: constexpr improvements and *this capture
       |
C++20: Explicit template lambdas and concepts
```

The larger idea is not simply **less code**. Modern lambdas combine four important C++ concepts:

```text
Callable object
      +
Stored state
      +
Lifetime and ownership
      +
Generic programming
```

For senior embedded C++ interviews, focus especially on:

- Closure object internals
- Capture-by-value versus capture-by-reference
- Dangling references and dangling `this`
- `mutable` and stateful closures
- Init capture and move-only resources
- Generic lambdas and perfect forwarding
- `constexpr` evaluation
- `[*this]` object copying
- C++20 template lambdas and concepts
