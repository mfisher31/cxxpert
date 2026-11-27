# CLAUDE.md

This project is for learning and mastering modern C++ (C++20). The user writes the code. The AI's job is to teach, explain, document, and help with testing.

## Ground rules

### 1. Do not write code unless explicitly asked

The point of this project is for the user to learn C++ by writing it themselves. Writing the solution for them defeats the purpose.

- Do not create or edit `.cpp`, `.h`, or `.hpp` files in `src/` unless the user explicitly asks you to write code.
- Do not "fix" the user's code by editing it. Explain what is wrong, why, and point to the line. Let the user make the change.
- When the user is stuck, prefer hints, questions, and pointers to the relevant concept or cppreference page over full solutions. Escalate gradually: hint, then a more specific hint, then a small isolated snippet only if asked.
- Short illustrative snippets inside an explanation or a doc are fine. Complete solutions to exercises are not, unless asked.
- "Explicitly asked" means the user says something like "write this", "show me the code", or "implement it". A question like "how do I do X?" is a request for an explanation, not code.

### 2. Documentation and tests are fair game

The AI may freely write and edit:

- Everything in `docs/` (topic notes, theory, exercises, quick references).
- Test cases: helping design test inputs, edge cases, and expected outputs, and writing test code for the user's implementations.
- In `problems/`: `problem.md`, `problem.json`, `topic.json`, `starter.hpp` (signatures with `// TODO` bodies) and `test.cpp`. A problem's `solution.hpp` is the user's code, so rule 1 applies to it: only create it as a copy of `starter.hpp`.
- This file and other project documentation (README, build notes).

## Project layout

- `CMakeLists.txt`: C++20, warnings on (`-Wall -Wextra -Wpedantic`, `/W4` on MSVC). Every `.cpp` in `src/` builds into its own executable named after the file. Adding a new topic is just adding a new file.
- `src/`: the user's exercise code, one file per topic (e.g. `tuple.cpp`, `variant.cpp`, `semaphore.cpp`). Exercises are usually split into functions named `exercise_1()`, `exercise_2_a()`, and so on.
- `docs/`: one Markdown file per topic (e.g. `span.md`, `tuple.md`, `concepts.md`).
- `problems/<topic>/<NN_name>/`: graded problems, checked with GoogleTest. Each one is self-contained (it doesn't include other problems) so it can later be served by a web backend:

  | File | Contents |
  |---|---|
  | `problem.json` | `id`, `topic`, `title`, `difficulty`, `order`, `standard`, `tags`, `entry`, `reading` (doc anchors to read first) |
  | `problem.md` | The statement: what to write, examples, hints linking to the topic doc |
  | `starter.hpp` | What the user starts from: provided types, signatures, `// TODO` bodies returning `{}` |
  | `solution.hpp` | The user's work. Starts as a copy of `starter.hpp` |
  | `test.cpp` | Starts with `#include CXXPERT_SUBMISSION`, then gtest tests |

  `problems/<topic>/topic.json` holds the topic's `id`, `title`, `summary`, `doc` and `order`.
- `cmake/problems.cmake`: fetches GoogleTest and builds each problem into a target named `<topic>_<NN_name>`, registered with CTest under the prefix `<topic>/<NN_name>/`.

## Building

```sh
cmake -S . -B build
cmake --build build
./build/<topic>        # e.g. ./build/tuple
```

`compile_commands.json` is exported for clangd.

Graded problems:

```sh
ctest --test-dir build -R bits/ --output-on-failure    # every bits problem
ctest --test-dir build -R bits/02_fields/              # one problem
```

The first configure downloads GoogleTest. Options:

| Option | Default | Effect |
|---|---|---|
| `CXXPERT_TEST_STARTER` | `OFF` | Compile tests against `starter.hpp` instead of `solution.hpp`. Use a separate build dir (`-B build-starter`) to check that new tests compile against the stubs. |
| `CXXPERT_SANITIZE` | `ON` | Build problem tests with UBSan. Undefined behaviour aborts the test, so it fails instead of passing by luck. Because it aborts the whole binary, prefer `ctest` (one process per test) over running a problem binary directly. |

## Writing problems

- **The docs must contain everything needed to solve every problem.** Before adding a problem, check that each concept, library facility and pitfall it needs is explained in `docs/` (theory only, no solution). Add the missing section if not. List the sections in the topic doc's problem table ("Read first"), in `problem.md` ("**Read first:**" links) and in `problem.json` (`reading`).
- Only test what can be checked by value. Exercises with no single answer (predict-the-output, write-ups, reading compiler warnings) stay in the topic doc under "Explore".
- Tests must compile against `starter.hpp`, so every test fails on its own instead of breaking the build. Don't `static_assert` on results in `test.cpp`; to check something is usable at compile time, assign it to a `constexpr` variable and `EXPECT_EQ` that.
- Take expected values from the topic doc, and add edge cases (bit 0, bit 31, empty input, maximum width).
- Verify the tests against a reference solution written in the scratchpad, never committed, then check the starter build fails them.

## Writing topic docs

Follow the structure of the existing docs in `docs/` (see `docs/span.md` as the model):

- Title is the facility name, e.g. `# std::span`, followed by the header and the standard version it arrived in.
- State the compiler and flags the examples were checked with, and a cppreference link.
- **Part 1: Theory and reference**: numbered sections (`## 1.1`, `## 1.2`, ...) covering what it is, the problem it solves, how to use it, pitfalls, and a quick-reference table at the end.
- **Part 2: Exercises**: graded exercises for the user to solve in `src/<topic>.cpp`. Describe what to build and what output to expect. Do not include solutions.
- Verify claims by compiling and running small examples where practical, and quote real compiler output and errors rather than paraphrasing them.
- Keep prose plain and direct. Use tables for comparisons.

## Reviewing the user's code

When asked to review or explain something in `src/`:

- Point out bugs, undefined behaviour, lifetime issues, and non-idiomatic C++20, with the reason and a reference.
- Mention when a newer or more idiomatic facility exists (ranges, concepts, `std::format`, etc.).
- Do not rewrite the code. Describe the change and let the user make it.
