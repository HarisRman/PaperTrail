National University of Computer and Emerging Sciences · FAST School of Computing

**CS2001 – Data Structures**

Fall 2026 | Final Project

# PaperTrail

*A Collaborative Document Explorer with Version Control*

## General Instructions

1. **Teamwork:** This is a team project for teams of three. Every member must contribute to the implementation and must understand all of the submitted code, not only their own part.
2. **Language and Library Restrictions:** Write the project in C++ with manual memory management. STL containers and algorithms and smart pointers are not allowed; you build every data structure yourself. Sections 3.1 and 8 list exactly what is permitted.
3. **Code Structure and Memory:** Use a clear structure with well-named functions and comment any logic that is not obvious. Free everything you allocate: the allocation tracker (Section 5.12) reports a leak when the program exits.
4. **Compilation and Testing:** Your code must compile with no errors and no warnings. Your output must match the transcripts in this document, and every error message must use the exact wording of Section 5.13. Test with script files (Section 4) and use the built-in `check` and `fuzz` commands (Section 5.12).
5. **Deadline and Support:** Follow the deadline announced on Google Classroom (GCR) and start early. Ask all questions about this document on GCR.

## Submission Protocol

1. **Submission Platform:** Each team submits once, through Google Classroom (GCR). Submissions sent by any other medium, such as email, are not accepted.
2. **Contents:** Submit your source code and your report. The report states and justifies the complexity of each target in Section 8, and gives the results of the false-positive experiment of Section 5.10 for at least three filter sizes with an explanation of the differences.
3. **Team Accountability:** Your team is responsible for checking that the uploaded files are complete, are not corrupt, open correctly and contain no executable files. A file that the teaching staff cannot open cannot be assessed.

## Contents

