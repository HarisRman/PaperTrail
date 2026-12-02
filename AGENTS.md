# PaperTrail contributor and agent guide

Use [the project specification](docs/ds_f26_project.md) for required behavior, allowed libraries, data structures, command syntax, and output. This guide sets the style for the C++ code and describes how to explain it during demo and viva prep.

## 1. Comments

- Write short, conversational comments in lowercase with no punctuation. A phrase such as `// insert the new root here` is enough.
- Comment the reason for a step when a reader might miss it, such as why a rotation updates a subtree size or why an operation checks a limit before changing state. Skip comments that repeat what the next line already says.

## 2. Files and folders

- Group related files in a few shallow folders. For example, use `DataStructures/` for reusable structures and keep related project code together by responsibility.
- Keep the main entry point easy to find. Add a folder when it makes a group of files easier to find. Keep folder depth and one-file folders to a minimum.
- Split files at clear responsibilities so a teammate can follow a feature without jumping through many files.

## 3. Design and complexity

- Prefer straightforward procedural code. Use small classes to group related data and the operations that work on it. Keep ownership clear so readers can tell what is allocated, who owns it, and where it is freed.
- Choose the simplest design that meets the spec’s time complexity and memory requirements. Keep the required algorithms and data structures even when the surrounding code can be simpler.
- Give functions a clear purpose and name variables for what they hold. Extract a helper when it clarifies a distinct operation or removes meaningful duplication. Keep the main flow visible and avoid unnecessary layers, inheritance, design patterns, and optimizations.

## 4. C++ syntax

- Stay within the style of an introductory college C++ and object-oriented programming course. Favor named functions, ordinary loops, clear `if` statements, explicit types, and familiar classes and structs.
- Avoid lambdas, template metaprogramming, clever operator tricks, and dense one-liners. When the spec requires a language feature, keep its use local and easy to trace. The allocation tracker is one example.
- Follow the library and manual memory management rules in Sections 3.1 and 8 of the spec. Use the required hand-written data structures.

## 5. Explaining code for the demo or viva

Treat a vague request such as “explain this segment” or “explain this module” as a request for a walkthrough. Start from the actual source and explain it in the order a teammate would encounter it while running the program.

- **How it works.** Identify the command or caller that reaches the code. Walk through the relevant functions, variables, and data structures. Explain what changes in memory, why the important branches and edge cases work, and the time complexity where relevant. Cover each part the teammate may be asked to explain.
- **How to change it.** Point to the exact file, function, and variable or constant to edit for a small example change. Explain what the new value or condition would do and which spec limits or invariants the change must preserve. A walkthrough alone leaves the code as it is.
- **How to see it run.** Give a short, runnable command sequence with any setup it needs. Show the expected output or state change and connect it to the specific lines or functions that produce it. If the module has no direct console command, show a feature that uses it or a relevant test. Say when an example is based on the spec or source rather than an observed run.
