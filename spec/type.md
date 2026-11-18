# Type
There are primitive types (or value types) and object types (or reference type) in Mai. 

# Primitive types
Primitives types include signed 8-, 16-, 32-, 64-bit integer and their unsigned counterparts, 32- and 64-bit floats, and boolean.

# Reference types
Reference types are objects that live in the heap and only be used in the program via reference.
Native reference types include string, array, box, and closure.


fn main() -> int {
    let p: Person = Person.new("name");
    print(p.name);
    return 0;
}