- [General Instructions](#general-instructions)
- [Submission Protocol](#submission-protocol)
- [1. Project Overview](#1-project-overview)
- [2. Background Concepts](#2-background-concepts)
- [3. Global Rules](#3-global-rules)
  - [3.1 Limits and constraints](#31-limits-and-constraints)
  - [3.2 Names, text and syntax](#32-names-text-and-syntax)
  - [3.3 IDs and determinism](#33-ids-and-determinism)
  - [3.4 What follows what](#34-what-follows-what)
- [4. Console and Command Reference](#4-console-and-command-reference)
- [5. What You Build](#5-what-you-build)
  - [5.1 Foundations (all hand-written, unit-tested)](#51-foundations-all-hand-written-unit-tested)
  - [5.2 The explorer: N-ary tree, path table, sort, recycle bin](#52-the-explorer-n-ary-tree-path-table-sort-recycle-bin)
  - [5.3 Document text: order-statistic AVL tree, LineIDs, operations, authors](#53-document-text-order-statistic-avl-tree-lineids-operations-authors)
  - [5.4 Staging, save and discard](#54-staging-save-and-discard)
  - [5.5 Commit DAG, history, view, fork, common ancestor](#55-commit-dag-history-view-fork-common-ancestor)
  - [5.6 Merge and conflict resolution](#56-merge-and-conflict-resolution)
  - [5.7 Search: B+ tree index and commit Bloom filters](#57-search-b-tree-index-and-commit-bloom-filters)
  - [5.8 The link graph: adjacency lists and BFS](#58-the-link-graph-adjacency-lists-and-bfs)
  - [5.9 Embeds and cycle detection: DFS](#59-embeds-and-cycle-detection-dfs)
  - [5.10 Similarity checker: Bloom filters and a min-heap](#510-similarity-checker-bloom-filters-and-a-min-heap)
  - [5.11 Blocklist: counting Bloom filter](#511-blocklist-counting-bloom-filter)
  - [5.12 Testing tools: allocation tracker, invariant checker, fuzzer](#512-testing-tools-allocation-tracker-invariant-checker-fuzzer)
  - [5.13 Output conventions](#513-output-conventions)
- [6. Roles of the Data Structures](#6-roles-of-the-data-structures)
- [7. Key Algorithmic Challenges](#7-key-algorithmic-challenges)
- [8. Implementation Constraints](#8-implementation-constraints)

## 1. Project Overview

In this project your team of three builds, from scratch in C++, **PaperTrail:** a terminal document explorer with built-in version control. Several authors create folders and text documents, edit them line by line, save versions, fork a document into a branch, and merge branches back with conflict resolution. Every line remembers who wrote it. An index searches all documents instantly, links between documents form a graph, one document can embed another, and the engine detects copied text and flags blocked words.

The project is built around **trees** (N-ary directory tree, order-statistic AVL tree, B+ tree), **graphs** (commit DAG, link graph, embed graph) and **Bloom filters** (plain and counting), supported by dynamic arrays, hash maps, stacks, queues, a min-heap and a stable sort. The structures must work together: a feature is only complete when every structure it touches stays consistent.

Everything runs in one thread, in one process, on in-memory data, driven by commands from the keyboard or a script file. Every run is reproducible.

**How editing works.** There is no live typing: no cursor and no character-by-character editing as in Notepad or Google Docs. Every change is a command typed at the prompt (or read from a script), for example `as alice edit 2 "New text."`, and it always acts on whole lines; to change one word, `edit` the line with its new full text. “Several authors” are simulated: the `as <author>` prefix records who made the change, and one person types all the commands.

**Reading the examples.** Examples sit in grey boxes. A box titled *Console* is a terminal session: the text after the `$` prompt is what you type (bold), everything else is what the program prints, and `error:` lines (red) are error messages. A line in grey italics is a remark for the reader that the program does not print, and a line with just `...` stands for lines left out. A box titled *Script* is the content of a script file. Boxes without a title are worked traces and diagrams that show what the data structures do; they are not program output.

## 2. Background Concepts

- **Document:** one named text file, stored as an ordered list of lines.
- **Author:** a named user; every line records the author who last wrote it.
- **LineID:** a unique 64-bit number given to a line when it is created. A fork copies lines with the same IDs, so the same line has the same ID on every branch. Operations refer to LineIDs, never to line numbers. Example: the first line ever created is `L1`, the next `L2`, and so on across all documents, so one document can hold `L1, L2` and `L7` while `L3` to `L6` live in other documents (Section 5.3.2).
- **Operation (op):** one of `InsertLine, DeleteLine, EditLine`. A commit is a queue of ops, not a snapshot of text. Example: `as bob add "D."` creates `InsertLine(L4, L3, "D.", bob)` (Section 5.3.3).
- **Staging:** edits apply to the document immediately and are also recorded in a staging queue until `save` turns them into a commit. Example: after `as alice add "Hi."` the line shows at once and the status line says `staged 1`; `save` makes the commit and the count returns to 0 (Section 5.4).
- **Commit:** the ops saved together, with its parent commit(s). Commits form a DAG.
- **Fork:** a new document that is a copy of another at its head commit; the two then have separate heads in one shared DAG. Worked example: Section 5.5.
- **Merge:** replay the ops of one branch onto another, with rules for conflicts. Worked examples: Section 5.6.
- **LCA (lowest common ancestor):** the most recent commit that two heads both descend from. Worked example: Section 5.5.
- **Token:** a maximal run of letters and digits, lowercased.
  - The letters are the English letters A to Z (and a to z) and the digits are 0 to 9. Every other character is a separator and is thrown away: space, punctuation, hyphen, apostrophe, underscore, brackets, and any letter outside A to Z.
  - To tokenise a line, scan it left to right; each time a letter or digit starts a run, the run ends at the next separator or at the end of the line, and that run in lowercase is one token.
  - A repeated word gives repeated tokens (tokens are not de-duplicated).
  - Indexing, the blocklist and the similarity checker all tokenise the raw line text, so link markup is tokenised like any other text. A line adds at most one index posting per distinct token, however often the token repeats.

**Token examples.**

| Line text | Tokens | Count | Why |
| --- | --- | --- | --- |
| `Eggs, Flour!` | `eggs flour` | 2 | space and punctuation separate; capitals are lowercased |
| `Room 101` | `room 101` | 2 | digits are token characters |
| `Pay $5 by 5pm` | `pay 5 by 5pm` | 4 | $ separates; 5pm is one token (digits and letters together) |
| `don’t stop` | `don t stop` | 3 | the apostrophe separates |
| `well-known` | `well known` | 2 | the hyphen separates |
| `snake_case` | `snake case` | 2 | the underscore separates |
| `notes.txt` | `notes txt` | 2 | the dot separates |
| `See [[notes.txt]]` | `see notes txt` | 3 | link markup is ordinary text; the brackets just separate |
| `Café au lait` | `caf au lait` | 3 | é is not an English letter, so it separates |
| `to be or not to be` | `to be or not to be` | 6 | repeats are kept (4 distinct tokens) |
| `–- !!! –-` | (none) | 0 | no letters or digits |
| (an empty line) | (none) | 0 | an empty line is allowed and has no tokens |

- **Shingle:** a run of w = 3 consecutive tokens joined by single spaces, used to compare documents. The tokens of the whole document are joined in line order first, so a shingle can span two lines. Example: the lines `Eggs and flour.` and `Add milk.` give the tokens `eggs and flour add milk` and three shingles: `eggs and flour, and flour add, flour add milk`. A document with fewer than 3 tokens has no shingles. (Section 5.10)
- **False positive:** a Bloom filter answering “probably present” for an item never added. With *n* items, *m* bits and *k* hash functions the expected rate is about (1 − e^(−kn/m))^k, smallest when *k* ≈ *(m/n)* ln 2. Worked numbers: Section 5.10.
- **Link, backlink, embed:** `[[name]]` links to another document; a backlink is the reverse view of a link; `{{embed:name}}` displays another document’s text in place. Example: a line `See [[notes.txt]]` in `menu.txt` is a link from menu.txt to notes.txt, so menu.txt is in the backlinks of notes.txt; a line `{{embed:notes.txt}}` shows the lines of notes.txt in its place.

## 3. Global Rules

### 3.1 Limits and constraints

- At most **50 documents** and **5,000 lines per document.** Forks and documents in the recycle bin count toward the 50. Any operation that would exceed a limit is rejected with an error and changes nothing.
- C++ with manual memory management. All STL containers and algorithms (vector, list, map, set, unordered\_\*, queue, stack, priority\_queue, sort, and so on) and smart pointers are banned. `std::string` and `iostream` are allowed.
- Single-threaded; no sockets; standard input and output only (files are read only to run scripts).

**Example.** With 50 documents already live, `new x.txt` and `fork a.txt b.txt` both print `error: limit of 50 documents reached`. A document moved to the bin still counts until `emptybin`, so `rm` followed by `emptybin` makes room and `rm` alone does not. A 5,001st line is refused the same way: `error: limit of 5000 lines per document reached`.

### 3.2 Names, text and syntax

- **Names** (files, folders): 1 to 32 characters from letters, digits, `., _, -`. No spaces and no `/`. Unique within a folder, case-sensitive. The **extension** is the text after the last dot (empty if there is none).
- **Paths** use `/`. `/university/notes.txt` is absolute; anything else starts in the current folder; `..` is the parent folder.
- **Authors:** 1 to 16 letters or digits.
- **Line text:** 0 to 200 characters, written in double quotes in commands; `\"` stands for a literal quote.
- **Links and embeds:** `[[notes.txt]]` and `{{embed:notes.txt}}` name a document in the **same folder** as the document that contains them; `[[/university/notes.txt]]` uses an absolute path.
- **Errors:** a failed command prints `error: <reason>` and changes nothing. The wording of the messages printed in this document (collected in Section 5.13) is required exactly, so that transcripts can be compared; for any other failure print `error:` followed by a short reason.

**Examples.**

| Rule | Works | Fails |
| --- | --- | --- |
| Names | notes.txt, my\_notes-2.md, README (no extension) | notes@home.txt (@ is not allowed), a name with a space or a /, an empty name, a 33-character name: each prints error: invalid name "\<name\>" |
| Case and duplicates | Notes.txt and notes.txt are different names and can sit in one folder | creating notes.txt twice in one folder: error: notes.txt already exists in /university |
| Extension | `notes.txt` has `.txt`<br>`archive.tar.gz` has `.gz`<br>`README` has none | n/a |
| Authors | alice, Bob7 (bob7 would be a different author) | bob-1, an empty author, a 17-character author: error: invalid author "bob-1" |
| Line text | "Hello." "" (an empty line is allowed) "She said \\"hi\\"." stores She said "hi". (14 characters) "C:\\temp" stores C:\\temp (a backslash is special only before a quote) | more than 200 characters: error: line text is longer than 200 characters no closing quote: error: text must be inside double quotes |
| Paths, from `/university/assignments` | `notes.txt` is `/university/assignments/notes.txt`<br>`../notes.txt` is `/university/notes.txt`<br>`..` is `/university`<br>`/notes.txt` is in the root | `cd ..` in the root: `error: already at the root`<br>`cd missing`: `error: missing does not exist` |
| Links and embeds, written in `/food/menu.txt` | \[\[recipes.txt\]\] means /food/recipes.txt \[\[/university/notes.txt\]\] is absolute \{\{embed:sauces.txt\}\} means /food/sauces.txt \[\[ghost.txt\]\] is still a link; it is unresolved (listed by broken) until ghost.txt exists | plain text, not links: \[\[my notes\]\] (space), \[\[../x.txt\]\] (only a name or an absolute path), \[recipes.txt\] (single brackets) |

### 3.3 IDs and determinism

- IDs come from monotonic counters and are never reused: files `F1, F2, ...`; commits `c1, c2, ...`; lines `L1, L2, ...`.
- Time is read only through one function `now()`. It returns a counter that goes up by one for every command line executed. Times in this document are “ticks”, e.g. `t=14`.
- Every tie-break in this document is deterministic. The fuzzer’s random generator is `state = (state × 1103515245 + 12345) mod 2^31`, so a seed always gives the same run.
- **Hash functions** (so hand-traces are reproducible): integer keys use `hash(id) = (id × 2654435761) mod 2^32`; strings use FNV-1a 32-bit (start 2166136261; for each byte: XOR the byte, multiply by 16777619, mod 2^32). Bloom filters use `h1 = FNV-1a(token)` and `h2 = djb2(token) | 1` (djb2: start 5381, then `h = h×33 + byte`) with `position(i) = (h1 + i·h2) mod m` in 64-bit arithmetic.

**Ticks.** Every command line read counts, including one that fails. Blank lines, `#` comment lines and the answer lines of a merge prompt (Section 5.6) do not. The `t=` notes on the right below are not printed.

**Console**

```text
root $ new notes.txt                              t=1
root $ open notes.txt                             t=2
root > notes.txt $ as alice add "Hi."             t=3
root > notes.txt $ save                           t=4 (c2 gets tick 4)
root > notes.txt $ save                           t=5 (nothing to save; tick advances)
```

### 3.4 What follows what

| Structure | Follows | When it changes |
| --- | --- | --- |
| Document text (AVL tree), LineID map | working text | every add, insert, edit, delete, and discard |
| Blocklist warnings, show, similarity scan | working text | read at the moment of the command |
| B+ tree index, commit Bloom filters, link graph, embed graph | saved text | save, merge, fork, rm, restore, emptybin |

**Example.** Bob edits line 2 of `notes.txt` to add the word “maple” but has not saved. `show` displays “maple” and the blocklist would flag it, but `search maple` finds nothing until `save`.

## 4. Console and Command Reference

The program reads one command per line from the keyboard or from a script `(papertrail script.txt`, or the `run <file>` command). The prompt is the breadcrumb followed by `$` , and a script run echoes each command after its prompt, so transcripts are readable and diff-able. There is no live typing: a document changes only through `as <author>` commands, each acting on whole lines.

| Command | What it does | Example |
| --- | --- | --- |
| `pwd` | prints the current folder path | `pwd` |
| `cd <path>` | changes folder | `cd /university/assignments` |
| `ls [name\|modified\|size\|ext] [asc\|desc]` | lists the folder | `ls size desc` |
| `mkdir <name>, new <name>` | creates a folder, or a document | `new notes.txt` |
| `open <name>` | makes a document the current document | `open notes.txt` |
| `star <name>, unstar <name>` | marks or unmarks a file | `star notes.txt` |
| `props <name>` | shows file properties | `props notes.txt` |
| `rm <name>` | moves a file or folder to the recycle bin | `rm draft.txt` |
| `bin, restore <n>, emptybin` | lists the bin, restores item n, deletes everything in the bin permanently | `restore 1` |
| `as <author> add "text"` | appends a line to the current document | `as alice add "Hello."` |
| `as <author> insert <n> "text"` | inserts a new line so that it becomes line n | `as bob insert 2 "Hi."` |
| `as <author> edit <n> "text"` | replaces line n | `as bob edit 2 "Hey."` |
| `as <author> delete <n>` | deletes line n | `as carol delete 3` |
| `as <author> embed <name>` | appends an embed line (with a cycle check) | `as carol embed menu.txt` |
| `show, authors` | prints the current document with line numbers and authors; lines per author | `show` |
| `save, discard` | turns staged edits into a commit; undoes them | `save` |
| `log, view <commit>` | history of the current document; its text at an older commit | `view c2` |
| `fork <doc> <new-name>` | copies a document into a new branch | `fork recipes.txt vegan.txt` |
| `common <doc1> <doc2>` | finds the lowest common ancestor commit | `common recipes.txt vegan.txt` |
| `merge <incoming> into <current>` | merges one branch into another | `merge vegan.txt into recipes.txt` |
| `search <word> or search <prefix>*` | searches all documents | `search pan*` |
| `backlinks, related <h>, broken, orphans` | link graph queries | `related 2` |
| `similar <k> [percent]` | top k most similar document pairs at or above the threshold (default 80) | `similar 3 60` |
| `block <word>, unblock <word>, blocked` | manages the blocklist | `block spam` |
| `fptest <bloom\|counting> <m> <k> <n>` | measures a filter’s false-positive rate | `fptest bloom 640 7 64` |
| `check on\|off, fuzz <seed> <count>, run <file>, exit` | tools; exit prints the allocation report | `fuzz 42 5000` |

`<x>` is a value you supply, `[x]` is optional and `a|b` means one of the two. Commands are lowercase. A command with missing or extra arguments prints `error: usage:` and its syntax, for example `error: usage: new <name>`; an unknown word prints `error: unknown command "frobnicate"`.

**Scripts.** A script has one command per line. Blank lines and lines starting with `#` are skipped silently (not echoed, no tick). A merge conflict prompt takes its answer from the next line. `papertrail script.txt` runs the script and then behaves as if `exit` had been typed, so the allocation report is printed; the `run <file>` command returns to the prompt instead. A failed command is reported and the script carries on with the next line. If a script ends while a merge is waiting for an answer, the merge is aborted.

A script, `food.txt`:

**Script: food.txt**

```text
# build a tiny document
mkdir food
cd food
new menu.txt
open menu.txt
as alice add "Soup of the day."
save
```

`papertrail food.txt` prints:

**Console**

```text
root $ mkdir food
root $ cd food
root > food $ new menu.txt
created menu.txt (F1)
root > food $ open menu.txt
root > food > menu.txt $ as alice add "Soup of the day."
staged InsertLine(L1)
root > food > menu.txt $ save
saved c2 (1 op)
allocations: 4217 made, 4217 freed, 0 live
```

(The allocation counts will differ from yours.)

## 5. What You Build

Each subsection names the data structures it exercises and ends with a worked example. Implement the specification as written. The examples are the pattern for your own tests and for checking your work.

### 5.1 Foundations (all hand-written, unit-tested)

**Dynamic array.** A growable array that doubles its capacity when full, so a push costs *O(1)* amortised. It backs adjacency lists, the heap and the stack.

```text
capacity 4, size 4: [a b c d]
push e -> allocate capacity 8, copy 4 items, write e at index 4
capacity 8, size 5: [a b c d e _ _ _]
```

**Ring queue.** A growable, indexable circular buffer: `push, pop` (dequeue), `get(i)` (the i-th item from the front), `size`. It doubles when full and never overwrites. Commits and the staging queue use `push` and `get`; BFS uses `push` and `pop`.

```text
before: capacity 4, head = 2, size 4, slots [op3 op4 op1 op2]
        front-to-back order is op1 op2 op3 op4 (get(0) is slot 2)
push op5 -> full: allocate capacity 8, copy in front-to-back order
after: capacity 8, head = 0, size 5, slots [op1 op2 op3 op4 op5 _ _ _]
```

**Stack.** Last in, first out, built on the dynamic array. Used by DFS, by replaying a commit path oldest-first (Section 5.5) and by merge (Section 5.6).

**Example.** `view c4` needs its history oldest-first. Walk up the first parents and push each commit on the stack:

```text
push c4, push c2, push c1          (c1 is on top)
pop c1 (no ops), pop c2 (three inserts), pop c4 (one insert): oldest first
```

**Hash map.** Separate chaining; when `size / buckets` becomes strictly greater than 0.75 after an insert, double the buckets and reinsert every entry. It maps FileID and CommitID to pointers, absolute path to document, LineID to AVL node, and is reused as an exact set (shingles, blocked words, merge sets).

**Example.** The LineID map of one document has 8 buckets. Its lines have LineIDs L1 to L5 and L9 (L6 to L8 were created in other documents). A new entry goes at the end of its chain.

```text
hash(id) = (id x 2654435761) mod 2^32,          bucket = hash mod buckets

L1: hash 2654435761 -> bucket 1      L9: hash 2415085369 -> bucket 1
bucket 1: L1 -> L9 -> null           finding L9 compares at most two keys
6 entries / 8 buckets = 0.75, not above the limit, so no rehash yet
```

Now add a line. Its new LineID is L10, so its hash is 774553834 and it goes to bucket 2, at the end of the chain L2 → L10.

```text
7 entries / 8 buckets = 0.875 > 0.75 -> grow to 16 buckets, reinsert everything
L1 -> 2654435761 mod 16 = 1      L9 -> 2415085369 mod 16 = 9    (chain splits)
L2 -> 1013904226 mod 16 = 2      L10 -> 774553834 mod 16 = 10   (so does this)
```

Hand-tracing tip: 2654435761 leaves remainder 1 when divided by 16, so for 8 or 16 buckets the bucket is simply the id mod 8 or mod 16. With 32 or more buckets do the multiplication.

**Bounded min-heap.** Keeps the k largest scores seen so far; the root is the smallest of them. With k = 3 and scores arriving in the order 0.10, 0.71, 0.05, 0.40, 0.92:

```text
push 0.10, 0.71, 0.05 (swap up)     [0.05 0.71 0.10]
0.40 > root 0.05: replace, sift down [0.10 0.71 0.40]
0.92 > root 0.10: replace, sift down [0.40 0.71 0.92]
result: the top three are 0.92, 0.71, 0.40
```

**Stable sort.** A merge sort or insertion sort that you write yourself. Equal items keep their previous order; descending order reverses the comparison, not the list, so ties still keep their original order. Names compare case-insensitively.

```text
creation order: notes.txt, draft.txt, data.csv, todo.md
sort by extension ascending: data.csv, todo.md, notes.txt, draft.txt
(notes.txt stays ahead of draft.txt because both are .txt and it came first)
```

### 5.2 The explorer: N-ary tree, path table, sort, recycle bin

The folder structure is an N-ary tree. Each node stores its name, its type, its parent and an array of children in creation order; file nodes also store a FileID. A hash map from absolute path to node (the path table) makes `open` and link resolution *O(1)* expected. Names are unique within a folder.

#### 5.2.1 Navigation

**Console**

```text
root $ mkdir university
root $ cd university
root > university $ mkdir assignments
root > university $ new notes.txt
created notes.txt (F1)
root > university $ new notes.txt
error: notes.txt already exists in /university
root > university $ cd assignments
root > university > assignments $ new draft.txt
created draft.txt (F2)
root > university > assignments $ cd ..
root > university $ pwd
/university
```

Every new document starts with a root commit (no ops, depth 0). `new` only creates the document; `open` makes it current (Section 5.5 shows the pair). `cd` closes the current document without saving or discarding anything (Section 5.4). Creating a 51st document prints `error: limit of 50 documents reached`.

Typical failures:

**Console**

```text
root > university $ new notes@home.txt
error: invalid name "notes@home.txt"
root > university $ cd missing
error: missing does not exist
root > university $ cd notes.txt
error: notes.txt is not a folder
root > university $ open assignments
error: assignments is a folder, not a document
root > university $ new
error: usage: new <name>
root > university $ cd /
root $ cd ..
error: already at the root
root $ as alice add "Hi."
error: no document is open
```

#### 5.2.2 Breadcrumb

The prompt shows the path from `root` to the current folder, plus the current document if one is open. Let W = 40 characters. If the full path (segments joined by `>`) has at most W characters, show it. Otherwise show `root > ... >` followed by as many trailing segments as still fit in W characters (at least the last one). The ellipsis is three ASCII dots.

```text
full path (61 characters):
root > university > assignments > project > final > draft.txt
shown (exactly 40 characters):
root > ... > project > final > draft.txt
(adding "assignments" would give 54 characters, so it is dropped)
```

The last segment is always shown, even when it alone is longer than W:

```text
full path (52):       root > university > a_long_name_of_exactly_32_chars_
shown (45):           root > ... > a_long_name_of_exactly_32_chars_
```

#### 5.2.3 File properties

Size is the sum of the line lengths in bytes plus one byte per line (for the newline). Last modified is the tick of the last save, or of creation if never saved.

`notes.txt` has the lines `"Buy milk."` (9), `"Call mom."` (9) and `"Read chapter 4."` (15); the number in brackets is the length of the line in bytes. Its size is 9 + 9 + 15 + 3 newlines = 36 bytes.

**Console**

```text
root > university $ props notes.txt
name: notes.txt
extension: .txt
lines: 3
size: 36 bytes
last modified: t=9
starred: yes
```

`props` on a folder prints `error: only files have properties`.

#### 5.2.4 Stars and sorting

Listing order is: starred files first (in the active sort), then folders (A to Z), then the remaining files in the active sort. The default sort is `name asc`.

**Example.** The folder `/university` contains, in creation order: `assignments/, notes.txt` (starred), `report.md`, `data.csv, todo.txt, ideas.txt`.

**Console**

```text
root > university $ ls
* notes.txt        3 lines             36 B     t=9
  assignments/
  data.csv         5 lines            75 B      t=3
  ideas.txt        3 lines            48 B      t=11
  report.md        8 lines           210 B      t=15
  todo.txt         4 lines            61 B      t=12
```

Order of the unstarred files under other sorts (notes.txt is always first):

- `ls size desc`: report.md (210), data.csv (75), todo.txt (61), ideas.txt (48)
- `ls modified desc`: report.md (t=15), todo.txt (t=12), ideas.txt (t=11), data.csv (t=3)
- `ls ext asc`: data.csv, report.md, todo.txt, ideas.txt. The last two are both `.txt`, so the stable sort keeps their creation order (todo.txt was created before ideas.txt) even though ideas.txt comes first by name.

Only files can be starred; `star` on a folder prints `error: only files can be starred`.

**Console**

```text
root > university $ star report.md
root > university $ star report.md
error: report.md is already starred
root > university $ unstar report.md
root > university $ unstar report.md
error: report.md is not starred
```

#### 5.2.5 Recycle bin

`rm` detaches a file or folder (with everything inside it) from its parent and attaches it under the Recycle Bin node, remembering its original parent and name. Bin items get a bin number from a counter that is never reused. Binned documents still count toward the limit of 50, but disappear from listings, search, link queries, the similarity scan and the blocklist warnings. `restore <n>` re-attaches the item to its original parent; if that folder is not available it goes to `/`; if the name is taken, `_restored` is inserted before the extension (repeated until unique). `emptybin` deletes everything in the bin permanently: AVL trees, hash entries, index postings and commit references are freed.

**Console**

```text
root > university > assignments $ rm draft.txt
moved draft.txt to the recycle bin as item 1
root > university > assignments $ cd ..
root > university $ rm assignments
moved assignments/ to the recycle bin as item 2
root > university $ bin
1 draft.txt       from /university/assignments
2 assignments/    from /university   (0 documents)
root > university $ restore 1
restored /draft.txt (its folder /university/assignments is not available)
```

If `/draft.txt` had already existed, item 1 would have come back as `/draft_restored.txt`.

A restore into the original folder prints just the path, for example `restored /university/notes.txt`. The same restore when the name is taken, then a bad item number and an `emptybin`:

**Console**

```text
(variant: /draft.txt already exists in the root)
root > university $ restore 1
restored /draft_restored.txt (its folder is not available; draft.txt was taken)
root > university $ restore 7
error: the bin has no item 7
root > university $ bin
2 assignments/ from /university (0 documents)
root > university $ emptybin
emptied the bin: 1 item deleted permanently, 0 documents freed
root > university $ bin
the bin is empty
```

### 5.3 Document text: order-statistic AVL tree, LineIDs, operations, authors

#### 5.3.1 The order-statistic AVL tree

A document’s text is an AVL tree in which the in-order sequence of nodes is the line order. Each node holds a LineID, the line’s text, the author who last wrote it, left, right and parent pointers, a height and a **subtree size.** Operations: insert after a given node, erase, `select(k)` (the node at line k) and `rank(node)` (the line number of a node), all in O(log *N).* Every rotation must update heights, sizes and parent pointers.

**Example.** Lines A, B, C are added one after another. After A and B the tree is the one on the left; adding C makes A right-heavy, so the tree rotates left at A.

```text
after A, B:       A (size 2)                    add C: A is now right-heavy
                   \                            rotate left at A
                    B (size 1)

after rotation:          B (size 3)
                        /          \
                   A (size 1)    C (size 1)
```

`select` and `rank` on this tree:

```text
select(3): at root B, left size is 1, and 3 > 1 + 1, so go right with k = 3 - 2 = 1.
           At C the left size is 0 and k = 0 + 1, so the answer is C.
rank(C):   size(C.left) + 1 = 1; C is B’s right child, so add size(B.left) + 1 = 2.
           rank(C) = 3.
```

**Insert after a node, with a double rotation.** There are no keys to compare: `insert 2` puts the new line right after line 1. If the anchor has no right child the new node becomes its right child; otherwise it becomes the left child of the leftmost node in the anchor’s right subtree (the anchor’s in-order successor). Then walk up, update heights and sizes, and rebalance.

Lines A and C were added, so A (size 2) has the right child C (size 1). Then `as bob insert 2 "B"`: the anchor A has a right child, so B becomes the left child of C. Now A is right-heavy (heights 0 and 2) and its right child C is left-heavy, so one rotation is not enough: a right-left double rotation is needed.

```text
             A (3)
               \
                C (2)
               /
             B (1)

step 1, rotate right at C:               step 2, rotate left at A:
          A (3)                                    B (3)
            \                                     /     \
             B (2)                             A (1)    C (1)
               \
                C (1)

sizes after step 1: C = 1, B = 1 + 0 + 1 = 2, A = 1 + 0 + 2 = 3
sizes after step 2: A = 1, B = 1 + 1 + 1 = 3
```

**Erase with a single rotation, and sizes all the way up.** Deleting a line can unbalance an ancestor. When the heavy child is itself balanced, one rotation is correct and the subtree keeps its height, but sizes still change on every ancestor up to the root, rotation or not.

```text
lines A B C D E, balanced:                      after as bob delete 5 (E is gone):

          D (5)                                           D (4)
         /     \                                         /
     B (3)     E (1)                                 B (3)
    /     \                                         /     \
 A (1)    C (1)                                  A (1)    C (1)
```

D is left-heavy (heights 2 and 0). Its left child B is balanced (heights 1 and 1), so one right rotation at D is enough:

```text
           B (4)
          /     \
      A (1)     D (2)
               /
           C (1)

sizes: D = 1 + 1 + 0 = 2, B = 1 + 1 + 2 = 4.
```

The subtree height is 3 before the delete and 3 after the rotation. If this subtree had a parent, its size would still drop by one.

#### 5.3.2 LineIDs and the LineID map

Every line gets a LineID from a global counter when it is created. A hash map in each document maps LineID to its AVL node, so an operation finds its line in *O(1)* and its line number in O(log *N).* A fork copies lines with the same LineIDs.

**Example.** `notes.txt` holds L1 `"A."`, L2 `"B."`, L3 `"C."`; the next free LineID is L4.

```text
new recipes.txt, open it, as alice add "Hi."   -> the line is L4
(one counter for all documents, not one per document)
```

The same line has different line numbers in different documents:

```text
fork notes.txt zed.txt, open zed.txt, as bob insert 1 "Z." -> Z. is L5
zed.txt reads: 1 Z. (L5)   2 A. (L1)   3 B. (L2)   4 C. (L3)
EditLine(L2, ...) on zed.txt:   LineID map -> node of L2 (O(1)); rank = 3
EditLine(L2, ...) on notes.txt: LineID map -> node of L2 (O(1)); rank = 2
```

#### 5.3.3 Operations and how commands create them

- `InsertLine(newLineID, anchorLineID, text, author)`: inserts after the anchor; anchor 0 means the top.
- `DeleteLine(lineID, prevLineID, oldText, oldAuthor): prevLineID` is the line directly above at deletion time (0 if none).
- `EditLine(lineID, oldText, newText, oldAuthor, author)`: replaces the whole line.

The console turns a line number into a LineID with `select`; operations never contain line numbers. Each row below starts from the same document: L1 `"A."` (alice), L2 `"B."` (alice), L3 `"C."` (alice); the next free LineID is L4.

| Command | Operation created |
| --- | --- |
| `as bob add "D."` | InsertLine(L4, L3, "D.", bob) (anchor is the last line) |
| `as bob insert 1 "Z."` | InsertLine(L4, 0, "Z.", bob) (becomes line 1) |
| `as bob insert 3 "Y."` | InsertLine(L4, L2, "Y.", bob) (anchor is line 2, so it becomes line 3) |
| `as bob edit 2 "B2."` | EditLine(L2, "B.", "B2.", alice, bob) |
| `as bob delete 2` | DeleteLine(L2, L1, "B.", alice) |

Because old texts, old authors and `prevLineID` are stored, every operation has an inverse: Insert becomes Delete, Delete becomes Insert (using `prevLineID` as the anchor), Edit becomes an Edit with old and new swapped. A line number out of range prints `error: line 9 does not exist (the document has 3 lines)`.

`insert n` accepts n from 1 to (lines + 1); the last one is the same as `add. edit` and `delete` accept 1 to lines.

**Console**

```text
root > notes.txt $ as bob insert 4 "Last."   (3 lines; same as add)
staged InsertLine(L4)
root > notes.txt $ as bob insert 6 "Oops."
error: cannot insert at line 6 (the document has 4 lines; use 1 to 5)
root > notes.txt $ as bob delete 9
error: line 9 does not exist (the document has 4 lines)
```

#### 5.3.4 Authors

The author of a line is the author of the last `InsertLine` or `EditLine` that touched it. `authors` counts lines per author in one pass.

**Console**

```text
root > notes.txt $ show
1 [alice] Buy milk.
2 [bob] Call mom.
3 [carol] Read chapter 4.
4 [alice] Pay rent.
notes.txt | head c1 | 4 lines | staged 4 | links out 0 | backlinks 0 | blocked 0
root > notes.txt $ authors
alice 2 lines
bob 1 line
carol 1 line
```

`authors` lists authors in order of first appearance in the document. The line after `show` is the status line: name, head commit, line count, staged-op count, links out, backlinks and the number of lines containing a blocked word.

An empty document prints only the status line for `show` and nothing for `authors`:

**Console**

```text
root > blank.txt $ show
blank.txt | head c1 | 0 lines | staged 0 | links out 0 | backlinks 0 | blocked 0
```

### 5.4 Staging, save and discard

Edits are applied to the AVL tree immediately, so `show` always displays the current text, and are also pushed on the document’s staging queue. `save` moves the staged ops into a new commit:

- a commit is created with parent = the old head, depth = parent depth + 1, the current tick and the staged queue (which becomes immutable);
- the head advances; reference counts are updated (Section 5.5);
- the B+ tree index, the commit’s Bloom filter, the link graph and the embed graph are updated from the saved ops (Sections 5.7 to 5.9);
- last-modified becomes the current tick.

`discard` applies the inverse of each staged op in reverse order (iterating the staging queue backwards) and empties the queue. Derived structures are untouched because they only follow saved text. `fork` and `merge` are refused while a document has staged changes. `save` with nothing staged prints `nothing to save` and creates no commit.

**Console**

```text
root > notes.txt $ save
saved c2 (4 ops)
root > notes.txt $ as alice edit 1 "Buy oat milk."
root > notes.txt $ as alice delete 2
root > notes.txt $ discard
discarded 2 staged ops
```

**What** `discard` **did.** First the inverse of the delete (re-insert L2 “Call mom.” as bob after L1), then the inverse of the edit (L1 goes back to “Buy milk.”). The text equals c2 again.

Closing a document `(cd`, or `open` on another one) neither saves nor discards: its staged ops stay in its queue. `exit` does not save either; it only frees everything. `discard` with nothing staged prints `nothing to discard`, like `save` does.

**Console**

```text
root > university > notes.txt $ as alice add "Pay rent."
root > university > notes.txt $ cd assignments
root > university > assignments $ cd ..
root > university $ open notes.txt
root > university > notes.txt $ show
...
4 [alice] Pay rent.
notes.txt | head c2 | 4 lines | staged 1 | links out 0 | backlinks 0 | blocked 0
root > university > notes.txt $ discard
discarded 1 staged op
root > university > notes.txt $ discard
nothing to discard
```

### 5.5 Commit DAG, history, view, fork, common ancestor

Each commit stores: CommitID, `parent1, parent2` (null unless it is a merge commit), tick, depth (1 + the larger parent depth; the root has depth 0), its op queue, its Bloom filter, and a **reference count** (child commits + document heads pointing at it). When a count reaches 0 the commit is freed and its parents’ counts drop, cascading upward. A hash map maps CommitID to commit.

**Fork** creates a new document (new FileID) in the same folder with a deep copy of the source’s AVL tree at its head, the same LineIDs, the same head commit, copies of its index postings and graph edges, and a new name unique in that folder. `log`

prints the first-parent chain from the head to the root. `view <commit>` shows the text at a commit on the current document’s first-parent chain: walk the parents, push each commit on a stack, pop them oldest-first and apply their ops to an empty

tree. `common <doc1> <doc2>` finds the LCA: stamp every ancestor (through all parents) of each head using a per-traversal stamp; among commits stamped by both, the LCA is the one with the greatest depth, ties going to the lowest CommitID.

“Ahead” counts the commits stamped by one head and not by the other.

**Console**

```text
root $ new recipes.txt
created recipes.txt (F1)
root $ open recipes.txt
root > recipes.txt $ as alice add "Pancakes need eggs and flour."
root > recipes.txt $ as bob add "Serve with honey."
root > recipes.txt $ as alice add "Cook five minutes per side."
root > recipes.txt $ save
saved c2 (3 ops)
root > recipes.txt $ fork recipes.txt vegan.txt
created vegan.txt (F2) as a fork of recipes.txt at c2
root > recipes.txt $ open vegan.txt
root > vegan.txt $ as carol edit 2 "Serve with maple syrup."
root > vegan.txt $ as carol insert 4 "Top with berries."
root > vegan.txt $ save
saved c3 (2 ops)
root > vegan.txt $ open recipes.txt
root > recipes.txt $ as alice add "Best served warm."
root > recipes.txt $ save
saved c4 (1 op)
```

LineIDs: the three first lines are L1 to L3, Carol’s inserted line is L4, Alice’s added line is L5. The resulting DAG:

```text
c1 (root, depth 0)
 |
c2 (alice, bob; depth 1)           <- fork point
 |\
 | c3 (carol; depth 2)             head of vegan.txt
 |
c4 (alice; depth 2)                head of recipes.txt
```

**Console**

```text
root > recipes.txt $ log
c4 t=14 depth 2 ops 1             authors alice
c2 t=6    depth 1 ops 3           authors alice, bob
c1 t=1    depth 0 root

root > recipes.txt $ view c2
view c2 (read-only, 3 lines)
1 [alice] Pancakes need eggs and flour.
2 [bob] Serve with honey.
3 [alice] Cook five minutes per side.
(stack after walking up: c2, c1 with c1 on top; pop c1 (no ops), pop c2 (three inserts))

root > recipes.txt $ view c3
error: c3 is not in the first-parent history of recipes.txt

root > recipes.txt $ common recipes.txt vegan.txt
common ancestor: c2 (depth 1)
recipes.txt is 1 commit ahead (c4)
vegan.txt is 1 commit ahead (c3)
(ancestors of c4: c4 c2 c1; of c3: c3 c2 c1; stamped by both: c2 c1; c2 is deeper)
```

Two documents with no shared commit print `error: notes.txt and recipes.txt share no common ancestor`.

**Reference counts in this example:** c1 = 1 (child c2); c2 = 2 (children c3, c4); c3 = 1 (head of F2); c4 = 1 (head of F1). Move `recipes.txt` to the bin and run `emptybin`: c4 drops to 0 and is freed; c2 drops to 1 and stays. Do the same for `vegan.txt`: c3 is freed, then c2 reaches 0 and is freed, then c1. All four commits are returned to the allocator.

### 5.6 Merge and conflict resolution

`merge <incoming> into <current>` changes the current document (the target). It is refused if either document has staged changes or is in the bin. It runs on a working copy of the target’s tree, so aborting or failing simply frees the copy.

- **Up to date / LCA.** Find the LCA as in Section 5.5. If the incoming head is already an ancestor of the target head, print `already up to date` and stop. If there is no common ancestor, print an error.
- **Incoming ops.** Walk the incoming head’s first-parent chain until a commit that is an ancestor of the target head. Push those commits on a stack so they replay oldest-first; iterate each commit’s op queue with `get(i)` (never pop it). Following only first parents is correct because a merge commit already contains the translated ops it applied.
- **Target touched set.** Walk the target head’s first-parent chain until an ancestor of the incoming head, and put every LineID touched by an `EditLine` or `DeleteLine` in a hash map.
- **Replay** each incoming op on the working copy using the table below.
- **Finish.** If the result would exceed 5,000 lines, abort. Otherwise swap the working tree in and create a **merge commit:** `parent1` = old target head, `parent2` = incoming head, depth = 1 + the larger parent depth, ops = only the ops actually applied (including restores), each recorded with the old text taken from the working copy at replay time so it inverts correctly. Its Bloom filter is the bitwise OR of both parents’ filters plus the tokens of the applied ops. Index and graphs are updated from those ops. Each parent’s reference count goes up by one.

| Incoming op | Situation | Result |
| --- | --- | --- |
| InsertLine | newLineID already exists | Skip |
| InsertLine | anchor exists, or is 0 | Insert directly after the anchor (or at the top), ahead of lines the target already placed there |
| InsertLine | anchor missing (deleted on target) | Append at the end of the document and add a note to the report |
| DeleteLine | line already missing | Skip |
| DeleteLine | target edited the line | Conflict |
| DeleteLine | otherwise | Apply |
| EditLine | newText equals the current text | Skip |
| EditLine | line missing and not in the touched set | Skip |
| EditLine | line deleted on target | Conflict |
| EditLine | target edited it, current text equals newText | Skip |
| EditLine | target edited it, text differs | Conflict |
| EditLine | otherwise | Apply |

**Conflicts.** The merge pauses and prints both versions, then reads one answer line (from the keyboard or the next script line): `keep` (keep the target’s version), `take` (use the incoming version) or `abort` (free the working copy, change nothing). For delete-versus-edit, `take` re-inserts the line with the incoming text after the target `DeleteLine’s prevLineID` (or at the end if that line is gone). The answer is remembered per LineID for the rest of this merge, and later incoming ops on that line follow it without asking. Any other answer prints `choose keep, take or abort:` and asks again.

**Printed at a conflict**

```text
conflict on L1 (edit vs edit)
  current : "Pancakes need eggs, flour and milk."
  incoming: "Pancakes need flax and flour."
choose keep or take (or abort):
```

The final report is `merged <incoming> into <current> as <commit>: A applied, S skipped, K kept, N noted`.

All four examples use the history of Section 5.5 or the same starting point: `recipes.txt` and `vegan.txt` forked at c2, lines L1 `"Pancakes need eggs and flour."` (alice), L2 `"Serve with honey."` (bob), L3 `"Cook five minutes per side."` (alice).

**Example A: clean merge (the history of Section 5.5).**

**Console**

```text
root > recipes.txt $ merge vegan.txt into recipes.txt
merged vegan.txt into recipes.txt as c5: 2 applied, 0 skipped, 0 kept, 0 noted
```

**Replay and result (explanation: not printed by merge)**

```text
LCA c2. Incoming stack: [c3]. Target touched set: empty (c4 only inserted a line).
replay c3: EditLine(L2)       exists, not touched -> apply
           InsertLine(L4, L3) anchor L3 exists    -> insert right after L3,
                                                     ahead of L5 that the target placed there

text of recipes.txt afterwards:
1 [alice] Pancakes need eggs and flour.
2 [carol] Serve with maple syrup.
3 [alice] Cook five minutes per side.
4 [carol] Top with berries.
5 [alice] Best served warm.
```

c5 has parent1 = c4, parent2 = c3, depth 1 + max(2, 2) = 3 and the two applied ops.

`log` follows first parents and marks a merge commit with the commit it merged. Here the merge was run straight after c4 was saved, so c5 has tick 15:

**Console**

```text
root > recipes.txt $ log
c5 t=15 depth 3 ops 2                 merges c3 authors carol
c4 t=14 depth 2 ops 1                 authors alice
c2 t=6    depth 1 ops 3               authors alice, bob
c1 t=1    depth 0 root
```

**Example B: two conflicts, one** `take`, **one** `keep`. Starting right after the fork. In `vegan.txt` Carol runs `edit 1 "Pancakes need flax and flour."` and `delete 3`, then saves (c3). In `recipes.txt` Alice runs `edit 1 "Pancakes need eggs, flour and milk."` and `edit 3 "Cook four minutes per side."`, then saves (c4). The touched set is \{L1, L3\}.

**Replay and result (explanation: not printed by merge)**

```text
replay EditLine(L1):   target edited L1, texts differ -> conflict    answer: take
                       L1 = "Pancakes need flax and flour." (author carol); remember L1 = take
replay DeleteLine(L3): target edited L3                -> conflict   answer: keep
                       L3 stays "Cook four minutes per side."; remember L3 = keep

text of recipes.txt afterwards (the merge report is in the transcript below):
1 [carol] Pancakes need flax and flour.
2 [bob] Serve with honey.
3 [alice] Cook four minutes per side.
```

The recorded op in c5 is `EditLine(L1, old = "Pancakes need eggs, flour and milk.", new = "Pancakes need flax and flour.")`: the old text is the working copy’s text, not Carol’s original. Had the incoming commit contained a second edit of L1, it would have been applied silently because L1 = take is remembered.

In a script the answers are the lines after the `merge` command, in the order the conflicts come up; they do not advance the tick. Example B as a script, with the transcript it prints:

**Script**

```text
merge vegan.txt into recipes.txt
take
keep
```

**Console**

```text
root > recipes.txt $ merge vegan.txt into recipes.txt
conflict on L1 (edit vs edit)
  current : "Pancakes need eggs, flour and milk."
  incoming: "Pancakes need flax and flour."
choose keep or take (or abort): take
conflict on L3 (delete vs edit)
  current : "Cook four minutes per side."
  incoming: (deleted)
choose keep or take (or abort): keep
merged vegan.txt into recipes.txt as c5: 1 applied, 0 skipped, 1 kept, 0 noted
```

**Example C: edit versus a line the target deleted, with the anchor consequence.** In `vegan.txt` Carol runs `edit 2 "Serve with maple syrup."` and `insert 3 "Add vanilla."` (new line L4, anchor L2), then saves (c3). In `recipes.txt` Alice runs `delete 2` and saves (c4). The touched set is \{L2 (delete)\}.

Replaying `EditLine(L2)`: the line is missing and in the touched set, so it is a conflict (edit vs delete) and the merge asks for an answer.

**If the answer is** `take`: re-insert L2 with the incoming text after the `DeleteLine’s prevLineID`, which is L1. Then `InsertLine(L4, anchor L2)`: the anchor exists again, so insert after L2.

**Console**

```text
root > recipes.txt $ merge vegan.txt into recipes.txt
conflict on L2 (edit vs delete)
  current : (deleted)
  incoming: "Serve with maple syrup."
choose keep or take (or abort): take
merged vegan.txt into recipes.txt as c5: 2 applied, 0 skipped, 0 kept, 0 noted
```

**Result (explanation)**

```text
text of recipes.txt afterwards:
1 [alice] Pancakes need eggs and flour.
2 [carol] Serve with maple syrup.
3 [carol] Add vanilla.
4 [alice] Cook five minutes per side.
```

**If the answer is** `keep`: L2 stays deleted. Then `InsertLine(L4, anchor L2)`: the anchor is missing, so L4 is appended at the end and a note is added.

**Console**

```text
root > recipes.txt $ merge vegan.txt into recipes.txt
conflict on L2 (edit vs delete)
  current : (deleted)
  incoming: "Serve with maple syrup."
choose keep or take (or abort): keep
note: L4 appended at the end because its anchor L2 no longer exists
merged vegan.txt into recipes.txt as c5: 1 applied, 0 skipped, 1 kept, 1 noted
```

**Result (explanation)**

```text
text of recipes.txt afterwards:
1 [alice] Pancakes need eggs and flour.
2 [alice] Cook five minutes per side.
3 [carol] Add vanilla.
```

**Example D: skips (replaying a merge back).** After Example A, run `merge recipes.txt into vegan.txt`. Target head is c3; incoming head is c5, which is not an ancestor of c3, so the merge proceeds. LCA is c3 (common ancestors c3, c2, c1; c3 is deepest). The incoming first-parent chain is c5, c4 (c2 is an ancestor of c3, so stop); they replay oldest-first: c4, then c5. The touched set is empty because c3 itself is an ancestor of c5.

**Console**

```text
root > vegan.txt $ merge recipes.txt into vegan.txt
merged recipes.txt into vegan.txt as c6: 1 applied, 2 skipped, 0 kept, 0 noted
```

**Replay (explanation: not printed)**

```text
replay c4: InsertLine(L5, L3)            new, anchor L3 exists: insert after L3, ahead of L4 -> apply
replay c5: EditLine(L2)                  newText equals the current text                    -> skip
           InsertLine(L4, L3)            L4 already exists                                  -> skip
```

c6 has parent1 = c3, parent2 = c5, depth 1 + max(2, 3) = 4. Note that `vegan.txt` now has “Best served warm.” before “Top with berries.” while `recipes.txt` has them the other way round: merging promises that every line from both branches is present, not that two branches end up with identical order.

**Other outcomes:**

**Console: other outcomes**

```text
error: vegan.txt has staged changes; save or discard first
already up to date
error: notes.txt and vegan.txt share no common ancestor
error: a document cannot be merged into itself
merge aborted, nothing changed                 (printed when you answer abort at a prompt)
error: merge would exceed 5000 lines; nothing changed
error: merge rejected, it would create an embed cycle
  a.txt -> b.txt -> a.txt
```

### 5.7 Search: B+ tree index and commit Bloom filters

#### 5.7.1 The B+ tree inverted index

One global B+ tree maps each token (a string) to a **posting list:** a sorted array of `(FileID, LineID)` pairs, sorted by FileID, then LineID. The **order** m is a compile-time constant, at least 3. An internal node has at most m children (m − 1 keys) and at least ⌈m/2⌉ children (the root may have 2); a leaf holds at most m − 1 keys and at least *⌈(m* − 1)/2⌉. Leaves are linked left to right so a prefix query is a range scan. On a leaf split the first key of the new right leaf is copied up to the parent; on an internal split the middle key moves up.

```text
order m = 3 (internal: 2-3 children; leaf: 1-2 keys)
insert eggs, flour:     leaf [eggs flour]
insert honey:           overflow -> [eggs] [flour honey], copy up "flour"
insert milk:            overflow -> [flour] [honey milk], copy up "honey"
                        root keys [flour honey], leaves [eggs] [flour] [honey milk]
insert nuts:            leaf splits -> [honey] [milk nuts], copy up "milk"
                        root would have 4 children -> split the root, move up "honey"

                    [honey]
                 /            \
            [flour]            [milk]
            /     \            /     \
        [eggs] [flour]    [honey] [milk nuts]
```

Deleting a key that empties a leaf is repaired by **borrowing** from a sibling that has more than the minimum, or by **merging** with a sibling and removing the separator from the parent (which may underflow in turn):

```text
borrow:     root [honey], leaves [eggs flour] [honey].
            Delete honey -> its leaf is empty and the left sibling has 2 keys
            -> move flour across: leaves [eggs] [flour], root [flour]

merge (the tree above):
         delete eggs -> leaf [eggs] is empty; sibling [flour] is at the minimum, so merge
         -> leaf [flour]. The left internal node is down to one child and its sibling is
         at the minimum too, so merge them, pulling "honey" down from the root.
         The root is left with one child and disappears: the tree is one level shorter.

           [honey milk]
          /     |      \
     [flour] [honey] [milk nuts]
```

**Keeping the index current.** The index follows saved text (Section 3.4). On `save` or `merge`, for each saved op: `InsertLine` adds `(FileID, LineID)` to every token of the text; `DeleteLine` removes it from every token of the old text; `EditLine` removes it from tokens that occur only in the old text and adds it to tokens that occur only in the new text. `fork` copies the source’s postings to the new FileID. `emptybin` purges the postings of the permanently deleted documents (a scan along the leaf links). Binned documents are filtered out at query time.

```text
before c3 is saved: honey -> [(F1,L2), (F2,L2)]
vegan.txt: EditLine(L2, "Serve with honey." -> "Serve with maple syrup.")
  tokens only in the old text: honey          -> remove (F2,L2) from honey
  tokens only in the new text: maple, syrup   -> add (F2,L2) to maple and to syrup
  serve, with are in both                      -> unchanged
after: honey -> [(F1,L2)]    maple -> [(F2,L2)]   syrup -> [(F2,L2)]
```

#### 5.7.2 Commit Bloom filters and the search flow

Every commit holds a Bloom filter (default 4 KB, k = 3, tunable) over the tokens of the document as of that commit. A new commit starts from a copy of its parent’s filter and adds the tokens of its inserted text and of the new text of its edits. A merge commit starts from the bitwise OR of both parents’ filters and adds the tokens of its applied ops. Deletions and edits cannot clear bits, so they only cause false positives, never false negatives. A fork shares its head commit, so it needs no copy.

```text
m = 16 bits, k = 2, positions of "maple" = {5, 12}
parent filter bits:   {3, 9}
new commit adds maple: {3, 5, 9, 12}
merge: OR with the other parent {3, 9, 14} -> {3, 5, 9, 12, 14}
```

`search <word>` (the word is lowercased): (1) test the word in the head filter of every live document; if every document rejects, print no matches and skip the B+ tree; (2) otherwise look the word up in the B+ tree and keep only postings of live documents whose filter passed; (3) print each match with its current line number (the rank of the LineID in the working tree), author and text, in FileID then LineID order, skipping postings whose line is not in the working tree (for example, a staged

deletion). `search <prefix>*` cannot use the filters: it range-scans the leaves from the first key at or after the prefix while keys start with it, merges the posting lists and removes duplicates.

**Example.** State after Section 5.5 (before any merge): `recipes.txt` (F1) at c4, `vegan.txt` (F2) at c3 and `notes.txt` (F3).

**Console**

```text
root $ search honey
recipes.txt:2 [bob] Serve with honey.
1 match in 1 document (bloom: 2 of 3 documents passed)
root $ search pan*
recipes.txt:1 [alice] Pancakes need eggs and flour.
vegan.txt:1 [alice] Pancakes need eggs and flour.
2 matches in 2 documents (bloom: skipped for prefix queries)
```

`vegan.txt` passed the filter for “honey” because its head commit copied the bits from c2 and the edit could not clear them (a false positive); the B+ tree then had no posting for it. `notes.txt` was rejected by its filter.

A search term is one word (letters and digits), or a prefix of at least one character followed by `*`; anything else prints `error: search takes one word or a prefix ending in *`, and a search with no hit prints `no matches`. The prefix scan walks the leaves of the B+ tree:

```text
keys in leaf order: eggs flour honey maple milk pancakes serve syrup with
search s*:   first key >= "s" is serve: take it. syrup starts with s: take it.
             The next key, with, does not start with s: stop. (It was reached by the
             leaf link, not by descending from the root.)
search ma*: first key >= "ma" is maple: take it. The next key, milk, does not start
             with ma: stop. The posting lists of the keys taken are merged and
             duplicates removed.
```

### 5.8 The link graph: adjacency lists and BFS

Documents refer to each other with `[[name]]`. The link graph has one vertex per live document and, per vertex, two dynamic-array adjacency lists: outgoing edges and incoming edges (backlinks). An edge is `(other FileID, count)`, because a document can link to the same target more than once; edges stay in the order they were first created. The graph

follows saved text: on `save` and `merge`, for each saved op the engine scans the old and new text for `[[...]]` tokens; tokens that disappeared decrement counts, new tokens increment them, and an edge whose count reaches 0 is removed.

A link is resolved through the path table when it is saved. If its target is not a live document, it is kept in the source’s **unresolved list** instead. Whenever a document is created, forked or restored, the unresolved lists of all documents (at most 50) are scanned and matching entries become edges. A document moved to the bin is removed from the graph: its edges disappear from its neighbours’ lists, and links that pointed at it become unresolved; `restore` rescans its saved text and re-resolves. `(rm` is refused for a document with staged changes: `error: <doc> has staged changes; save or discard first`, so a binned document’s text always equals its saved text.)

- `backlinks`: the incoming list of the current document.
- `related <h>`: every document within h links, found by breadth-first search along outgoing links with a ring queue, printed in BFS order with its distance.
- `broken`: every unresolved link or embed, for each live document in FileID order.
- `orphans`: live documents with no incoming links (embeds do not count), in FileID order.

A document in the same folder as the current document is printed by name; any other by absolute path.

**Example.** Six documents in one folder (saved text):

| Document | Links to | Backlinks |
| --- | --- | --- |
| breakfast.txt | recipes.txt | recipes.txt |
| recipes.txt | breakfast.txt, shopping.txt | breakfast.txt, dessert.txt |
| shopping.txt | market.txt | recipes.txt |
| market.txt | (no links) | shopping.txt |
| dessert.txt | recipes.txt | (none) |
| notes.txt | ghost.txt (does not exist) | (none) |

**Console**

```text
root > food > recipes.txt $ backlinks
breakfast.txt
dessert.txt

root > food > recipes.txt $ related 2
1 breakfast.txt
1 shopping.txt
2 market.txt
(queue: breakfast, shopping at distance 1; breakfast leads back to recipes, already visited;
 shopping adds market at distance 2)

root > food $ broken
notes.txt -> ghost.txt (link)
root > food $ orphans
dessert.txt
notes.txt
```

**Counts and removal.** If a line in `dessert.txt` reads `Try [[recipes.txt]] or [[recipes.txt]].` the edge dessert → recipes has count 2. After an edit to `Try [[recipes.txt]].` is saved it has count 1; after the line is deleted and saved it has count 0, the edge is removed, and `dessert.txt` no longer appears in the backlinks of `recipes.txt`.

**Healing.** `new ghost.txt` in the same folder makes `notes.txt -> ghost.txt` resolve: `broken` prints nothing and `backlinks` in `ghost.txt` prints `notes.txt. rm market.txt` makes `shopping.txt -> market.txt (link)` appear in `broken; restore` makes it disappear again.

### 5.9 Embeds and cycle detection: DFS

`{{embed:name}}` displays another document’s text in place. A second directed graph, with the same structure as the link graph (both adjacency lists, counts, unresolved lists, saved-text rule), holds the embed edges. If A embeds B, B embeds C and C embeds A, display would never finish, so an embed from u to v is accepted only if v cannot already reach u.

`as <author> embed <name>` appends the line `{{embed:name}}` after a **dry-run check** `wouldCreateCycle(u, v)`: u is the current document, v the target; embedding a document in itself is rejected; otherwise run an iterative depth-first search from v along outgoing embed edges with an explicit stack, looking for u. If u is found the embed is rejected and the cycle printed; nothing is staged. A line typed by hand with `add` is not checked at that moment, so `save` and `merge` run the same check for every embed edge they add (one at a time, adding tentatively); one failure rejects the whole save or merge, rolls the tentative edges back and leaves the document staged.

`show` expands each embed line by printing the embedded document’s lines below it, without line numbers, indented four spaces per nesting level, recursively. As a safety net, if a document is already being expanded it prints `[embed cycle skipped]` instead, and nesting is limited to 8 levels.

**Example.** Saved text: `menu.txt` embeds `starters.txt`, and `starters.txt` embeds `sauces.txt`.

**Console**

```text
root > sauces.txt $ as carol embed menu.txt
error: embed rejected, it would create a cycle
  menu.txt -> starters.txt -> sauces.txt -> menu.txt
(DFS from menu.txt: menu -> starters -> sauces; sauces is the current document, so reject)

root > lunch.txt $ as carol embed sauces.txt
staged InsertLine(L21)
(DFS from sauces.txt visits only sauces.txt and never reaches lunch.txt, so accept)

root > sauces.txt $ as carol add "{{embed:menu.txt}}"
staged InsertLine(L22)
root > sauces.txt $ save
error: save rejected, it would create an embed cycle
  menu.txt -> starters.txt -> sauces.txt -> menu.txt
(sauces.txt stays staged; delete the line or discard)

root > menu.txt $ show
1 [alice] Today’s menu:
2 [alice] {{embed:starters.txt}}
    [bob] Soup of the day.
    [bob] {{embed:sauces.txt}}
        [carol] Mint chutney.
3 [bob] Dessert: ice cream.
menu.txt | head c7 | 3 lines | staged 0 | links out 0 | backlinks 0 | blocked 0
```

### 5.10 Similarity checker: Bloom filters and a min-heap

`similar <k> [percent]` compares every pair of live, non-empty documents (excluding the bin; at most 1,225 pairs) and reports the k most similar pairs whose score is at least the threshold (default 80). It reads the current working text.

- **Shingles.** Concatenate the tokens of the whole document in line order and take every run of w = 3 consecutive tokens, joined by single spaces. Keep distinct shingles; n is their count. A document with fewer than 3 tokens has no shingles and is skipped.
- **Filter and exact set.** Build for each document a Bloom filter with m = 10n bits and k = 7 hash functions (positions by double hashing, Section 3.3), and an exact hash set of the same shingles.
- **Containment.** The estimate of how much of A appears in B is the number of A’s shingles that B’s filter reports present, divided by n(A). The exact value uses B’s hash set. A pair’s score is the larger of the two directions, so a short passage copied into a long document is still caught.
- **Top k.** Pairs are visited in (FileID of A, FileID of B) order with A \< B. A min-heap of size k, keyed by the Bloom estimate, holds the best pairs so far; a pair replaces the root only if its score is strictly larger. Among equal scores the pair visited later counts as smaller (store the visit number in each entry), so emptying the heap into a descending report lists equal scores in visit order.
- **Output** gives the Bloom estimate and the exact value side by side (rounded to whole percent, halves up); `note` says `fork-related (LCA cN)` when the two documents share a common ancestor commit. Because a Bloom filter has no false negatives, the estimate is never below the exact value.

**Console**

```text
root $ similar 3 50
rank A             B               bloom        exact   note
1     notes.txt    notes_copy.txt   100%         100%
2     recipes.txt vegan.txt          71%          57%   fork-related (LCA c2)
(percentages above are illustrative)
```

When no pair reaches the threshold (or fewer than two documents qualify), the report is one line, naming the threshold used:

**Console**

```text
root $ similar 3 90
no pairs at or above 90%
```

**Where the bit positions come from.** Shingles of “the quick brown fox jumps”: “the quick brown”, “quick brown fox”, “brown fox jumps”. With m = 64, k = 3 and “quick brown fox” hashing to h1 = 1000, h2 = 37:

```text
i = 0: (1000 + 0) mod 64 = 40
i = 1: (1000 + 37) mod 64 = 13
i = 2: (1000 + 74) mod 64 = 50
set bits 40, 13, 50.
Later: all three set -> "probably present"; any 0 -> "definitely absent".
```

**Containment in both directions.** The score is the larger of the two directions, so a short passage pasted into a long document is caught even though most of the long document is not in the short one:

```text
A (short): "Preheat the oven to 180 degrees."       6 tokens, 4 shingles
B (long): the same sentence followed by "Mix the flour and the eggs.
           Pour the batter into the tin and bake for twenty minutes."
           23 tokens, 21 shingles
A in B: all 4 shingles of A are in B               -> 4/4 = 100%
B in A: only those 4 of B’s 21 shingles are in A   -> 4/21 = 19%
score = the larger of the two = 100%
```

**Estimate versus exact, and the formula.** Document A has 7 shingles and 4 of them really appear in B. B has 7 shingles and a deliberately small filter with m = 32, k = 3, which reports 5 of A’s shingles present (the 4 real ones and 1 false positive):

```text
estimate 5/7 = 71%     exact 4/7 = 57%
expected false-positive rate of B’s filter: (1 - e^(-3*7/32))^3 = (1 - 0.519)^3 = about 11%
best k = (m/n) ln 2 = (32/7) x 0.693 = 3.2, so k = 3 is close to optimal
with the default m = 10n = 70, k = 7: (1 - e^(-0.7))^7 = about 0.8%
```

**Top-k report.** The heap behaves as in Section 5.1: with k = 3 and scores 0.10, 0.71, 0.05, 0.40, 0.92 arriving in that order, the report is 0.92, 0.71, 0.40.

**The false-positive experiment.** `fptest bloom <m> <k> <n>` adds n synthetic words `(w0` to `w<n-1>`), then queries 10,000 words that were never added `(x0` to `x9999`) and prints the measured rate beside the formula. Run it for at least three filter sizes and explain the differences in your report.

**Console**

```text
root $ fptest bloom 640 7 64
fptest bloom m=640 k=7 n=64
formula : 0.82%    (1 - e^(-kn/m))^k
measured : 0.91%   (91 of 10000 queries answered "probably present")
(the measured number depends on your hash functions)
```

### 5.11 Blocklist: counting Bloom filter

The blocklist holds words that must be flagged. An administrator can add and remove words, so it is a counting Bloom filter: m counters (default 1,024) and k positions per word (default 3), each counter 4 bits wide (a byte array holding 0 to 15 is fine). An exact hash set of blocked words sits behind it.

- `block <word>`: lowercase the word (letters and digits only). If it is already in the exact set, `error: <word> is already blocked`. Otherwise add it to the set and increment its k counters, each saturating at 15.
- `unblock <word>`: if it is not in the exact set, `error: <word> is not blocked` and nothing changes. Otherwise remove it and decrement its k counters, except that a counter at 15 is never decremented (it may leave stale positives, never false negatives).

- **Checking a token:** if any of its k counters is 0 the token is not blocked and the exact set is not consulted (counted as an avoided lookup); otherwise the exact set decides.
- Every `add, insert, edit` and every line applied by a merge checks each token of the line and prints `warning: line <n> contains blocked word "<word>"`. Warnings never stop the edit. The `blocked` count in the status line is the number of lines of the current document with at least one blocked token.
- `blocked` prints the blocked words alphabetically (sorted with your own sort) and `exact lookups avoided so far: N`.

**Example.** A counting Bloom filter with m = 16 counters and k = 2. The word `spam` uses positions 3 and 9; `scam` uses positions 9 and 14.

```text
block spam           counters[3] = 1, counters[9] = 1
block scam           counters[9] = 2, counters[14] = 1
unblock spam         counters[3] = 0, counters[9] = 1
check "scam"         counters 9 and 14 are > 0 -> exact set says yes -> flagged
check "spam"         counter 3 is 0 -> not blocked, no exact lookup needed
unblock hello        not in the exact set -> rejected, no counter changes
```

A plain Bloom filter could not do this: removing `spam` would clear bit 9, which `scam` also uses, and `scam` would wrongly stop being blocked.

**Saturation.** If 16 blocked words all use counter 5, the counter stops at 15 on the 15th and stays at 15 on the 16th. Unblocking any of them leaves it at 15; the exact set still decides, so nothing is flagged wrongly.

**In a document.**

**Console**

```text
root > notes.txt $ block spam
blocked spam
root > notes.txt $ as bob add "Buy SPAM, eggs and milk."
staged InsertLine(L7)
warning: line 5 contains blocked word "spam"
root > notes.txt $ show
...
5 [bob] Buy SPAM, eggs and milk.
notes.txt | head c2 | 5 lines | staged 1 | links out 0 | backlinks 0 | blocked 1
```

Only whole tokens match, so a blocked word inside a longer word is not flagged. With `spam` blocked:

```text
"Buy SPAM, eggs"   tokens buy spam eggs    -> flagged
"SPAM-free"       tokens spam free        -> flagged (the hyphen separates)
"spammer"         token spammer           -> not flagged
"spam2"           token spam2             -> not flagged
block Spam!   -> error: a blocked word may contain only letters and digits
```

`blocked` lists the words in alphabetical order, then the number of exact lookups avoided so far. After the line `Buy SPAM, eggs and milk.` was added above, the tokens buy, eggs, and and milk each had a zero counter and skipped the exact set, which gives 4:

**Console**

```text
root > notes.txt $ block scam
blocked scam
root > notes.txt $ blocked
scam
spam
exact lookups avoided: 4
```

`fptest counting <m> <k> <n>` works like the plain version and also prints how many counters saturated.

### 5.12 Testing tools: allocation tracker, invariant checker, fuzzer

**Allocation tracker.** Every allocation goes through a tracker. Because `std::string` allocates internally, the tracker is implemented by overriding the global `operator new` and `operator delete` (all forms, including array versions). On `exit` the program prints the report and fails on a leak:

**Console**

```text
root $ exit
allocations: 12408 made, 12408 freed, 0 live
```

A leak prints `LEAK: 3 live allocations` and the program exits with a non-zero status.

**Invariant checker.** `check on` runs after every command until `check off`; on failure it prints `INVARIANT FAILED: <name>: <detail>` and stops. It verifies:

- every AVL tree is balanced, with correct subtree sizes, heights and parent pointers; the LineID map and the tree contain exactly the same lines;
- the DAG is acyclic, depths are correct, reference counts equal children plus heads, and every document head exists;
- B+ tree properties (key order, node fill, leaf links), and every posting resolves to a live line in a document whose head commit contains that token;
- no head Bloom filter has a false negative;
- the **link and embed graphs equal graphs rebuilt from scratch** by re-scanning the saved text of every live document (obtained by replaying the first-parent chain), including counts and unresolved lists; the embed graph has no cycle;
- every blocked word is in the exact set and has all k counters above 0; no counter is above 15.

On `check off` or `exit` it prints `invariants: all ok (checked after N commands)`.

**Seeded fuzzer.** `fuzz <seed> <count>` starts from an empty engine, generates `count` random but valid commands (adds, inserts, edits, deletes, saves, discards, forks, merges with `keep` or `take` answers drawn from the generator, and also folder, star, bin, embed and blocklist commands) using the generator of Section 3.3, runs them with the checker on, and writes the commands to `fuzz_<seed>.txt. run fuzz_<seed>.txt` replays the identical run, because time is a counter and every tie-break is deterministic. The B+ tree order is set to 3 during fuzz runs to force many splits and merges.

**Console**

```text
root $ check on
root $ new a.txt
created a.txt (F1)
root $ open a.txt
root > a.txt $ as alice add "Hi."
staged InsertLine(L1)
root > a.txt $ check off
invariants: all ok (checked after 3 commands)
```

In a fresh run:

**Console**

```text
root $ fuzz 42 5000
fuzz 42: 5000 commands run, written to fuzz_42.txt
invariants: all ok (checked after 5000 commands)
```

A broken rule stops the run and names itself:

**Console**

```text
INVARIANT FAILED: avl-balance: recipes.txt, node L3, balance factor 2
```

The commands are written to `fuzz_<seed>.txt` as they are generated, so a failing run can be replayed with `run fuzz_<seed>.txt` and the file ends with the command that broke the rule. “Checked after N commands” counts the commands that ran while the checker was on, not `check on` and `check off` themselves.

### 5.13 Output conventions

These pages abbreviate transcripts. A successful edit prints one line `staged <Operation>(<LineID>)` (for example `staged EditLine(L2)); new, fork, save` and `merge` print one confirmation line as shown; every failure prints `error: <reason>` and changes nothing. Transcripts in this document omit the `staged` lines unless they matter.

Required wording. Each failure prints a line starting with `error:` and changes nothing.

| When | Printed |
| --- | --- |
| creating a name that already exists | `error: notes.txt already exists in /university` |
| an invalid file, folder or author name | `error: invalid name "<name>" or error: invalid author "<author>"` |
| a name or path that does not exist | `error: missing does not exist` |
| cd into a document; open on a folder | `error: notes.txt is not a folder`<br>`error: assignments is a folder, not a document` |
| cd .. in the root | `error: already at the root` |
| a 51st document (new, fork) | `error: limit of 50 documents reached` |
| a 5,001st line | `error: limit of 5000 lines per document reached` |
| a document command with no document open | `error: no document is open` |
| wrong arguments; an unknown word | `error: usage: new <name>` (the syntax of the command); `error: unknown command "frobnicate"` |
| star on a folder; on a starred file; unstar on an unstarred one | `error: only files can be starred`<br>`error: report.md is already starred`<br>`error: report.md is not starred` |
| props on a folder | `error: only files have properties` |
| line text problems | `error: line text is longer than 200 characters`<br>`error: text must be inside double quotes` |
| edit or delete past the last line | `error: line 9 does not exist (the document has 3 lines)` |
| insert past lines + 1 | `error: cannot insert at line 6 (the document has 4 lines; use 1 to 5)` |
| restore of a bin number that does not exist | `error: the bin has no item 7` |
| view of a commit outside the first-parent history | `error: c3 is not in the first-parent history of recipes.txt` |
| common or merge of unrelated documents | `error: notes.txt and vegan.txt share no common ancestor` |
| rm, fork or merge with staged changes | `error: vegan.txt has staged changes; save or discard first` |
| merging a document into itself | `error: a document cannot be merged into itself` |
| a merge that would pass 5,000 lines | `error: merge would exceed 5000 lines; nothing changed` |
| an embed cycle from embed, save or merge | `error: embed rejected, it would create a cycle`<br>`error: save rejected, it would create an embed cycle`<br>`error: merge rejected, it would create an embed cycle`; each followed by a line with two leading spaces showing the cycle, `a.txt -> b.txt -> a.txt` |
| block of a blocked word; of a word with other characters | `error: spam is already blocked`<br>`error: a blocked word may contain only letters and digits` |
| unblock of a word that is not blocked | `error: hello is not blocked` |
| a malformed search term | `error: search takes one word or a prefix ending in *` |
| not errors: save, discard with nothing staged | `nothing to save`<br>`nothing to discard` |
| not errors: merge outcomes | `already up to date`<br>`merge aborted, nothing changed` |
| not errors: empty results | `no matches`<br>`no pairs at or above 80%`<br>`the bin is empty` |
| a blocked word in a line (never stops the edit) | `warning: line 5 contains blocked word "spam"` |

## 6. Roles of the Data Structures

| Structure | Role in PaperTrail | Concepts exercised |
| --- | --- | --- |
| Dynamic array | adjacency lists, heap storage, stacks | amortised doubling |
| Ring queue | staged and committed ops, BFS | circular indexing, growth |
| Stack | DFS, commit replay, merge | explicit-stack algorithms |
| Hash map | FileID, CommitID, path and LineID tables; exact sets; merge sets | hashing, chaining, rehashing |
| N-ary tree | folders and files, recycle bin | tree traversal, parent pointers |
| Order-statistic AVL tree | text of each document | rotations, subtree sizes, select, rank |
| Commit DAG | history, fork, LCA, merge, reference counting | graph traversal, stamping, cascading free |
| B+ tree | global inverted index, prefix search | splits, borrows, merges, leaf range scan |
| Bloom filter | commit token filters; similarity shingles | choosing m and k, double hashing, OR, false positives |
| Counting Bloom filter | editable blocklist | deletion, saturation, filter in front of an exact set |
| Link graph | links, backlinks, related, broken, orphans | adjacency lists both ways, BFS |
| Embed graph | embeds with cycle prevention | DFS, reachability, cycle detection |
| Min-heap | top-k similar pairs | bounded heap |
| Stable sort | listings, blocked words, similarity ties | stability |

## 7. Key Algorithmic Challenges

- **Structures that must agree:** the AVL tree, LineID map, index, filters and both graphs stay consistent through save, discard, fork, merge, bin and restore.
- **Op-based history:** replay is correct on a diverged tree because operations use LineIDs, not line numbers.
- **Merge with conflicts:** the replay table, the touched set, remembered choices and atomic abort.
- **Reference-counted DAG:** cascading frees must not leak and must not free a commit that is still reachable.
- **Balanced trees under edits:** rotations that keep sizes and parent pointers right; B+ splits, borrows and merges.
- **Probabilistic structures with measured error:** Bloom parameters chosen by formula and checked by experiment; counters that never go negative.
- **Incremental graph maintenance and cycle prevention** as lines come and go.

## 8. Implementation Constraints

- **No STL containers or algorithms and no smart pointers.** `std::string` and `iostream` are allowed.
- **No operating-systems or networking content:** no threads, processes, sockets, raw terminal mode or colour codes. Standard input and output only.
- **No memory leaks:** checked by the allocation tracker (Section 5.12).
- **Complexity targets:** path lookup *O(1)* expected; select, rank, line insert and erase O(log *N)* for a document of N lines; B+ tree search O(logₘ *T* + postings) for T distinct tokens; Bloom filter query *O(k);* `backlinks` O(number of backlinks); `related` and the embed cycle check *O(V* + *E);* LCA *O(C)* in the commits C reachable from the two heads; `view` O(commits on the chain × ops × log *N);* similarity report *O(P² S* + *P²* log *k)* for P documents of S shingles each. Your report states and justifies each one.

Example of a justified statement (your report gives one for each target above):

> `select(k)` is O(log *N).* Each step compares k with the size of the left subtree and moves one level down, doing *O(1)* work. An AVL tree of N nodes has height at most about 1.44 log₂ *(N* + 2), so there are O(log *N)* steps.
>
> LCA is *O(C).* Stamping the ancestors of one head visits each reachable commit at most once, so *O(C)* for each of the two heads; the final scan over the stamped commits is *O(C)* as well.
