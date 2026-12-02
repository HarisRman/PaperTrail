# PaperTrail

## Data Structures Project Rubric (Fall 2026)

**[220]**

| Student | Name | Roll Number | Section |
| --- | --- | --- | --- |
| Student 1 | | | |
| Student 2 | | | |
| Student 3 | | | |

## Build and Code Quality (6 Marks)

| Sr# | Feature | Total Marks | Self Evaluation | Instructor Evaluation |
| ---: | --- | ---: | --- | --- |
| 1 | Code compiles with no errors | 2 | | |
| 2 | Code compiles with no warnings | 1 | | |
| 3 | Clear structure and well-named functions | 2 | | |
| 4 | Comments on any logic that is not obvious | 1 | | |

## Foundations (14 Marks)

| Sr# | Feature | Total Marks | Self Evaluation | Instructor Evaluation |
| ---: | --- | ---: | --- | --- |
| 5 | Dynamic array: (1) push, get and size; (1) doubles its capacity when full, so a push is O(1) amortised | 2 | | |
| 6 | Ring queue: (1) push, pop and size on a circular buffer; (1) get(i) counts from the front; (1) doubles when full without overwriting, copying in front-to-back order | 3 | | |
| 7 | Stack built on the dynamic array (last in, first out) | 1 | | |
| 8 | Hash map: (1) separate chaining, new entries at the end of the chain; (1) buckets double and every entry is reinserted when size / buckets is above 0.75; (1) the specified integer hash; (1) FNV-1a for strings and reuse as an exact set | 4 | | |
| 9 | Bounded min-heap: (1) push with sift up; (1) a larger score replaces the root and sifts down, so the k largest are kept | 2 | | |
| 10 | Stable sort written by you: (1) equal items keep their order; (1) descending reverses the comparison, not the list, and names compare case-insensitively | 2 | | |

## Console, Input Checks and Output (14 Marks)

| Sr# | Feature | Total Marks | Self Evaluation | Instructor Evaluation |
| ---: | --- | ---: | --- | --- |
| 11 | Command parsing: (2) every command of Section 4 is recognised with its arguments; (1) missing or extra arguments print `error: usage:` and the syntax; (1) an unknown word prints `error: unknown command "word"` | 4 | | |
| 12 | Input validation: (1) names (1 to 32 characters from letters, digits, ., _, -; unique; case-sensitive); (1) authors (1 to 16 letters or digits); (1) line text (0 to 200 characters, double quotes, `\"`); (1) paths (absolute, relative, ..) | 4 | | |
| 13 | Required error wording: the messages collected in Section 5.13 match exactly and a failed command changes nothing (marks in proportion to the share that match) | 3 | | |
| 14 | Scripts and time: (1) `papertrail script.txt` and `run <file>` echo each command after its prompt; (1) blank and # lines are skipped, a failed command does not stop the script and merge answers are read from the next line; (1) `now()` advances once per command line, failed ones included, and not for blank lines, comments or merge answers | 3 | | |

## The Explorer (18 Marks)

| Sr# | Feature | Total Marks | Self Evaluation | Instructor Evaluation |
| ---: | --- | ---: | --- | --- |
| 15 | N-ary tree and path table: (1) nodes hold name, type, parent and children; (1) children in creation order and a FileID on files; (1) a hash map from absolute path to node gives O(1) expected lookup | 3 | | |
| 16 | Navigation and limits: (1) pwd and cd (including .. and absolute paths); (1) mkdir, new (starts the document with a root commit) and open; (1) the errors of Section 5.2.1; (1) the limits of 50 documents and 5,000 lines reject the operation and change nothing | 4 | | |
| 17 | Breadcrumb: (1) the prompt follows the W = 40 rule with `root > ... >`; (1) the last segment is always shown | 2 | | |
| 18 | File properties: (1) size = line bytes plus one per line; (1) last modified tick, and the error for a folder | 2 | | |
| 19 | Stars and listing order: (1) star, unstar and their errors; (1) starred files first, then folders, then the other files; (1) ls by name, modified, size and ext; (1) ascending and descending using your stable sort | 4 | | |
| 20 | Recycle bin: (1) rm and bin, with binned items hidden from listings, search, links, similarity and warnings but still counted toward the 50; (1) restore (original parent, fallback to /, `_restored` before the extension until the name is unique); (1) emptybin frees the trees, hash entries, postings and commit references | 3 | | |

