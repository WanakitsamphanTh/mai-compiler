# Overview
Mai language is a general purpose programming language that uses regional memory management and ownership semantics to ensure memory safety.

# Syntax
Mai language aims for minimal functional-like procedural syntax.

# Objects
There are two kinds of objects in Mai: `free` and `bound`. Free object types can be use multiple of time without calling `drop` while bound object types are linear, they must be used exactly once and must explicitly be dropped.
Objects can be defined with keyword `data`. The following code shows a free and bound enum (sum) type.
```
data TokenKind free = Add + Sub + Mul + Div     // free
data Literal := Int(i64) + String(string)       // bound
```
The following code shows a free and bound data.
```
data Token free {
    kind: TokenKind
    pos: usize
    line: usize
}
data LiteralValue {
    hash: u64
    literal: Literal
}
```
The following code shows a free union. Union is a shared storage of multiple types without discriminator. Each variant cannot be a bound type.
```
data Value union = Int64(i64) + F64(f64)
```

# Classes
Classes, unlike Java or C++, are a set of implementations a type needs to fultill for ad-hoc polymorphism, akin to Haskell typeclasses, Rust trait, or interface in general.
```
class Eval {
    fn eval(self) -> i64            // abstract method
    fn debug_result(self) {         // provided method
        println(self.eval())
    }
}
```

# Generics
Generics are declared with `<...>` following the declaration keywords. Instantiation in non-expression context uses the same symbol while in expression context, generic must be preceded by a dot `::`
```
data<T,'r> vector {
    len: usize
    cap: usize
    buf: Maybe<[&'r own]MaybeUninit<T>>
}
let vec = vector::<i64, 'heap>::new()
```
A generic types cannot inherit bound/free property from their type parameters.
```
data<T> Maybe free(T) = Nil + Some(T)
```

# References
There are roughly two kinds of references: temporary and escape references. `&` and `&mut` are temporary, they can be assigned to a variable on stack or passed as function arguments but cannot stored in another objects. `&'strong` `&'weak` `&'a own` and their `mut` variations are escape references. Escape references can be stored in the same or an inner region in which the object is allocated.
| reference | resource | multiplicity | type |
| --- | --- | --- | --- |
| & | local | free | temporary |
| &own | global heap | bound linear | escape |
| &own 'r | regional | bound depend on target type | escape |
| &uninit own | global heap | bound linear | escape |
| &uninit own 'r| regional | bound affine | escape |
| &strong | global heap | bound linear (with explicit copy) | escape |
| &weak | global heap | bound linear (with explicit copy) | escape |
| &strong 'r | global heap | free if non-linear type (with explicit copy) | escape |
| &weak 'r | global heap | free if non-linear type (with explicit copy) | escape |
| &static | static memory | free | escape |
| &raw (unsafe) | unrestricted | free | escape |

# Region
Region parameters in generic parameters are preceded with an apostrophy.

# Contract
A function can establish invariants with `precon` and `postcon`n keyword following the function signature. A contract is mandatory by default but programmer can make one removable in the released version with "?" following the keyword.
contracts can be evaluated at either compile-time, which raised compilation error, or runtime which results in panic. `precon` is evaluated immediately before a function begins. `postcon` is evaluated immediately before returning to the caller and after the return value is established.
Cantract violation in constant-foldable non-constant expressions will become runtime panic by default unless compiled with `-force-comptime-panic`
```
fn f(x: i32) i32 
    precon?(x > 0)              // removed runtime check in released version
    precon(x != 100)            // mandatory runtime check
    = x / 100
```

# Defer
A scope can have any number of deferred statements to ensure no resource leaks and deduplicate resource cleanup in every branche. Deferred statements will be run in reversed order when the execution reached the scope end.
```
region r {
    for x in arr {
        obj := new 'r own Obj{x}
        defer drop(obj)
        do_something(&obj)
    }
}
```
# Tail expression
A block can have a tail expression preceded by an operator `=` to return value to the outer scope. This is like tail-expression in Rust.
```
x := if y == 0 { =0 } else { =-y }
```

# SOA data
A data type with `[[soa]]` attributes will become struct of array in slice or array.
```
[[soa]]
data Position {
    x: f64
    y: f64
    z: f64
}
let x: [64]Position
/* 
    equivalent to
    data 64_Position {
        x: [64]f64
        y: [64]f64
        z: [64]f64
    }
*/
```

# Pattern matching

# special syntax for `return`, `break` and `continue`
`break` statement may return value and be assigned to a variable when breaking from an unconditional `loop` iteration.
```
let x = loop {
    let x = f()
    break x
}
```
`return`, `break` and `continue` may have a tailed if as condition which is equivalent.
```
let x = loop {
    let x = random()
    break x if x < 0
}
// equivalent to
let x = loop {
    let x = random()
    if x < 0 {
        break x
    }
}
```
Since if statements are also expressions in Mai, return values in these positions can only be formulaic (not `if`, `loop`, `while`, `for`) to avoid parsing ambiguity.

# Keyword 
```
// declaration
fn, data, impl, import, use, let, const
free, union, postcon, precon, region

// ownership
'heap, weak, strong, own, raw, uninit, mut,

// scope
unsafe,
if, else, for, while, loop, continue, return, match

// type
i8, i16, i32, i64, u8, u16, u32, u64, f32, f64

// literal
true, false

```

# Features

- Effect (?)
- Linear/Affine type system
- Regional Memory Management
- labelled loop, break, continue
- conditional break, continue
- Stack by default, Explicit built-in unique pointers/ARC pointers via reference semantics
- SOA support
- function contract
- unsafe
- pattern matching  