
# Programmering B Eksamensprojekt - Programmeringssprog

A simple programming language that operates on 64-bit longs, with acompying interpreter and x86-64 compiler.

## Usage

Simply build using CMake and run:

```
$ mkdir ./build
$ cd ./build
$ cmake ..
$ cmake --build .
$ ./CLI/aloe.exe run ./../examples/digits.alo
```

NOTE: This has only been tested for Windows 11!

## Syntax

Look into [examples](./examples/) or use the following EBNF-syntax:

```enbf
result = { function }

function = "function" identifier "(" [ {identifier ","} identifier ] ")" block

block = "{" { statement ";"} [last-statement ";"] "}" |
        (statement | last-statement) ";"

statement = "if" expression block ["else" block] |
            "let" identifier "=" expression |
            identifier "=" expression |
            identifier "(" [ {expression ","} expression ] ")"

last-statement = "return" expression

expression = [unary-operator] simple-expression { binary-operator expression }

simple-expression = digit, {digit} |
                    identifier |
                    identifier "(" [ {expression ","} expression ] ")" |
                    "(" expression ")"

identifier = letter, { letter | digit }

binary-operator = "==" | "!=" | "+" | "-" | "*" | "/" | "<"  | "<=" | ">" | ">="
unary-operator = "-"

letter = "A" | "B" | "C" | "D" | "E" | "F" | "G"
       | "H" | "I" | "J" | "K" | "L" | "M" | "N"
       | "O" | "P" | "Q" | "R" | "S" | "T" | "U"
       | "V" | "W" | "X" | "Y" | "Z" | "a" | "b"
       | "c" | "d" | "e" | "f" | "g" | "h" | "i"
       | "j" | "k" | "l" | "m" | "n" | "o" | "p"
       | "q" | "r" | "s" | "t" | "u" | "v" | "w"
       | "x" | "y" | "z" ;

digit = "0" | "1" | "2" | "3" | "4" | "5" | "6" | "7" | "8" | "9" ;
```

## Contributing

This is for a school project and is not open for contributions.

## License

This project is licensed under the MIT License - see the [LICENSE](./LICENSE) file for details.