## Document Text (24 Marks)

| Sr# | Feature | Total Marks | Self Evaluation | Instructor Evaluation |
| ---: | --- | ---: | --- | --- |
| 21 | AVL insert after a node: (1) placement (right child of the anchor, otherwise left child of the leftmost node of the anchor’s right subtree; anchor 0 is the top); (2) heights, sizes and parent pointers correct after every rotation; (2) single rotations; (2) double rotations | 7 | | |
| 22 | AVL erase: (2) rebalances correctly, including a node with two children; (2) subtree sizes drop on every ancestor up to the root, with or without a rotation | 4 | | |
| 23 | select and rank: (2) select(k) returns the node at line k in O(log N); (2) rank(node) returns its line number in O(log N) | 4 | | |
| 24 | LineIDs and operations: (1) one global LineID counter and one LineID-to-node hash map per document; (1) a fork keeps the same LineIDs; (2) add, insert, edit and delete create InsertLine, DeleteLine and EditLine with the stored fields (old text, old author, prevLineID) so each has an inverse; (1) the line-number errors | 5 | | |
| 25 | Authors and show: (1) the author of a line is the author of its last insert or edit, and authors counts lines per author in order of first appearance; (2) show prints numbered lines with authors; (1) the status line (name, head, lines, staged, links out, backlinks, blocked lines), also for an empty document | 4 | | |

## Staging, Commits and History (20 Marks)

| Sr# | Feature | Total Marks | Self Evaluation | Instructor Evaluation |
| ---: | --- | ---: | --- | --- |
| 26 | Staging and save: (1) edits apply at once and are queued, printing `staged <Operation>(<LineID>)`; (2) save creates a commit (parent, depth, tick, ops) and advances the head and last-modified; (1) `nothing to save` when nothing is staged | 4 | | |
| 27 | discard: (1) applies the inverse of each staged op in reverse order so the text equals the head again, with `nothing to discard`; (1) closing a document or exit neither saves nor discards | 2 | | |
| 28 | Commit DAG, log and view: (1) commits store parents, tick, depth, op queue, Bloom filter and reference count; (1) log prints the first-parent chain marking merge commits; (2) `view <commit>` replays ops oldest-first using a stack, with the error for a commit outside the first-parent history | 4 | | |
| 29 | fork: (2) new FileID and unique name in the same folder, a deep copy of the AVL tree with the same LineIDs and the same head commit; (1) index postings and graph edges copied; (1) refused while changes are staged | 4 | | |
| 30 | common (lowest common ancestor): (2) every ancestor through all parents is stamped with a per-traversal stamp; (1) the deepest common commit is chosen, ties going to the lowest CommitID, with the "ahead" counts and the no-common-ancestor error | 3 | | |
| 31 | Reference counting: (1) counts equal child commits plus document heads; (2) a commit whose count reaches 0 is freed and its parents’ counts drop, cascading upward | 3 | | |

## Merge and Conflict Resolution (26 Marks)

| Sr# | Feature | Total Marks | Self Evaluation | Instructor Evaluation |
| ---: | --- | ---: | --- | --- |
| 32 | Set-up and refusals: (1) refused with staged changes, a binned document, itself or no common ancestor, and `already up to date`; (1) the LCA is found as in Section 5.5; (1) the incoming ops are collected from the first-parent chain; (1) the target’s touched set is found and the ops are replayed oldest-first on a working copy | 4 | | |
| 33 | Replay table: (3) InsertLine rows: skip, insert after the anchor, anchor missing so append at the end with a note; (3) DeleteLine rows: skip, conflict, apply; (3) EditLine rows: skip, conflict, apply | 9 | | |
| 34 | Conflicts: (1) both versions are shown; (2) keep, take and abort work and any other answer asks again; (1) the answer is remembered per LineID; (1) take on delete versus edit re-inserts the line after the DeleteLine’s prevLineID | 5 | | |
| 35 | Merge commit and report: (2) two parents, depth, and ops recorded with the old text taken from the working copy; (1) Bloom filter = OR of both parents plus the applied ops; (1) reference counts, index and graphs updated; (1) the report line `merged <incoming> into <current> as <commit>: A applied, S skipped, K kept, N noted` | 5 | | |
| 36 | Atomic merge: (1) an abort or a failure leaves the target as it was and frees the working copy; (1) a result above 5,000 lines is refused with nothing changed; (1) a script that ends at a prompt aborts the merge | 3 | | |

