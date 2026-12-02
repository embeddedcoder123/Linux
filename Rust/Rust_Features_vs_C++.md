# Rust Important Features vs C++

> **Beginner-friendly study guide for C++ and embedded engineers**
>
> This guide explains the most important Rust concepts in simple language. Each topic contains a meaning, reason, commented Rust example, C++ comparison, common mistake, and interview point.

---

## Table of Contents

1. [Rust in Simple Words](#1-rust-in-simple-words)
2. [Rust Program Basics](#2-rust-program-basics)
3. [Variables and Mutability](#3-variables-and-mutability)
4. [Data Types](#4-data-types)
5. [Functions and Expressions](#5-functions-and-expressions)
6. [Ownership](#6-ownership)
7. [Move, Clone, and Copy](#7-move-clone-and-copy)
8. [Borrowing and References](#8-borrowing-and-references)
9. [Mutable Borrowing](#9-mutable-borrowing)
10. [Slices and `&str`](#10-slices-and-str)
11. [Lifetimes](#11-lifetimes)
12. [Structs and Methods](#12-structs-and-methods)
13. [Enums and Pattern Matching](#13-enums-and-pattern-matching)
14. [`Option<T>`](#14-optiont)
15. [`Result<T, E>` and `?`](#15-resultt-e-and-)
16. [Traits](#16-traits)
17. [Generics](#17-generics)
18. [Collections and Iterators](#18-collections-and-iterators)
19. [Closures](#19-closures)
20. [Smart Pointers](#20-smart-pointers)
21. [Resource Management and `Drop`](#21-resource-management-and-drop)
22. [Concurrency](#22-concurrency)
23. [`unsafe` Rust](#23-unsafe-rust)
24. [Modules, Crates, and Cargo](#24-modules-crates-and-cargo)
25. [Testing and Documentation](#25-testing-and-documentation)
26. [Embedded Rust and `no_std`](#26-embedded-rust-and-no_std)
27. [Rust and C++ FFI](#27-rust-and-c-ffi)
28. [Complete Rust vs C++ Table](#28-complete-rust-vs-c-table)
29. [Learning Order](#29-learning-order)
30. [Interview Summary](#30-interview-summary)

---

# 1. Rust in Simple Words

Rust is a compiled system-programming language. It is designed for high performance like C and C++, but it tries to prevent memory and concurrency errors before the program runs.

## Main idea

```text
C++: The programmer is mainly responsible for memory safety.
Rust: The programmer follows ownership rules, and the compiler checks them.
```

Rust has:

- No mandatory garbage collector
- Native machine-code performance
- Deterministic resource cleanup
- Strong compile-time memory checks
- Strong compile-time thread-safety checks
- Support for Linux, Windows, embedded systems, and bare-metal targets

> **Important:** Rust prevents many errors, not every error. Logical bugs, deadlocks, incorrect hardware access, bad algorithms, and mistakes inside `unsafe` code are still possible.

---

# 2. Rust Program Basics

```rust
fn main() {
    // println! is a macro because its name ends with !
    println!("Hello, Rust!");
}
```

## Line-by-line explanation

| Code | Explanation |
|---|---|
| `fn` | Declares a function |
| `main` | Program entry point |
| `()` | The function takes no parameters |
| `{}` | Function body |
| `println!` | Prints a line; `!` means it is a macro |
| `;` | Ends the statement |

### Similar C++ program

```cpp
#include <iostream>

int main()
{
    std::cout << "Hello, C++!\n";
    return 0;
}
```

### Build using Cargo

```bash
cargo new hello-rust
cd hello-rust
cargo run
```

Cargo creates:

```text
hello-rust/
├── Cargo.toml      # Project configuration and dependencies
└── src/
    └── main.rs     # Program source code
```

---

# 3. Variables and Mutability

Rust variables are immutable by default.

```rust
fn main() {
    let count = 10; // Immutable variable

    // count = 20;  // ERROR: count cannot be changed

    println!("count = {count}");
}
```

Use `mut` when a value must change:

```rust
fn main() {
    let mut count = 10; // This variable may change
    count = 20;

    println!("count = {count}");
}
```

### C++ comparison

```cpp
int count = 10;             // Mutable by default
const int fixed_count = 10; // Immutable because const is used
```

| Language | Default behavior |
|---|---|
| Rust | Immutable |
| C++ | Mutable |

### Why Rust uses this rule

Unnecessary modification makes software harder to understand. Rust asks you to clearly mark state that changes.

### Shadowing

Rust allows a new variable to reuse an earlier name:

```rust
fn main() {
    let value = 10;

    // A new variable named value is created.
    let value = value + 5;

    // Shadowing may also change the type.
    let value = value.to_string();

    println!("{value}");
}
```

Shadowing is different from mutation. `let value = ...` creates a new binding; `value = ...` modifies an existing mutable binding.

> **Interview point:** Rust uses immutability by default to reduce unintended state changes.

---

# 4. Data Types

## Common scalar types

| Rust | C++ approximate type | Example |
|---|---|---|
| `i8`, `i16`, `i32`, `i64` | Signed integer types | `let id: u32 = 10;` |
| `u8`, `u16`, `u32`, `u64` | Unsigned integer types | `let byte: u8 = 255;` |
| `isize`, `usize` | Pointer-sized signed/unsigned integer | Index and size values |
| `f32`, `f64` | `float`, `double` | `let voltage: f32 = 3.3;` |
| `bool` | `bool` | `let ready = true;` |
| `char` | Unicode scalar value | `let letter = 'R';` |

## Tuple

```rust
fn main() {
    // A tuple can contain values of different types.
    let sensor = (7_u8, 24.5_f32, true);

    println!("ID: {}", sensor.0);
    println!("Value: {}", sensor.1);
    println!("Ready: {}", sensor.2);
}
```

## Array

```rust
fn main() {
    // Fixed-size array stored inline, commonly on the stack.
    let data: [u8; 4] = [0x10, 0x20, 0x30, 0x40];

    println!("First byte: {}", data[0]);
}
```

## `String` vs `&str`

| Type | Simple meaning |
|---|---|
| `String` | Owns growable UTF-8 text, normally using heap memory |
| `&str` | Borrowed view of UTF-8 text |

```rust
let owned = String::from("CAN"); // Owns the string data
let borrowed: &str = &owned;     // Borrows a view of that data
```

---

# 5. Functions and Expressions

```rust
// Parameter types and return type are written explicitly.
fn add(first: i32, second: i32) -> i32 {
    // No semicolon: this expression becomes the returned value.
    first + second
}

fn main() {
    let result = add(10, 20);
    println!("Result: {result}");
}
```

In Rust, the final expression of a block is returned when it has no semicolon.

```rust
fn add(first: i32, second: i32) -> i32 {
    return first + second; // Explicit return is also valid.
}
```

### Common beginner mistake

```rust
fn add(first: i32, second: i32) -> i32 {
    first + second; // ERROR: semicolon changes this into a statement returning ()
}
```

### C++ comparison

```cpp
int add(int first, int second)
{
    return first + second;
}
```

---

# 6. Ownership

Ownership is Rust's most important feature.

## Three simple ownership rules

1. Every value has an owner.
2. A value normally has one owner at a time.
3. When its owner leaves scope, the value is dropped.

```rust
fn main() {
    {
        // message owns the String and its heap allocation.
        let message = String::from("Hello");
        println!("{message}");

    } // message leaves scope; Rust automatically releases its resource.
}
```

## Why ownership is needed

Heap memory must eventually be released.

```text
Manual memory management: programmer calls allocation/deallocation functions
Garbage collection: runtime finds unused objects
Rust ownership: compiler determines where cleanup belongs
```

Rust gives deterministic cleanup without requiring a garbage collector.

### C++ comparison

C++ RAII also releases resources when objects leave scope. The major difference is that Rust's ownership and borrowing rules are checked more strictly by the compiler.

> **Interview point:** Ownership determines who is responsible for a value and when its resources are released.

---

# 7. Move, Clone, and Copy

## Move

```rust
fn main() {
    let first = String::from("Rust");

    // Ownership of the String moves from first to second.
    // The heap data is not automatically deep-copied.
    let second = first;

    // println!("{first}"); // ERROR: first no longer owns the String
    println!("{second}");
}
```

### Memory idea

```text
Before move:
first  ----> heap text "Rust"

After move:
second ----> heap text "Rust"
first       cannot be used
```

Rust invalidates `first` to prevent two variables from trying to release the same allocation.

## Clone

Use `.clone()` when you really need a deep copy:

```rust
fn main() {
    let first = String::from("Rust");

    // clone creates a second independent String allocation.
    let second = first.clone();

    println!("{first}");
    println!("{second}");
}
```

## Copy

Small fixed-size types commonly implement the `Copy` trait:

```rust
fn main() {
    let first: i32 = 10;

    // i32 is copied, so both variables remain valid.
    let second = first;

    println!("{first}, {second}");
}
```

| Operation | Behavior | Typical use |
|---|---|---|
| Move | Transfers ownership | `String`, `Vec<T>`, `Box<T>` |
| Clone | Explicitly duplicates data | When independent owned copies are needed |
| Copy | Implicit bitwise copy for suitable types | Integers, booleans, many simple values |

### C++ comparison

```cpp
std::string first = "data";
std::string second = first;            // Copy by default
std::string third = std::move(first);  // Move explicitly
```

Rust normally moves non-`Copy` values. C++ normally copies lvalues and moves rvalues.

---

# 8. Borrowing and References

Borrowing means using a value without becoming its owner.

```rust
// &str means this function borrows a string slice.
// It does not own or free the original String.
fn print_length(text: &str) {
    println!("Length: {}", text.len());
}

fn main() {
    // message owns the String.
    let message = String::from("Hello");

    // &message creates an immutable reference.
    // Rust converts &String to &str for this function.
    print_length(&message);

    // message is still valid because ownership was not moved.
    println!("Original: {message}");
}
```

## Output

```text
Length: 5
Original: Hello
```

## Important symbols

| Syntax | Meaning | C++ approximation |
|---|---|---|
| `T` | Owned value | Value/object |
| `&T` | Immutable borrow | `const T&` |
| `&mut T` | Exclusive mutable borrow | `T&` with stricter rules |
| `*reference` | Dereference | `*pointer` or reference access |

## Passing ownership by mistake

```rust
fn print_length(text: String) {
    println!("{}", text.len());
} // text and its String are dropped here

fn main() {
    let message = String::from("Hello");

    print_length(message); // Ownership moves into the function.

    // println!("{message}"); // ERROR: message was moved
}
```

> **Beginner rule:** If a function only needs to read data, usually pass a reference instead of transferring ownership.

---

# 9. Mutable Borrowing

Use `&mut T` when a function needs to modify borrowed data.

```rust
fn append_world(text: &mut String) {
    // text is an exclusive mutable reference.
    text.push_str(" World");
}

fn main() {
    // The owner must be mutable.
    let mut message = String::from("Hello");

    // Create a mutable borrow.
    append_world(&mut message);

    println!("{message}"); // Hello World
}
```

## Core borrowing rule

At one time, for the same data, Rust normally allows:

- Any number of immutable references, **or**
- One mutable reference

It does not allow conflicting access.

```rust
fn main() {
    let mut value = 10;

    let first = &value;
    let second = &value;
    println!("{first}, {second}");

    // first and second are not used after this point,
    // so their borrows end before the mutable borrow begins.
    let third = &mut value;
    *third += 1;

    println!("{value}");
}
```

## Why this rule exists

It prevents situations where one part of the program reads data while another unexpectedly changes it. The same idea helps prevent many data races in multithreaded code.

> **Interview point:** Multiple readers are allowed, or one writer is allowed, but conflicting readers and writers are rejected.

---

# 10. Slices and `&str`

A slice borrows a continuous part of a collection without owning it.

## String slice

```rust
fn first_word(text: &str) -> &str {
    // split_whitespace returns borrowed string slices.
    text.split_whitespace().next().unwrap_or("")
}

fn main() {
    let message = String::from("Rust language");
    let word = first_word(&message);

    println!("{word}"); // Rust
}
```

## Array slice

```rust
fn print_bytes(data: &[u8]) {
    for byte in data {
        println!("0x{byte:02X}");
    }
}

fn main() {
    let frame = [0x10, 0x20, 0x30, 0x40];

    // Borrow elements at indexes 1 and 2.
    print_bytes(&frame[1..3]);
}
```

## Why prefer `&str` over `&String`?

```rust
fn print_text(text: &str) {
    println!("{text}");
}
```

This function accepts:

- A string literal
- A borrowed `String`
- A substring

`&String` is more restrictive. For read-only string parameters, `&str` is commonly preferred.

---

# 11. Lifetimes

A lifetime describes how long a reference remains valid. Most lifetimes are inferred automatically.

## Problem Rust prevents

```rust
// This function does not compile.
// fn invalid() -> &String {
//     let text = String::from("temporary");
//     &text
// }
```

`text` is destroyed at the end of the function, so returning its reference would create a dangling reference.

## Explicit lifetime example

```rust
// 'a connects the returned reference to the input references.
// It does not extend the life of either input.
fn longer<'a>(first: &'a str, second: &'a str) -> &'a str {
    if first.len() >= second.len() {
        first
    } else {
        second
    }
}
```

## Meaning of `'a`

It tells the compiler:

> The returned reference cannot remain valid longer than the relevant input references.

It does **not** allocate memory and does **not** keep an object alive.

### C++ comparison

```cpp
const std::string& invalid()
{
    std::string text = "temporary";
    return text; // Dangling reference
}
```

A C++ compiler may warn, but Rust rejects the invalid reference as an error.

> **Beginner advice:** First learn ownership and borrowing. Explicit lifetime syntax becomes easier afterward.

---

# 12. Structs and Methods

A Rust struct groups related data.

```rust
struct Sensor {
    id: u8,
    value: f32,
}

impl Sensor {
    // Associated function, similar to a constructor/factory.
    fn new(id: u8) -> Self {
        Self { id, value: 0.0 }
    }

    // &mut self means this method modifies the object.
    fn update(&mut self, new_value: f32) {
        self.value = new_value;
    }

    // &self means this method only reads the object.
    fn value(&self) -> f32 {
        self.value
    }
}

fn main() {
    let mut sensor = Sensor::new(1);
    sensor.update(24.5);

    println!("Sensor {}: {}", sensor.id, sensor.value());
}
```

## Method receiver meanings

| Receiver | Meaning |
|---|---|
| `self` | Method takes ownership of the object |
| `&self` | Method temporarily reads the object |
| `&mut self` | Method temporarily modifies the object |

### C++ comparison

```cpp
class Sensor {
public:
    explicit Sensor(unsigned char id) : id_(id), value_(0.0F) {}

    void update(float value) { value_ = value; }
    float value() const { return value_; }

private:
    unsigned char id_;
    float value_;
};
```

Rust has structs and methods, but does not use traditional class implementation inheritance.

---

# 13. Enums and Pattern Matching

Rust enums can store different data for each variant.

```rust
enum CanMessage {
    Data { id: u32, bytes: Vec<u8> },
    Remote { id: u32 },
    Error(String),
}

fn process(message: CanMessage) {
    // match must handle every possible variant.
    match message {
        CanMessage::Data { id, bytes } => {
            println!("Data frame ID={id}, length={}", bytes.len());
        }
        CanMessage::Remote { id } => {
            println!("Remote frame ID={id}");
        }
        CanMessage::Error(reason) => {
            println!("CAN error: {reason}");
        }
    }
}
```

## Why `match` is powerful

- It extracts data from a variant.
- It checks that all cases are handled.
- It supports conditions called guards.
- It works well for state machines.

### C++ comparison

A similar C++ design may use `std::variant` and `std::visit`. A normal C++ enum cannot directly store different data in each enumerator.

> **Interview point:** Rust enums are tagged unions integrated with exhaustive pattern matching.

---

# 14. `Option<T>`

`Option<T>` represents a value that may or may not exist.

```rust
enum Option<T> {
    Some(T),
    None,
}
```

## Example

```rust
fn read_temperature(available: bool) -> Option<i32> {
    if available {
        Some(25)
    } else {
        None
    }
}

fn main() {
    let result = read_temperature(true);

    match result {
        Some(value) => println!("Temperature: {value}"),
        None => println!("Temperature unavailable"),
    }
}
```

## `if let` for one interesting case

```rust
let result = Some(25);

if let Some(value) = result {
    println!("Value: {value}");
}
```

## Useful methods

| Method | Simple meaning |
|---|---|
| `is_some()` | Checks whether a value exists |
| `is_none()` | Checks whether the value is absent |
| `unwrap_or(default)` | Returns contained value or a default |
| `map(function)` | Transforms the contained value |
| `and_then(function)` | Continues with another optional operation |

### C++ comparison

```cpp
std::optional<int> read_temperature(bool available)
{
    if (available) {
        return 25;
    }
    return std::nullopt;
}
```

> **Important:** Avoid casual use of `unwrap()` in production paths. It panics if the value is `None`. Prefer `match`, `if let`, `unwrap_or`, or error propagation.

---

# 15. `Result<T, E>` and `?`

`Result<T, E>` represents success or failure.

```rust
enum Result<T, E> {
    Ok(T),
    Err(E),
}
```

## Basic example

```rust
fn divide(first: i32, second: i32) -> Result<i32, String> {
    if second == 0 {
        Err(String::from("division by zero"))
    } else {
        Ok(first / second)
    }
}

fn main() {
    match divide(10, 2) {
        Ok(value) => println!("Result: {value}"),
        Err(error) => println!("Error: {error}"),
    }
}
```

## The `?` operator

```rust
use std::fs;
use std::io;

fn read_configuration() -> Result<String, io::Error> {
    // If reading succeeds, text receives the String.
    // If reading fails, ? returns the error immediately.
    let text = fs::read_to_string("config.txt")?;

    Ok(text)
}
```

The long form is similar to:

```rust
use std::fs;
use std::io;

fn read_configuration() -> Result<String, io::Error> {
    let text = match fs::read_to_string("config.txt") {
        Ok(value) => value,
        Err(error) => return Err(error),
    };

    Ok(text)
}
```

### C++ comparison

C++ commonly uses exceptions, error codes, `std::optional`, or C++23 `std::expected<T, E>`.

> **Interview point:** Use `Option` for absence and `Result` for an operation that can fail with an error value.

---

# 16. Traits

A trait defines behavior that types can implement.

```rust
trait Device {
    fn name(&self) -> &str;
    fn initialize(&mut self) -> Result<(), String>;
}

struct CanController {
    name: String,
}

impl Device for CanController {
    fn name(&self) -> &str {
        &self.name
    }

    fn initialize(&mut self) -> Result<(), String> {
        println!("Initializing {}", self.name);
        Ok(())
    }
}
```

## Static dispatch

```rust
fn show_name<T: Device>(device: &T) {
    println!("{}", device.name());
}
```

The compiler specializes the function for the concrete type. This resembles C++ templates/concepts.

## Dynamic dispatch

```rust
fn show_name(device: &dyn Device) {
    println!("{}", device.name());
}
```

`dyn Device` uses runtime dispatch, similar to a C++ interface with virtual functions.

| Rust | C++ approximation |
|---|---|
| Trait | Interface or concept |
| `T: Trait` | Constrained template |
| `impl Trait` | Opaque/constrained type |
| `dyn Trait` | Base-class interface using virtual dispatch |

---

# 17. Generics

Generics allow reusable code while preserving type safety.

```rust
// T must support comparison and inexpensive copying.
fn maximum<T: Ord + Copy>(first: T, second: T) -> T {
    if first > second {
        first
    } else {
        second
    }
}

fn main() {
    println!("{}", maximum(10, 20));
}
```

### C++20 comparison

```cpp
#include <concepts>

template <typename T>
requires std::totally_ordered<T> && std::copyable<T>
T maximum(T first, T second)
{
    return first > second ? first : second;
}
```

Both Rust generics and C++ templates can produce specialized native code without virtual-dispatch overhead.

---

# 18. Collections and Iterators

## Vector

```rust
fn main() {
    // Vec<T> is a growable collection, similar to std::vector<T>.
    let mut values: Vec<i32> = vec![10, 20, 30];

    values.push(40);

    for value in &values {
        // &values borrows the vector, so it remains usable afterward.
        println!("{value}");
    }

    println!("Count: {}", values.len());
}
```

## Iterator pipeline

```rust
fn main() {
    let numbers = vec![1, 2, 3, 4, 5];

    let result: Vec<i32> = numbers
        .iter()                       // Borrow each item
        .filter(|value| **value % 2 != 0) // Keep odd values
        .map(|value| value * 2)      // Double each value
        .collect();                  // Build a new Vec<i32>

    println!("{result:?}"); // [2, 6, 10]
}
```

## Three important iterator forms

| Form | Meaning |
|---|---|
| `.iter()` | Borrow items as `&T` |
| `.iter_mut()` | Mutably borrow items as `&mut T` |
| `.into_iter()` | Consume the collection and produce owned items |

This difference is closely connected to ownership.

---

# 19. Closures

A closure is an anonymous function that can capture surrounding variables.

```rust
fn main() {
    let factor = 2;

    // factor is captured from the surrounding scope.
    let multiply = |value: i32| value * factor;

    println!("{}", multiply(10));
}
```

## `move` closure

```rust
fn main() {
    let message = String::from("worker data");

    // move transfers captured values into the closure.
    let task = move || {
        println!("{message}");
    };

    task();
    // message cannot be used here because it moved into task.
}
```

### C++ comparison

```cpp
int factor = 2;
auto multiply = [factor](int value) {
    return value * factor;
};
```

Both languages create compiler-generated closure objects, but Rust validates captures using ownership and borrowing rules.

---

# 20. Smart Pointers

| Rust type | Purpose | C++ approximation |
|---|---|---|
| `Box<T>` | One owner of heap data | `std::unique_ptr<T>` |
| `Rc<T>` | Shared single-thread ownership | `std::shared_ptr<T>` |
| `Arc<T>` | Thread-safe shared ownership | Thread-safe `std::shared_ptr<T>` |
| `Weak<T>` | Non-owning reference-counted link | `std::weak_ptr<T>` |
| `RefCell<T>` | Runtime-checked borrowing | No exact direct equivalent |
| `Mutex<T>` | Protected shared mutable data | Object plus `std::mutex` |

## `Box<T>` example

```rust
fn main() {
    // The integer is allocated on the heap.
    // box_value exclusively owns it.
    let box_value = Box::new(42);

    println!("{}", *box_value);
} // Heap allocation is automatically released.
```

## `Rc<T>` warning

`Rc<T>` is not thread-safe. Use `Arc<T>` when reference-counted ownership must cross thread boundaries.

> **Key point:** Smart pointers do not remove Rust's ownership rules. They represent different ownership strategies.

---

# 21. Resource Management and `Drop`

Rust uses deterministic cleanup, similar to RAII in C++.

```rust
struct Connection {
    id: u32,
}

impl Drop for Connection {
    fn drop(&mut self) {
        // Called automatically when the owner leaves scope.
        println!("Closing connection {}", self.id);
    }
}

fn main() {
    let _connection = Connection { id: 7 };
    println!("Connection is active");
} // drop() runs here.
```

Resources may include:

- Heap memory
- Files
- Sockets
- Mutex guards
- Device handles
- Temporary locks

### C++ comparison

Rust `Drop` is similar to a C++ destructor. Both support deterministic resource cleanup.

---

# 22. Concurrency

Rust prevents many data races through ownership, borrowing, `Send`, and `Sync`.

```rust
use std::sync::{Arc, Mutex};
use std::thread;

fn main() {
    // Arc allows shared ownership across threads.
    // Mutex permits one thread to modify the value at a time.
    let counter = Arc::new(Mutex::new(0));
    let mut handles = Vec::new();

    for _ in 0..4 {
        // Clone the Arc, not the protected integer.
        let shared_counter = Arc::clone(&counter);

        handles.push(thread::spawn(move || {
            // lock() returns a guard that unlocks automatically on drop.
            let mut value = shared_counter.lock().unwrap();
            *value += 1;
        }));
    }

    for handle in handles {
        handle.join().unwrap();
    }

    println!("Counter: {}", *counter.lock().unwrap());
}
```

## Important terms

| Term | Meaning |
|---|---|
| `Send` | A value can be moved to another thread safely |
| `Sync` | References to a value can be shared between threads safely |
| `Arc<T>` | Atomic reference-counted shared ownership |
| `Mutex<T>` | Exclusive runtime access to contained data |

Rust can prevent data races, but it cannot automatically prevent deadlocks, livelocks, priority inversion, or logical timing bugs.

---

# 23. `unsafe` Rust

Some low-level operations cannot be verified by the compiler.

```rust
fn main() {
    let value = 10;
    let pointer = &value as *const i32;

    unsafe {
        // The programmer guarantees that pointer is valid and aligned.
        println!("{}", *pointer);
    }
}
```

`unsafe` permits specific operations such as:

- Dereferencing raw pointers
- Calling unsafe functions
- Accessing mutable static data
- Implementing unsafe traits
- Accessing union fields

`unsafe` does not switch off all Rust checks. It means the programmer must manually maintain safety rules the compiler cannot prove.

### C++ comparison

C++ permits raw-pointer operations without requiring a special block. Rust makes these boundaries visible for review.

> **Best practice:** Keep unsafe blocks small, explain their safety assumptions, test them, and hide them behind a safe API.

---

# 24. Modules, Crates, and Cargo

| Term | Meaning |
|---|---|
| Module | Organizes names and visibility inside a crate |
| Crate | One Rust library or executable compilation unit |
| Package | Cargo project described by `Cargo.toml` |
| Workspace | Group of related Cargo packages |

## Module example

```rust
mod can {
    // pub makes this function visible outside the module.
    pub fn initialize() {
        println!("CAN initialized");
    }
}

fn main() {
    can::initialize();
}
```

## Important Cargo commands

```bash
cargo new application       # Create project
cargo check                 # Type-check quickly without final binary
cargo build                 # Debug build
cargo build --release       # Optimized build
cargo run                   # Build and run
cargo test                  # Run tests
cargo fmt                   # Format source code
cargo clippy                 # Run Rust lints
cargo doc --open            # Build and open documentation
```

### C++ comparison

Cargo combines roles that C++ projects often distribute across CMake, Make, Conan/vcpkg, ClangFormat, Clang-Tidy, test frameworks, and documentation tools.

---

# 25. Testing and Documentation

```rust
fn add(first: i32, second: i32) -> i32 {
    first + second
}

#[cfg(test)]
mod tests {
    // Import items from the parent module.
    use super::*;

    #[test]
    fn adds_two_numbers() {
        // Test passes only when both values are equal.
        assert_eq!(add(2, 3), 5);
    }
}
```

Run it using:

```bash
cargo test
```

## Documentation comments

```rust
/// Adds two signed integers.
///
/// # Example
///
/// ```
/// assert_eq!(2 + 3, 5);
/// ```
fn add(first: i32, second: i32) -> i32 {
    first + second
}
```

Rust can compile and test examples inside documentation.

---

# 26. Embedded Rust and `no_std`

Bare-metal Rust can avoid the operating-system-oriented standard library.

```rust
#![no_std]
#![no_main]
```

| Item | Meaning |
|---|---|
| `std` | Full standard library, usually expects OS services |
| `core` | Fundamental types and operations without OS dependency |
| `alloc` | Heap-backed types when an allocator is provided |

## Common embedded ecosystem terms

| Component | Purpose |
|---|---|
| PAC | Register-level Peripheral Access Crate |
| HAL | Safer hardware abstraction for an MCU family |
| BSP | Support for a specific board |
| `embedded-hal` | Common traits for GPIO, SPI, I2C, delay, and other peripherals |
| `probe-rs` | Flashing and debugging toolset |
| `defmt` | Compact embedded logging |
| RTIC | Interrupt-oriented concurrency framework |
| Embassy | Async embedded executor and framework |

## Conceptual GPIO example

```rust
// Exact APIs depend on the selected MCU and HAL crate.
let mut led = pins.led.into_push_pull_output();
led.set_high()?;
```

## Raw register access

```rust
const REGISTER: *mut u32 = 0x4000_0000 as *mut u32;

unsafe {
    // Volatile access tells the compiler that this access is observable.
    core::ptr::write_volatile(REGISTER, 1);
    let value = core::ptr::read_volatile(REGISTER);
    let _ = value;
}
```

Prefer a PAC or HAL when available. Raw addresses require manual verification of address, width, alignment, access permissions, reset state, and hardware ordering.

## Embedded Rust vs Embedded C++

| Area | Rust | C++ |
|---|---|---|
| Memory safety | Strong in safe Rust | Depends on programming discipline and tools |
| Garbage collector | None required | None required |
| Vendor SDK support | Growing | Very mature |
| Toolchain certification | Developing | More established |
| Legacy integration | Strong through C FFI | Excellent with existing C/C++ |
| Build workflow | Cargo is standardized | CMake/Make/vendor tools vary |
| Low-level access | Possible through controlled unsafe code | Direct and unrestricted |

For automotive or certified products, evaluate compiler qualification, MCU support, debugger support, static analysis, RTOS integration, ISO 26262 process expectations, and existing AUTOSAR/vendor dependencies before selecting the language.

---

# 27. Rust and C++ FFI

Rust and C++ commonly communicate through a C-compatible API.

## Rust function exposed using C ABI

```rust
#[unsafe(no_mangle)]
pub extern "C" fn add(first: i32, second: i32) -> i32 {
    first + second
}
```

> Attribute syntax can depend on the Rust edition. The central idea is to export an unmangled symbol using the C calling convention.

## Important FFI rules

1. Clearly define who allocates and frees memory.
2. Do not let a Rust panic or C++ exception cross the boundary.
3. Prefer fixed-width C-compatible types.
4. Validate pointers, lengths, alignment, and nullability.
5. Document callback lifetime and thread rules.
6. Prefer opaque handles over exposing complex Rust/C++ objects.
7. Add boundary tests and sanitizers.

Tools such as `bindgen`, `cbindgen`, `cxx`, and `autocxx` can help generate bindings.

---

# 28. Complete Rust vs C++ Table

| Feature | Rust | C++ |
|---|---|---|
| Performance | Native machine code | Native machine code |
| Garbage collector | No | No |
| Basic cleanup | Ownership and `Drop` | RAII and destructors |
| Memory safety | Strong compile-time guarantees in safe code | Programmer, review, analysis, and testing |
| Default variable state | Immutable | Mutable |
| Non-copy assignment | Usually moves ownership | Usually copies an lvalue |
| Borrowing | Checked `&T` and `&mut T` | References/pointers without full borrow checking |
| Null handling | Usually `Option<T>` | Pointers, smart pointers, `std::optional<T>` |
| Recoverable errors | `Result<T, E>` | Exceptions, codes, `std::expected<T,E>` |
| Exceptions | No language exceptions | Supported |
| Enums with data | Native | Usually `std::variant` |
| Pattern matching | Exhaustive `match` | `switch`, `std::visit`, conditional logic |
| Interface/behavior | Traits | Abstract classes and concepts |
| Static polymorphism | Generics and traits | Templates and concepts |
| Dynamic polymorphism | `dyn Trait` | Virtual functions |
| Inheritance | No class implementation inheritance | Supported |
| Function overloading | Not directly supported | Supported |
| Closures | Ownership-aware closures | Lambdas with explicit/default captures |
| Smart pointers | `Box`, `Rc`, `Arc`, `Weak` | `unique_ptr`, `shared_ptr`, `weak_ptr` |
| Thread safety | Many data races rejected at compile time | Mainly programmer/tool responsibility |
| Unsafe operations | Explicit `unsafe` boundary | Generally available directly |
| Build tool | Cargo standard | CMake, Make, Meson, Bazel, vendor tools |
| Package manager | Cargo/crates.io | Conan, vcpkg, system/vendor packages |
| Formatting | `rustfmt` | ClangFormat and others |
| Linting | Clippy | Clang-Tidy, compiler warnings, analyzers |
| Unit testing | Built into Cargo workflow | Usually external framework |
| Embedded | `no_std`, PAC/HAL ecosystem | Very mature vendor and RTOS ecosystem |
| ABI | Rust ABI generally not stable | C++ ABI varies; C ABI commonly used |
| Learning challenge | Ownership, borrowing, lifetimes | Large language, undefined behavior, templates |

---

# 29. Learning Order

For a beginner with C++ and embedded experience, use this order:

## Stage 1: Basic syntax

1. Variables and `mut`
2. Scalar types, arrays, tuples, `String`, and `&str`
3. Functions, expressions, `if`, `loop`, `while`, and `for`
4. Structs, enums, and `match`

## Stage 2: Rust's safety model

1. Ownership
2. Move vs clone vs copy
3. Immutable borrowing
4. Mutable borrowing
5. Slices
6. Lifetimes

Do not rush this stage. Most later Rust features depend on it.

## Stage 3: Practical application code

1. `Option<T>`
2. `Result<T, E>` and `?`
3. Collections and iterators
4. Traits and generics
5. Modules and Cargo
6. Unit tests

## Stage 4: Advanced systems topics

1. `Box`, `Rc`, `Arc`, and `Weak`
2. Closures
3. Threads, channels, mutexes, `Send`, and `Sync`
4. Async programming
5. `unsafe` Rust
6. FFI
7. `no_std` and embedded HALs

## Beginner practice project

Create a small command-line sensor monitor:

- Define a `Sensor` struct.
- Store sensors in `Vec<Sensor>`.
- Return missing readings with `Option<f32>`.
- Return read failures with `Result<f32, SensorError>`.
- Implement a `Device` trait.
- Add unit tests.
- Later replace simulated readings with Linux I2C, SPI, or CAN input.

---

# 30. Interview Summary

## What is Rust's main feature?

Rust provides memory and thread safety without a garbage collector. It uses ownership, borrowing, lifetimes, and the type system to prevent many errors at compile time.

## What is ownership?

Ownership identifies which variable is responsible for a value. When the owner leaves scope, Rust automatically cleans up the value.

## What is borrowing?

Borrowing lets code temporarily access a value without taking ownership. `&T` is an immutable borrow and `&mut T` is an exclusive mutable borrow.

## What is a lifetime?

A lifetime describes the validity relationship of references. It helps Rust prevent dangling references. A lifetime does not keep an object alive.

## Move vs clone vs copy

- Move transfers ownership.
- Clone explicitly duplicates data.
- Copy implicitly duplicates suitable simple values.

## `Option` vs `Result`

- `Option<T>` means a value may be present or absent.
- `Result<T, E>` means an operation succeeds with `T` or fails with `E`.

## Trait vs C++ interface

A Rust trait defines behavior. With generics it resembles a C++ concept; with `dyn Trait` it resembles an abstract interface using virtual dispatch.

## Does Rust completely eliminate unsafe code?

No. Hardware access, raw pointers, FFI, and some low-level abstractions may need `unsafe`. Rust makes the unchecked boundary explicit and allows safe APIs to be built around it.

## Is Rust always better than C++?

No. Rust has stronger default safety and standardized tooling. C++ has broader legacy, vendor, framework, and certification support. The right language depends on the target, product constraints, toolchain, team, and existing code base.

---

# Final Takeaway

```text
Rust ownership     -> decides who owns and releases a value
Rust borrowing     -> provides temporary access without ownership transfer
Rust lifetimes     -> prove that references remain valid
Option<T>          -> represents a value that may be missing
Result<T, E>       -> represents success or failure
Traits             -> define reusable behavior
Cargo              -> builds, tests, formats, lints, and manages dependencies
unsafe             -> marks operations requiring manual safety proof
no_std             -> supports bare-metal and embedded environments
```

> **Rust's main advantage:** C/C++-level control and performance with stronger compile-time safety.
>
> **C++'s main advantage:** ecosystem maturity, existing code, vendor support, certified tools, and broad industry adoption.
