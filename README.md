# Code to HTML Converter (C)

A syntax highlighter written in C. It reads a C source file and generates an HTML page in which comments, strings, keywords, numbers, character literals, preprocessor directives and header files are each shown in a different color.

## Features

- Highlights 8 token types:
  - Reserved keywords (data-type keywords and control-flow keywords in separate colors)
  - Numeric constants (decimal, hex, floats)
  - String literals
  - Character literals
  - Single-line and multi-line comments
  - Preprocessor directives (`#include`, `#define`, ...)
  - Header file names (`<stdio.h>` and `"my.h"`)
- Handles escape sequences (`'\''`, `"\""`, `"a\\b"`)
- Recovers from unclosed strings and character literals instead of coloring the rest of the file
- Matches whole words only, so `int_value` is not colored as `int`
- Escapes `<`, `>` and `&` so the source displays correctly in the browser
- Single pass over the file

## How it works

The project is split into three parts:

| File | Role |
|---|---|
| `s2html_event.c / .h` | **Parser.** A state machine that reads the file one character at a time and produces *events* (finished tokens). |
| `s2html_conv.c / .h` | **Converter.** Turns each event into HTML, wrapping it in a `<span>` with the right CSS class and escaping special characters. |
| `main.c` | Opens the files, then loops: get event, convert, write. |

### Parser design

- A `state` variable (`PSTATE_IDLE`, `PSTATE_STRING`, `PSTATE_NUMERIC_CONSTANT`, ...) decides which handler receives the next character.
- Each handler returns `NULL` while a token is still being built, or a pointer to the finished event.
- An event (`pevent_t`) carries the token `type`, a `property` (keyword kind or header kind), its `length` and its `data`.
- When a new token starts while plain text is pending, the text is flushed first, then the character is pushed back with `ungetc` and read again. This *flush-or-enter* rule is used in every case.
- Preprocessor directives use a second state variable and two flags (`directive_done`, `is_include`) to separate the directive word from the rest of the line, and to recognise a header name only after `#include`.

```
          chars                      events                    HTML
 file ------------> parser ----------------------> converter ---------> .html
                (state machine)                  (span + escaping)
```

## Build

`main.c` includes the `.c` files directly, so compile only `main.c`:

## Usage

```bash
./a.out <source file> [output name]
```

Examples:

```bash
./a.out test.c            # creates test.c.html
./a.out test.c report     # creates report.html
```

Keep `styles.css` in the same folder as the generated HTML file, then open the HTML in a browser.

## Color scheme

Defined in `styles.css`:

| Token | CSS class | Color |
|---|---|---|
| Data-type keywords (`int`, `char`, ...) | `reserved_key1` | green |
| Other keywords (`return`, `if`, ...) | `reserved_key2` | goldenrod |
| Comments | `comment` | blue |
| Preprocessor directives | `preprocess_dir` | purple |
| Header files | `header_file` | red |
| Strings | `string` | magenta |
| Numeric constants | `numeric_constant` | brown |
| Character literals | `ascii_char` | firebrick |

## Example
<img width="542" height="53" alt="image" src="https://github.com/user-attachments/assets/9e0d5ae9-a20b-422f-ae3a-a2172d397ce3" />

<img width="255" height="393" alt="image" src="https://github.com/user-attachments/assets/8872bab4-5c82-4988-9130-9c054e11ab0b" />


## Project structure

```
.
├── main.c
├── s2html_event.c
├── s2html_event.h
├── s2html_conv.c
├── s2html_conv.h
├── styles.css
└── README.md
```

## Known limitations

- Strings, character literals and keywords inside preprocessor directives (for example `#define NL '\n'`) are printed as plain text.
- Numeric suffix and hex-digit rules are simplified (for example `10abc` may be treated as one number).
- Very long tokens may exceed the fixed event buffer (1024 bytes) in some handlers.

## Possible improvements

- Highlight tokens inside directives
- Add bounds checks to every handler
- Color operators and symbols
- Support more numeric formats and suffixes
- Add a test suite of input files with expected output

## What I learned

- Modeling a parser as a state machine and handling nested contexts with a second state and flags
- Debugging by tracing state, buffer index and buffer contents by hand
- Separating parsing from presentation so each part is easy to test
- Handling edge cases: escapes, unclosed literals, EOF and whole-word matching

## Author

Your Name
[GitHub](https://github.com/LaserVR)