## Search (28 Marks)

| Sr# | Feature | Total Marks | Self Evaluation | Instructor Evaluation |
| ---: | --- | ---: | --- | --- |
| 37 | B+ tree structure and insert: (2) posting lists sorted by FileID then LineID; (1) order m of at least 3 as a compile-time constant; (2) a leaf split copies the first key of the new leaf up; (1) an internal split moves the middle key up; (1) leaves linked left to right; (1) node fill limits respected | 8 | | |
| 38 | B+ tree deletion: (1) a key is removed from its posting list and leaf; (3) borrow from a sibling that has more than the minimum; (3) merge with a sibling and remove the separator from the parent; (2) a parent that underflows is repaired in turn, leaving no empty leaf and no stale key | 9 | | |
| 39 | Keeping the index current: (2) save and merge update postings per op, one posting per distinct token; (1) an edit changes only the tokens that differ; (1) fork copies postings, emptybin purges them and binned documents are filtered out at query time | 4 | | |
| 40 | Commit Bloom filters: (1) a commit’s filter starts as a copy of its parent’s and adds the tokens of inserted and edited text; (1) a merge commit ORs both parents; (1) deletions and edits never clear bits, so there are no false negatives | 3 | | |
| 41 | The search command: (2) `search <word>` tests the head filters first, then the B+ tree, and prints current line number, author and text in FileID then LineID order; (1) `search <prefix>*` is a leaf range scan with duplicates removed; (1) `no matches` and the error for a malformed term | 4 | | |

## Link Graph and Embeds (12 Marks)

| Sr# | Feature | Total Marks | Self Evaluation | Instructor Evaluation |
| ---: | --- | ---: | --- | --- |
| 42 | Link graph: (2) outgoing and incoming adjacency lists with counts, updated from saved ops, an edge removed when its count reaches 0; (1) unresolved links kept and resolved when a document is created, forked or restored; (1) rm removes a document’s edges and restore re-resolves them | 4 | | |
| 43 | Graph queries: (1) backlinks; (1) `related <h>` by breadth-first search with your ring queue; (1) broken and orphans in FileID order, names for documents in the same folder and absolute paths otherwise | 3 | | |
| 44 | Embed graph and cycles: (2) embed runs an iterative depth-first search with an explicit stack; (1) a self-embed or a cycle prints the required error and stages nothing; (1) save and merge re-check every embed edge, roll back the tentative edges and keep the document staged on failure | 4 | | |
| 45 | Embed display: show expands embeds recursively, indented four spaces per level, prints `[embed cycle skipped]` for a cycle and stops at 8 levels | 1 | | |

## Similarity Checker (9 Marks)

| Sr# | Feature | Total Marks | Self Evaluation | Instructor Evaluation |
| ---: | --- | ---: | --- | --- |
| 46 | Shingles and score: (2) tokens and 3-token shingles that can span lines, with documents of fewer than 3 tokens handled; (2) the score is the larger of the two containment directions, estimated with Bloom filters using the specified hash positions | 4 | | |
| 47 | Top-k report: (1) every pair of live, non-empty documents is compared, the threshold defaults to 80 and binned documents are left out; (1) the k best pairs are kept by the bounded min-heap; (1) report format, stable ties and the no-pair message as specified | 3 | | |
| 48 | False-positive experiment: (1) `fptest bloom <m> <k> <n>` adds w0 to w(n-1) and queries x0 to x9999; (1) it prints the measured rate beside the formula | 2 | | |

