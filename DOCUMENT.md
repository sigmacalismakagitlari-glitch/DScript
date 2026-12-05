# DScript (`.ds`) — Complete Language & VM Reference (v0.7)

**DScript** is a C++ Bytecode Virtual Machine and interpreted scripting language built for fast console automation, keyboard-driven tools, file management, math calculations, and lightweight terminal games.

---

## Table of Contents

1. [Getting Started, Execution Modes & Compilation](#1-getting-started-execution-modes--compilation)
2. [Lexical Rules, Comments & Data Types](#2-lexical-rules-comments--data-types)
3. [Variables, Operators & Precedence](#3-variables-operators--precedence)
4. [Console Input, Output & Terminal Control](#4-console-input-output--terminal-control)
5. [Lists, Indexing & Length Inspection](#5-lists-indexing--length-inspection)
6. [Control Flow, Loops & Termination](#6-control-flow-loops--termination)
7. [User-Defined Functions (`func`, `run`, `return`)](#7-user-defined-functions-func-run-return)
8. [Random Numbers & Real-Time Keyboard Input](#8-random-numbers--real-time-keyboard-input)
9. [Libraries (`#add`), File I/O & System Operations](#9-libraries-add-file-io--system-operations)
10. [Quick Reference & Common Error Messages](#10-quick-reference--common-error-messages)
11. [Complete End-to-End Programs](#11-complete-end-to-end-programs)

---

## 1. Getting Started, Execution Modes & Compilation

### 1.1 Running `.ds` Scripts & Interactive REPL Mode

DScript supports two execution modes:

#### A) Script File Mode
Scripts **must** have the `.ds` extension. Passing any other extension (e.g., `.txt`) fails immediately.
```bash
ds.exe app.ds
```
- On Windows, console input and output are automatically switched to **UTF-8 (`CP_UTF8` / `65001`)**, so Turkish and Unicode characters display properly.
- When a script finishes (or throws an error), the VM resets the console color back to default.
- If the script defines `kill = false` (or `kill = 0`), the console pauses and prints `Kapatmak icin herhangi bir tusa basin...` before closing.

#### B) Interactive REPL Mode
Launch the executable with no arguments to enter the interactive prompt:
```bash
ds.exe
```
```text
DScript VM v0.7 (.ds) [C++ Bytecode VM] (Cikmak icin 'exit')
>>> x = 10
>>> write(x * 2)
20
>>> exit
```
- Variables, defined functions (`func`), and enabled `#add` libraries persist across lines during the same REPL session.
- Calling `kill()` in REPL stops execution of the current line/block and returns cleanly to the `>>>` prompt.
- Type `exit` on a line by itself to quit the REPL.

---

### 1.2 Compiling `ds.cpp` with an Application Icon (Windows / Linux / macOS)

#### Windows (MinGW-w64) with `.ico` Icon
1. Place `ikon.ico` in the same folder as `ds.cpp`.
2. Create a Windows resource script named `ikon.rc`:
   ```rc
   1 ICON "ikon.ico"
   ```
3. Compile the resource file into an object file using `windres`:
   ```bat
   windres ikon.rc -O coff -o ikon.o
   ```
4. Compile and link with **g++** (recommended, static build so no external MinGW DLLs are needed):
   ```bat
   g++ -std=c++17 -O2 -static -static-libgcc -static-libstdc++ ds.cpp ikon.o -o ds.exe -lshell32 -ladvapi32
   ```
   Or using **gcc**:
   ```bat
   gcc -std=c++17 -O2 -static ds.cpp ikon.o -o ds.exe -lstdc++ -lshell32 -ladvapi32 -lpthread
   ```
   - `-lshell32`: Required for `ShellExecuteW` (`opf[]` and `#add sudo` UAC elevation).
   - `-ladvapi32`: Required for Windows admin token verification (`CheckTokenMembership`).
   - `-static -static-libgcc -static-libstdc++`: Produces a standalone `ds.exe` that runs on any Windows PC.

#### Linux / macOS
```bash
g++ -std=c++17 -O2 ds.cpp -o ds -lpthread
```

---

## 2. Lexical Rules, Comments & Data Types

### 2.1 Comments, Newlines & Case Sensitivity

- **Statement Separation:** Statements are separated by newlines (`\n`). Semicolons are **not** used.
- **Comments:** Anything after `#` to the end of the line is ignored, **except** `#add ...` directives.
  ```text
  # Full line comment
  x = 5   # Inline comment
  ```
- **Case Sensitivity:**
  - Keywords (`if`, `elif`, `else`, `while`, `repeat`, `func`, `run`, `return`, `true`, `false`, `and`, `or`), variable names, and function names are **case-sensitive**.
  - Color names in `color(...)` and key names in `key(...)` are **case-insensitive** (`"RED"` == `"red"`, `key(W)` == `key(w)`).
- **VM Limits:**
  - Maximum arguments per function call: `255`.
  - Maximum bytecode jump / loop body size: `65,535` bytes.
  - Maximum user-defined functions: `65,535`.

---

### 2.2 Data Types & Escape Sequences

| Type | Internal Representation | Examples | Notes |
| :--- | :--- | :--- | :--- |
| **Number** | `double` (64-bit float) | `0`, `-42`, `3.1415` | Printed using `%.15g` formatting (e.g., `5.0` displays as `5`). |
| **String** | UTF-8 `std::string` | `"hello"`, `"a\nb"` | Enclosed in double quotes `"..."`. Single quotes are not used. |
| **Boolean** | `bool` | `true`, `false` | Returned by comparisons, logical ops, `key(k)`, file ops. |
| **List** | `std::vector<Value>` | `[1, 2, 3]`, `[a, b]` | **1-based indexing**. Can contain mixed types and nested lists. |
| **Null** | `null` | *(internal)* | Returned by commands with no value (`write`, `clear`, `sleep`) or bare `return`. |

#### String Escape Sequences
| Sequence | Output |
| :--- | :--- |
| `\n` | Newline |
| `\t` | Horizontal tab |
| `\"` | Double quote (`"`) |
| `\\` | Backslash (`\`) |

> An unclosed string quote throws `Kapatilmamis metin (string)!`.

#### Truthiness Rules (Used in `if`, `elif`, `while`, `!`, `and`, `or`)
| Value | Evaluates To |
| :--- | :--- |
| `true` / `false` | `true` / `false` |
| Number `0` | `false` |
| Any non-zero Number (`1`, `-3.5`) | `true` |
| Empty String `""` | `false` |
| Non-empty String (`"abc"`, `"0"`) | `true` |
| Empty List `[]` | `false` |
| Non-empty List (`[0]`, `[false]`) | `true` |
| `null` | `false` |

---

## 3. Variables, Operators & Precedence

### 3.1 Variable Declaration, Naming & Special `kill` Variable

Variables are created on first assignment and live in global scope:
```text
player = "Ali"
hp = 100
speed = 2.5
alive = true
```

- **Allowed Identifier Characters:** Letters (`a-z`, `A-Z`), digits (`0-9`, cannot be first character), underscore `_`, and UTF-8 multi-byte characters (such as `ç`, `ğ`, `ı`, `ö`, `ş`, `ü`).
- **Undefined Variables:** Reading an undefined variable outside list literals / special argument positions throws `Tanimsiz degisken '<name>'`.
- **Reserved Names:** `rand` and `rand1` through `rand65535` are reserved and cannot be used as variable or function names.
- **Special Variable `kill`:**
  - Setting `kill = false` or `kill = 0` keeps the terminal open after script execution (waiting for any key press before closing).
  - Note: This does **not** conflict with the `kill()` function—`kill` without parentheses is the variable, and `kill()` with parentheses stops execution immediately.

---

### 3.2 Arithmetic, Unary & Concatenation Operators

#### Arithmetic Operators
| Operator | Operation | Type Rules | Example |
| :--- | :--- | :--- | :--- |
| `+` | Addition or String Concatenation | Number + Number → Number; if either side is String → String | `10 + 5` → `15`, `"Score: " + 10` → `"Score: 10"` |
| `-` | Subtraction | Number − Number → Number | `10 - 3` → `7` |
| `*` | Multiplication | Number × Number → Number | `4 * 2.5` → `10` |
| `/` | Division | Number ÷ Number → Number (error if divisor is `0`) | `10 / 4` → `2.5` |

#### Unary Operators
| Operator | Operation | Type Rules | Example |
| :--- | :--- | :--- | :--- |
| `-x` | Numeric negation | Number only | `-(5 + 2)` → `-7` |
| `+x` | Unary plus | Number only | `+42` → `42` |
| `!x` | Logical NOT | Any type (uses truthiness) → Boolean | `!true` → `false`, `!0` → `true` |

#### Implicit Concatenation (Juxtaposition)
Adjacent values separated by spaces are automatically converted to strings and joined together:
```text
name = "Ayse"
pts = 95
msg = "Student: " name " | Score: " pts
write(msg)    # Student: Ayse | Score: 95
```
Works when the next token is a string, number, `true`/`false`, variable, `run(...)`, or `(...)`.

---

### 3.3 Comparison & Logical Operators

#### Comparison Operators (Return `bool`)
| Operator | Meaning | Type Rules & Notes |
| :--- | :--- | :--- |
| `==` or `=` | Equal to | Strict type check: `1 == "1"` is `false`, `true == 1` is `false`. Lists compare element-by-element recursively. Inside expressions/conditions, single `=` acts as `==`. |
| `!=` | Not equal to | Inverse of `==`. Different types always return `true`. |
| `<` | Less than | Both operands must be Numbers, or both Strings (lexicographical). |
| `>` | Greater than | Both operands must be Numbers, or both Strings. |
| `<=` | Less than or equal | Both operands must be Numbers, or both Strings. |
| `>=` | Greater than or equal | Both operands must be Numbers, or both Strings. |

#### Logical Operators (Short-Circuit, Return `bool`)
| Operator | Meaning | Behavior |
| :--- | :--- | :--- |
| `and` / `&&` | Logical AND | Evaluates left; if falsy, skips right and returns `false`. Otherwise returns truthiness of right as `bool`. |
| `or` / `||` | Logical OR | Evaluates left; if truthy, skips right and returns `true`. Otherwise returns truthiness of right as `bool`. |

---

### 3.4 Operator Precedence (Highest to Lowest)

| Priority | Category | Operators |
| :---: | :--- | :--- |
| 1 (Highest) | Grouping / Primary | `(...)`, literals, calls, `run(...)` |
| 2 | Indexing | `expr[i]`, `expr[]` |
| 3 | Unary | `+`, `-`, `!` |
| 4 | Multiplicative | `*`, `/` |
| 5 | Additive | `+`, `-` |
| 6 | Comparison | `==`, `=`, `!=`, `<`, `>`, `<=`, `>=` |
| 7 | Logical AND | `and`, `&&` |
| 8 | Logical OR | `or`, `||` |
| 9 (Lowest) | Implicit Concatenation | `<expr> <expr>` |

---

## 4. Console Input, Output & Terminal Control

### 4.1 `write(...)`

- **Syntax:** `write(expr1, expr2, ...)` (0 to 255 arguments)
- **Returns:** `null`
- **Behavior:** Converts each argument to string, prints them separated by a single space, appends a newline `\n`, and flushes stdout immediately.
  - Lists format their elements space-separated (`[1, 2, 3]` prints as `1 2 3`).
  - Calling `write()` with 0 arguments prints an empty blank line.

```text
write("Loading...", 100, "%")
write()
nums = [10, 20, 30]
write("List:", nums)
```

---

### 4.2 `a(...)` — Read User Input

- **Syntax:** `a()` or `a(prompt_expr1, ...)`
- **Returns:** Automatically typed `Value` (`bool`, `num`, or `str`)
- **Behavior:**
  - If called with arguments, prints them space-separated followed by `" > "` (e.g., `Name > `).
  - If called with 0 arguments, prints `"> "`.
  - Reads one line from `stdin`, trims leading/trailing whitespace, and parses:
    1. `"true"` → `true` (`Boolean`)
    2. `"false"` → `false` (`Boolean`)
    3. Valid number (`"42"`, `"-3.5"`) → `Number`
    4. Anything else (or empty line `""`) → `String`

```text
username = a("Username")
pin = a("PIN code")
write("Welcome", username, "| PIN numeric check:", pin + 1)
```

---

### 4.3 `color(...)` — Set Console Foreground Color

- **Syntax:** `color(color_name_string)`
- **Parameters:** `color_name_string` — Must evaluate to a `String` (case-insensitive).
- **Returns:** `null`
- **Supported Colors (English & Turkish aliases):**

| Group | Accepted Strings |
| :--- | :--- |
| Default | `"reset"`, `"default"`, `"normal"`, `"varsayilan"` |
| Red | `"red"`, `"kirmizi"` |
| Green | `"green"`, `"yesil"` |
| Blue | `"blue"`, `"mavi"` |
| Yellow | `"yellow"`, `"sari"` |
| Purple / Magenta | `"purple"`, `"magenta"`, `"mor"` |
| Cyan | `"cyan"`, `"turkuaz"` |
| White | `"white"`, `"beyaz"` |
| Gray | `"gray"`, `"grey"`, `"gri"` |

- **Errors:** Passing a non-string or an unrecognized color name throws a runtime error (`Bilinmeyen renk '...'`).
- **Auto-Reset:** Colors are automatically reset when the script exits or throws an error.

```text
color("yellow")
write("[WARNING] Low disk space!")
color("reset")
```

---

### 4.4 `clear()` — Clear Console Screen

- **Syntax:** `clear()`
- **Parameters:** None (passing arguments throws `clear() arguman almaz!`).
- **Returns:** `null`
- **Behavior:**
  - **Windows:** Uses the Win32 Console API (`FillConsoleOutputCharacterA`, `FillConsoleOutputAttribute`, `SetConsoleCursorPosition`) to wipe the screen buffer cleanly without spawning an external process, preserving the current `color(...)` attributes and resetting cursor position to `(0, 0)`. Falls back to ANSI `\033[2J\033[H` if stdout is not a console handle.
  - **Linux / macOS:** Outputs ANSI escape sequence `\033[2J\033[H` and flushes stdout.

```text
color("cyan")
clear()
write("Screen cleared cleanly!")
```

---

### 4.5 `sleep(ms)` — Pause Execution

- **Syntax:** `sleep(ms)`
- **Parameters:** `ms` — Number (milliseconds). Non-numeric values throw `sleep() sadece sayi (milisaniye) kabul eder!`.
- **Returns:** `null`
- **Behavior:** Sleeps the current thread for `static_cast<long long>(ms)` milliseconds. If `ms <= 0`, returns immediately without sleeping.

```text
i = 3
while (i > 0) {
    clear()
    write("Starting in:", i)
    sleep(1000)
    i = i - 1
}
write("GO!")
```

---

## 5. Lists, Indexing & Length Inspection

### 5.1 Creating Lists & 1-Based Indexing

- **Creation Syntax:**
  - Single-line: `arr = [10, 20, "thirty", true]`
  - Multi-line:
    ```text
    menu = [
        "Start",
        "Options",
        "Exit"
    ]
    ```
  - Empty list: `empty = []`
  - **Bare Identifier Convenience:** Inside `[...]`, undefined identifiers automatically turn into strings (`VAR_OR_STR`). If an identifier matches an existing variable, its value is used instead!
    ```text
    elma = [kabuk, cekirdek, sap]   # ["kabuk", "cekirdek", "sap"]
    x = 99
    mix = [x, bilinmeyen]           # [99, "bilinmeyen"]
    ```

- **Indexing Syntax (`list[index]` and `list[]`):**
  - Lists are **1-based**: `elma[1]` is the first item, `elma[3]` is the third item.
  - `elma[]` (empty brackets) evaluates to the list itself.
  - **Errors:**
    - Non-integer index (`1.5`, `"a"`) → `Liste indeksi tam sayi olmalidir!`
    - Index `< 1` or `> length` → `Liste indeksi sinir disi!`
    - Indexing a non-list (e.g., a number or string) → `Sadece listeler indekslenebilir!`

```text
elma = [kabuk, cekirdek, sap]
write(elma[1])     # kabuk
write(elma[2])     # cekirdek
write(elma[])      # kabuk cekirdek sap
```

---

### 5.2 `add(...)` and `del(...)` — Mutating Lists

Both functions mutate the target list variable **in place** and return `null`. Two call styles are supported:

#### `add` — Append Element to End
- **Syntax:**
  - `add(list_name, value)`
  - `add([list_name] value)` or `add([list_name], value)`
- **Errors:** Throws if `list_name` is undefined, reserved (`rand*`), or not a `List`.

```text
tasks = []
add(tasks, "Wake up")
add([tasks] "Code")
add([tasks], "Test")
write(tasks)   # Wake up Code Test
```

#### `del` — Remove Element by 1-Based Index
- **Syntax:**
  - `del(list_name, index)`
  - `del([list_name] index)` or `del([list_name], index)`
- **Errors:** Throws if `list_name` is undefined or not a `List`, if `index` is not a whole number, or if `index < 1` or `index > size`.

```text
del(tasks, 2)      # Removes "Code"
del([tasks] 1)     # Removes "Wake up"
write(tasks)       # Test
```

---

### 5.3 `len(...)` and `length(...)` — Measure List or String Length

- **Syntax:** `len(expr)` or `length(expr)` (exact aliases, 1 argument required)
- **Returns:** `Number`
  - For a **List:** Returns the number of elements (`list.size()`).
  - For a **String:** Returns the **UTF-8 character count** (multi-byte Turkish characters like `ç`, `ş`, `ğ`, `ü`, `ö`, `ı` count as `1` character each).
- **Errors:** Passing a Number, Boolean, or Null throws `len()/length() sadece liste veya metin kabul eder!`.

```text
elma = [kabuk, cekirdek, sap]

write(length(elma[]))    # 3 (3 items in list)
write(len(elma))         # 3
write(length(elma[1]))   # 5 ("kabuk" has 5 letters)
write(length(elma[2]))   # 8 ("cekirdek" has 8 letters)
write(len("İstanbul"))   # 8 (UTF-8 aware)
```

---

## 6. Control Flow, Loops & Termination

### 6.1 `if`, `elif`, `else` & `else if`

- **Condition Brackets:** Both `(...)` and `[...]` are accepted around conditions in `if` and `elif`. Inside conditions, `=` behaves as `==`.
- **Supported Forms:**
  1. Standard `if ... elif ... else`:
     ```text
     temp = 22
     if (temp >= 30) {
         write("Hot")
     } elif (temp >= 20) {
         write("Warm")
     } elif (temp >= 10) {
         write("Cool")
     } else {
         write("Cold")
     }
     ```
  2. `else if` chaining:
     ```text
     if (a == 1) {
         write("One")
     } else if (a == 2) {
         write("Two")
     } else {
         write("Other")
     }
     ```
  3. Square-bracket condition:
     ```text
     if [key(w) = true] {
         write("w")
     }
     ```
  4. Single-brace inline `else`:
     ```text
     if (ok) {
         write("Yes")
     else
         write("No")
     }
     ```

---

### 6.2 `while` Loop

- **Syntax:** `while (cond) { ... }` or `while [cond] { ... }`
- **Behavior:** Evaluates `cond` before every iteration. Repeats while `cond` is truthy.

```text
count = 1
while (count <= 5) {
    write("Tick:", count)
    count = count + 1
}
```

---

### 6.3 `repeat` Loop

- **Syntax:** `repeat (count) { ... }` or `repeat [count] { ... }`
- **Behavior:**
  - Evaluates `count` **once** before entering the loop.
  - Truncates `count` to an integer (`long long`). If `count <= 0`, the loop body is skipped completely.
  - Supports nested `repeat` loops using an internal counter stack.
- **Errors:** Non-numeric `count` throws `repeat() sadece sayi kabul eder!`.

```text
repeat (3) {
    repeat (2) {
        write("Nested!")
    }
}
```

---

### 6.4 `kill()` — Immediate Program Termination

- **Syntax:** `kill()` (0 arguments)
- **Behavior:** Emits `OP_HALT` and immediately terminates script execution across all active `if`, `while`, `repeat`, and `func` frames.
  - In script mode, the program exits right there (if `kill = false` was previously set, it still pauses for a key press on exit).
  - In REPL mode, halts the current command/block and returns to `>>>`.
- **Errors:** Passing arguments throws `kill() arguman almaz!`.

```text
repeat (100) {
    ans = a("Type stop to quit")
    if (ans == "stop") {
        write("Stopping early.")
        kill()
    }
}
```

---

## 7. User-Defined Functions (`func`, `run`, `return`)

### 7.1 Defining Functions with `func`

Functions are compiled into separate bytecode chunks and registered at runtime when the `func` definition executes. Functions persist across lines in REPL mode.

#### Supported Definition Forms
1. **Parenthesized name (no parameters):**
   ```text
   func(abc) {
       write("abc")
   }
   ```
2. **Parenthesized name with parameters:**
   ```text
   func(add_two, x, y) {
       return x + y
   }
   ```
3. **Standard function header:**
   ```text
   func greet(name) {
       write("Hello,", name)
   }
   ```

- **Restrictions:** `rand` and `randN` cannot be used as function names.

---

### 7.2 Calling Functions (`run`) and Returning Values (`return`)

- **Call Syntax:**
  - `run(func_name)`
  - `run(func_name, arg1, arg2, ...)`
- **Return Syntax:**
  - `return expr` — Exits the current `func` and evaluates to `expr`.
  - `return` — Exits the current `func` and returns `null`.
  - Reaching `}` without `return` automatically returns `null`.
- **Scoping & Recursion:**
  - Parameter variables are saved before the call and restored when the function returns (via RAII `ParamGuard`), so **recursion works safely** without overwriting caller parameter values!
  - Any other variables read or modified inside a `func` share the global scope.
  - `return` outside a `func` block throws `'return' sadece func blogu icinde kullanilabilir!`.
  - Calling an undefined function throws `Tanimsiz fonksiyon '<name>'`.
  - Passing the wrong number of arguments throws `'<name>' fonksiyonu N arguman bekler!`.

**Recursion Example (Factorial):**
```text
func(fact, n) {
    if (n <= 1) {
        return 1
    }
    return n * run(fact, n - 1)
}

write("5! =", run(fact, 5))   # 120
```

---

## 8. Random Numbers & Real-Time Keyboard Input

### 8.1 `rand(min, max)` & `randN(min, max)`

- **Engine:** Seeded `std::mt19937` combining `std::random_device` and high-resolution clock timestamp.
- **Parameters:** Two numeric expressions (`min`, `max`). Cast to `long long` integers; if `min > max`, they are automatically swapped.
- **Variants:**
  - `rand(min, max)` → Returns **one** random integer in `[min, max]`.
  - `randN(min, max)` (`1 <= N <= 65535`, e.g., `rand5(1, 100)`) → Returns a **List** of `N` random integers.
- **Errors:**
  - Argument count != 2 → `rand(min, max) 2 sayi bekler!`
  - Non-numeric arguments → `rand sadece sayi araligi kabul eder!`
  - Invalid `N` (`0` or `> 65535`) → `Gecersiz rand sayisi!`

```text
roll = rand(1, 6)
hand = rand5(1, 52)
write("Roll:", roll)
write("5 cards:", hand)
write("First card:", hand[1])
```

---

### 8.2 `key(...)` and `key()`

#### Mode 1: Non-Blocking Key State (`key(key_name)`)
- **Syntax:** `key(w)` or `key("w")`
- **Returns:** `Boolean` (`true` if currently pressed, `false` otherwise).
- **Bare Identifier Convenience:** If the argument is an unquoted identifier (like `key(w)` or `key(space)`), it uses the variable's value if defined, otherwise treats it as the literal string `"w"` / `"space"`.
- **Platform Implementation:**
  - **Windows:** Uses `GetAsyncKeyState(vk) & 0x8000` (detects held keys instantaneously without blocking or consuming input buffer).
  - **Linux/macOS:** Uses non-blocking `termios` + `select`.

#### Mode 2: Blocking Key Wait (`key()`)
- **Syntax:** `key()` (0 arguments)
- **Returns:** Lowercase `String` of the pressed key (`"a"`, `"enter"`, `"space"`, `"esc"`, `"up"`, `"down"`, `"left"`, `"right"`, `"tab"`, `"backspace"`).
- **Platform Implementation:** `_getch()` on Windows (handles extended arrow scan codes), blocking `termios` read on Linux/macOS.

#### Supported Key Names (Case-Insensitive)
| Key | Accepted Strings |
| :--- | :--- |
| Letters | `"a"` through `"z"` |
| Digits | `"0"` through `"9"` |
| Spacebar | `"space"`, `"bosluk"`, `" "` |
| Enter | `"enter"`, `"return"` |
| Escape | `"esc"`, `"escape"` |
| Backspace | `"backspace"`, `"sil"` |
| Tab | `"tab"` |
| Modifiers | `"shift"`, `"ctrl"`, `"control"`, `"alt"` |
| Arrow Keys | `"up"`, `"yukari"`, `"down"`, `"asagi"`, `"left"`, `"sol"`, `"right"`, `"sag"` |
| Function Keys | `"f1"` through `"f12"` |
| Punctuation | `"-"`, `"+"`, `"."`, `","` |

- **Errors:** Unknown key name on Windows throws `Bilinmeyen tus '...'`. More than 1 argument throws `key() en fazla 1 tus adi bekler!`.

---

## 9. Libraries (`#add`), File I/O & System Operations

### 9.1 `#add` Directive Rules

Directives enable optional libraries or elevated privileges. They are written without a space between `#` and `add`:
```text
#add math+
#add frafw
#add sudo
```
- Unknown directives throw `Bilinmeyen kutuphane '#add <name>'`.
- Missing `#add` before using a library function produces a clear compile-time reminder (e.g., `sqrt() kullanmak icin '#add math+' eklemelisiniz!`).

---

### 9.2 Math Library (`#add math+`)

Enabled via `#add math+` (alias `#add math`).

| Function | Args | Description & Rules | Example | Output |
| :--- | :--- | :--- | :--- | :--- |
| `sqrt(x)` | 1 Number | Square root. Throws if `x < 0`. | `sqrt(49)` | `7` |
| `abs(x)` | 1 Number | Absolute value (`\|x\|`). | `abs(-42.5)` | `42.5` |
| `floor(x)` | 1 Number | Largest integer `<= x`. | `floor(3.9)` | `3` |
| `ceil(x)` | 1 Number | Smallest integer `>= x`. | `ceil(3.1)` | `4` |
| `round(x)` | 1 Number | Nearest integer (half away from zero). | `round(3.5)` | `4` |
| `pow(b, e)` | 2 Numbers | Exponentiation (`b^e`). | `pow(2, 10)` | `1024` |

```text
#add math+

a = 3
b = 4
hyp = sqrt(pow(a, 2) + pow(b, 2))
write("Hypotenuse:", hyp)   # 5
```

---

### 9.3 File Operations Library (`#add frafw`)

Enabled via `#add frafw`. All four file commands accept **both `[...]` and `(...)`**.
For the **first argument (file path)**:
- Quoted string: `crf["huhu.txt"]` or `crf["C:\\data\\log.txt"]`
- Variable: `f = "huhu.txt"; crf[f]`
- Unquoted filename with `.` or `/` (and no `+` or quotes): `crf[huhu.txt]`, `rdf[logs/out.txt]`

> Always use quotes if a filename contains spaces (`"my file.txt"`) or a Windows drive colon (`"C:/folder/file.txt"`).

#### 1) `crf[path]` — Create File
- **Behavior:** Creates a new empty file in binary mode (truncates to 0 bytes if it already exists).
- **Returns:** `true`
- **Errors:** Throws `Dosya olusturulamadi '...'` if the path/directory cannot be opened for writing.
```text
#add frafw
crf["huhu.txt"]
```

#### 2) `wrf[path, content]` / `wrf[path, content, append]` — Write File
- **Parameters:**
  1. `path` — Target file path (`String`).
  2. `content` — Any value (automatically converted via `to_string()`).
  3. `append` *(optional)* — If truthy (`true`, `1`), appends to the end; otherwise overwrites (`trunc`) by default.
- **Returns:** `true`
- **Errors:** Throws if `path` is not a string or file cannot be opened/written.
```text
#add frafw
wrf["huhu.txt", "huhu"]
wrf["huhu.txt", "\nnext line", true]
```

#### 3) `rdf[path]` — Read File
- **Behavior:** Reads the entire file in binary mode.
  - **Standalone statement (`rdf["huhu.txt"]`):** Reads **and prints** the content to stdout automatically.
  - **Inside expression / assignment (`s = rdf["huhu.txt"]`, `write(rdf["huhu.txt"])`):** Returns the content `String` **without printing twice**.
- **Returns:** `String` containing the full file contents.
- **Errors:** Throws `Dosya okunamadi '...'` if the file does not exist or cannot be opened.
```text
#add frafw
rdf["huhu.txt"]                 # Prints file content directly
text = rdf["huhu.txt"]          # Stores content without printing
write("Length:", len(text))
```

#### 4) `dtf[path]` — Delete File
- **Behavior:** Permanently deletes the file using `std::remove`.
- **Returns:** `true`
- **Errors:** Throws `Dosya silinemedi '...'` if the file does not exist or is locked by another process.
```text
#add frafw
dtf["huhu.txt"]
```

---

### 9.4 `opf[path]` — Open / Launch File or URL

- **Syntax:** `opf[path]` or `opf(path)` (1 argument; does **not** require `#add frafw`)
- **Returns:** `true`
- **Behavior:**
  - **Windows:** Calls `ShellExecuteW(..., L"open", ...)` to open videos, documents, executables, or URLs with their default handler.
  - **macOS:** Launches via `open`.
  - **Linux:** Launches via `xdg-open`.
- **Errors:** Throws `Dosya acilamadi/calistirilamadi '...'` if launch fails.

```text
opf[xxx.mp4]
opf["my presentation.pptx"]
opf["https://github.com"]
```

---

### 9.5 `#add sudo` — Administrator / Root Elevation

- **Syntax:** `#add sudo`
- **Behavior:** Checked before executing the compiled bytecode.
  - **Windows:** Checks `CheckTokenMembership` for `DOMAIN_ALIAS_RID_ADMINS`. If not elevated, resolves the full path of the script and preserves the current working directory, then re-launches `ds.exe` via `ShellExecuteW(..., L"runas", ...)` triggering the UAC dialog and exiting the non-elevated instance.
  - **Linux / macOS:** Checks `geteuid() == 0`; if not root, throws an error instructing the user to run with `sudo`.
- **Errors:** If the user declines the Windows UAC prompt, throws `Yonetici yetkisi alinamadi (UAC reddedildi veya basarisiz oldu)!`.

```text
#add sudo
#add frafw

kill = false
crf["C:/Windows/Temp/ds_admin_check.txt"]
wrf["C:/Windows/Temp/ds_admin_check.txt", "Elevated OK"]
rdf["C:/Windows/Temp/ds_admin_check.txt"]
dtf["C:/Windows/Temp/ds_admin_check.txt"]
```

---

## 10. Quick Reference & Common Error Messages

### 10.1 Command Summary

| Command | Library Required | Arguments | Returns |
| :--- | :--- | :--- | :--- |
| `write(...)` | Built-in | `0..255` any | `null` |
| `a(...)` | Built-in | `0..255` any | `bool` / `num` / `str` |
| `color(c)` | Built-in | `1` string | `null` |
| `clear()` | Built-in | `0` | `null` |
| `sleep(ms)` | Built-in | `1` number | `null` |
| `len(x)` / `length(x)` | Built-in | `1` list or string | `num` |
| `add(list, val)` | Built-in | `2` | `null` |
| `del(list, idx)` | Built-in | `2` | `null` |
| `key(k)` / `key()` | Built-in | `0` or `1` | `bool` / `str` |
| `rand(a, b)` / `randN(a, b)` | Built-in | `2` numbers | `num` / `list` |
| `kill()` | Built-in | `0` | *(halts VM)* |
| `opf[path]` | Built-in | `1` path | `bool` |
| `func(name, ...){}` | Built-in | definition | *(registers func)* |
| `run(name, ...)` | Built-in | name + args | return value / `null` |
| `sqrt(x)`, `abs(x)`, `floor(x)`, `ceil(x)`, `round(x)`, `pow(b, e)` | `#add math+` | `1` or `2` numbers | `num` |
| `crf[p]`, `wrf[p, s, app?]`, `rdf[p]`, `dtf[p]` | `#add frafw` | `1..3` | `bool` / `str` |
| `#add sudo` | Directive | — | *(elevates process)* |

### 10.2 Common Errors

| Error Message | Cause & Fix |
| :--- | :--- |
| `Sadece '.ds' uzantili dosyalar calistirilabilir!` | Rename your file to end with `.ds`. |
| `Tanimsiz degisken 'x'` | Assign a value to `x` before reading it. |
| `sqrt() kullanmak icin '#add math+' eklemelisiniz!` | Add `#add math+` above the line using math functions. |
| `crf[] kullanmak icin '#add frafw' eklemelisiniz!` | Add `#add frafw` above the line using file functions. |
| `Liste indeksi sinir disi!` | Remember lists are **1-indexed** (`1` to `length(list)`). |
| `'rand' degisken adi olarak kullanilamaz!` | Choose a name that is not `rand` or `rand<number>`. |

---

## 11. Complete End-to-End Programs

### 11.1 File Lifecycle, Lists & Math Demo
```text
#add math+
#add frafw

kill = false

elma = [kabuk, cekirdek, sap]
write("List items:", elma[])
write("Total items:", length(elma[]))
write("Length of first item:", length(elma[1]))

add(elma, yaprak)
write("After add:", length(elma[]), "->", elma[])
del(elma, 2)
write("After del(2):", elma[])

write("sqrt(144) =", sqrt(144), "| pow(2, 5) =", pow(2, 5))

crf["huhu.txt"]
wrf["huhu.txt", "huhu"]
wrf["huhu.txt", " - updated", true]
write("Reading file directly:")
rdf["huhu.txt"]
content = rdf["huhu.txt"]
write("Stored length:", len(content))
dtf["huhu.txt"]
write("Cleanup done.")
```

### 11.2 Interactive Key Monitor & Functions Demo
```text
clear()

func(header) {
    color("cyan")
    write("=== Real-Time Keyboard Monitor ===")
    color("yellow")
    write("Press W/A/S/D to log keys, C to clear, ESC to exit.")
    color("reset")
}

run(header)

while (true) {
    if [key(w) = true] {
        color("green")
        write("w")
        sleep(120)
    } elif [key(a) = true] {
        color("blue")
        write("a")
        sleep(120)
    } elif [key(s) = true] {
        color("purple")
        write("s")
        sleep(120)
    } elif [key(d) = true] {
        color("yellow")
        write("d")
        sleep(120)
    } elif [key(c) = true] {
        clear()
        run(header)
        sleep(150)
    } elif [key(esc) = true] {
        color("red")
        write("Exiting via kill()...")
        color("reset")
        kill()
    }
    sleep(20)
}
```