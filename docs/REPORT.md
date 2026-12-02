# PaperTrail implementation report

## Build and run

Run these commands from the project directory with a C++17 compiler and Make.

    make
    make test
    ./build/papertrail

The program accepts commands at the prompt. Run a file with `./build/papertrail path/to/script.txt` or use `run path/to/script.txt` at the prompt. To reproduce the seeded stress test, enter `fuzz 42 5000`. Replay the resulting file from a fresh process with `./build/papertrail fuzz_42.txt`.

## Complexity

| Operation | Bound | Reason |
| --- | --- | --- |
| Path lookup | O(1) expected for a canonical path | A hash table maps paths directly to tree entries. Paths involving parent traversal use one lookup per segment. Hashing also reads the path characters. |
| AVL select, rank, insert, and erase | O(log N) | Select compares a rank with the left subtree size. Rank follows parent pointers and adds the sizes of skipped subtrees. Insert and erase repair heights, sizes, and balance along one path. An AVL tree of N nodes has height O(log N) because the minimum node count at height h is one plus the minimum counts at heights h−1 and h−2. This grows at least as quickly as the Fibonacci sequence. The LineID map gives expected O(1) anchor lookup. |
| B+ tree exact lookup | O(logₘ T + postings) | The B+ tree stays balanced and enforces a minimum child count, so its height is O(logₘ T). A descent chooses one child at each level. At the leaf, the command scans the matching posting list in order. Whole-command cost also includes testing live document filters and obtaining each displayed line's current AVL rank. |
| B+ tree prefix lookup | O(logₘ T + q + p log(q + 1)) | The first descent finds the lower bound. Leaf links supply the q matching posting lists. A heap merges the p postings in FileID and LineID order and removes duplicates as they are emitted. |
| Bloom filter query | O(k) for a hashed token | The query computes two hashes, then checks at most k positions. Hashing the token costs O(token length). |
| Backlinks | O(number of backlinks) | The command walks the current document's incoming adjacency list once. |
| Related documents and embed cycle checks | O(V + E) | BFS and iterative DFS mark vertices as they visit them. Each traversal inspects each reachable outgoing edge at most once. |
| Lowest common ancestor | O(C) | The two ancestry traversals stamp each reachable commit once per head. A pass over the stamped commits selects the deepest common ancestor and breaks ties by CommitID. |
| Historical view | O(commits on the chain × ops per commit × log N), before output | The stack orders the first-parent chain for replay. Each of C commits has at most A operations, so replay is bounded by O(C × A × log N) for nontrivial histories. More precisely, if there are B total operations, walking and replaying cost O(C + B log(N + 1)), where N is the maximum replay size. Output adds a pass over the resulting lines. |
| Similarity scoring and ranking | O(P²S + P² log k) | There are O(P²) document pairs. Each direction tests up to S distinct shingles against a fixed-hash Bloom filter and an exact hash set. The bounded heap stores at most k pairs and a replacement sifts down through at most O(log k) levels. With k = 1 each replacement is constant-time. Computing the fork-related annotation also traverses the histories of the reported pairs. |

The document's AVL tree follows working text. Search postings, commit filters, and graph edges follow saved text. Save and merge check new embed edges before publishing changes. Merge works on a copy of the target text so `abort` can leave it untouched.

## Bloom-filter experiments

Each run inserted 64 synthetic words with 7 hash positions per word and queried 10,000 disjoint words. The plain filter stores bits. The counting filter stores counters and uses a positive counter for the corresponding membership test.

| Bits or counters | Formula | Plain measured | Counting measured | Saturated counters |
| --- | ---: | ---: | ---: | ---: |
| 320 | 13.78% | 17.54% (1,754) | 17.54% (1,754) | 0 |
| 640 | 0.82% | 0.83% (83) | 0.83% (83) | 0 |
| 1,280 | 0.02% | 0.04% (4) | 0.04% (4) | 0 |

Increasing the filter size leaves more positions unset, which reduces the probability that a query finds all seven positions already occupied. The formula assumes ideal hash behavior. The experiment uses deterministic FNV-1a and 32-bit djb2 with structured synthetic inputs, so its measured rates can differ. Both filter variants gave the same results because the experiment used inserts only and both used the same hash positions.

To reproduce the table, run `fptest bloom 320 7 64`, then repeat with 640 and 1,280. Replace `bloom` with `counting` for the counting-filter runs.