## Blocklist (7 Marks)

| Sr# | Feature | Total Marks | Self Evaluation | Instructor Evaluation |
| ---: | --- | ---: | --- | --- |
| 49 | Counting Bloom filter: (2) m counters (default 1,024), k positions, 4-bit counters and an exact hash set behind them; (1) counters stop at 15, the exact set decides, and `fptest counting` also prints the number of saturated counters | 3 | | |
| 50 | Blocklist commands: (1) block and unblock with the specified errors; (1) blocked lists the words sorted with your own sort and the count of exact lookups avoided | 2 | | |
| 51 | Warnings: (1) every add, insert, edit and merged line is checked by whole tokens; (1) `warning: line N contains blocked word "w"` is printed without stopping the edit | 2 | | |

## Testing Tools (12 Marks)

| Sr# | Feature | Total Marks | Self Evaluation | Instructor Evaluation |
| ---: | --- | ---: | --- | --- |
| 52 | Allocation tracker: (2) global `operator new` and `operator delete` overrides (array forms too) and a report at exit; (1) `LEAK: n live allocations` with a non-zero exit, and zero live allocations on the marked scripts | 3 | | |
| 53 | Invariant checker: (1) `check on` and `check off`, `invariants: all ok (checked after N commands)` and `INVARIANT FAILED: name: detail` followed by a stop; (1) AVL trees (balance, sizes, heights, parents, LineID map); (1) the commit DAG (acyclic, depths, reference counts, heads); (1) the B+ tree (key order, node fill, leaf links, postings); (1) Bloom filters, link and embed graphs rebuilt from saved text, and the blocklist | 5 | | |
| 54 | Seeded fuzzer: (1) `fuzz <seed> <count>` uses the specified random generator; (1) it issues valid commands including forks, merges with keep or take, bin, embed and blocklist commands, with the checker on and B+ tree order 3; (1) it writes `fuzz_<seed>.txt`; (1) `run fuzz_<seed>.txt` replays the identical run | 4 | | |

## Report (30 Marks)

| Sr# | Feature | Total Marks | Self Evaluation | Instructor Evaluation |
| ---: | --- | ---: | --- | --- |
| 55 | Path lookup is O(1) expected: (1) bound stated; (1) justified from the path table | 2 | | |
| 56 | select, rank, line insert and erase are O(log N): (1) bounds stated; (2) justified from the height of an AVL tree | 3 | | |
| 57 | B+ tree search is O(logₘ T + postings): (1) bound stated; (2) justified from the tree height and the leaf scan | 3 | | |
| 58 | Bloom filter query is O(k): (1) bound stated; (1) justified | 2 | | |
| 59 | backlinks is O(number of backlinks): (1) bound stated; (1) justified from the incoming list | 2 | | |
| 60 | related and the embed cycle check are O(V + E): (1) bound stated; (2) justified from each vertex and edge being visited once | 3 | | |
| 61 | LCA is O(C) in the commits reachable from the two heads: (1) bound stated; (1) justified from the stamping | 2 | | |
| 62 | view is O(commits on the chain × ops × log N): (1) bound stated; (2) justified | 3 | | |
| 63 | Similarity report is O(P² S + P² log k) for P documents of S shingles each: (1) bound stated; (2) justified | 3 | | |
| 64 | False-positive experiment results: (1) at least three filter sizes, giving m, k and n; (2) the measured rate and the formula rate for each | 3 | | |
| 65 | Explanation of the differences: (2) between filter sizes; (2) between the measured and the formula rates | 4 | | |

## Deductions

| Condition | Penalty |
| --- | --- |
| Use of any STL container or algorithm (vector, list, map, set, `unordered_*`, queue, stack, priority_queue, sort and so on; std::string and iostream are allowed) | -50 Marks for each one used; the rows of the structure it replaces also earn 0 |
| Use of smart pointers (unique_ptr, shared_ptr, weak_ptr) | -20 Marks |
| Code does not compile | Program rows cannot be marked |
| Plagiarism detected | Dealt with under the university’s academic integrity policy |
