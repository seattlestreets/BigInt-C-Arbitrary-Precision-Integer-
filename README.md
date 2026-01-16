# BigInt-C-Arbitrary-Precision-Integer-

This project implements a custom arbitrary-precision integer (BigInt) class in C++ without using external big number libraries.
It supports signed integers of unlimited size and implements efficient arithmetic, including Karatsuba multiplication and modular exponentiation.

The program also contains an extensive test suite in main() that validates correctness across edge cases and large numbers.

Features
- Arbitrary-precision signed integers
 - Base 10⁹ internal representation
 - Supported operations:
  Addition, subtraction, Multiplication (Karatsuba algorithm), Division and modulo, Comparisons (<, >, ==, !=, <=, >=), Power (pow), Modular exponentiation (pow_mod, RSA-style)
 - Conversion from: long long, std::string
 - Safe conversion to int (throws on overflow)
 - Extensive runtime tests and validation

Requirements

- C++17 or newer
- A standard-compliant compiler

Compilation

- Use g++: g++ -std=c++17 -O2 -Wall -Wextra result.cpp -o bigint
- Or with clang++: clang++ -std=c++17 -O2 -Wall -Wextra result.cpp -o bigint
