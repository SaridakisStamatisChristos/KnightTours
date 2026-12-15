# KnightTours — exact closed knight-tour counter

**Verified:** all 36 ordered boards, independent oracle, and three default runs locally and on CI passed. Official grading remains on the consumer machine.

## Build and run

Tested with GCC 14.2.0, C++20, on x86-64 Linux.

```sh
g++ -std=c++20 -O3 -march=native -pthread knight_tours.cpp -o knight_tours
```

Run `./knight_tours` for the standard board, `./knight_tours --board R C` for dimensions 3–8, and `./knight_tours --crosscheck` for independent verification. Optional `--threads N` controls join workers (1–64). Board invocations emit exactly two lines on stdout; diagnostics, fixed counts and timings go to stderr. No data files or network are used by the executable.

## Exactness derivation

A tour is a connected spanning degree-two edge set of the knight graph. Normalize the dimensions and split along the longer axis. In each half enumerate all acyclic internal edge sets with degree at most two and sufficient available crossing degree. Every component is a path, including a possible singleton. Record its boundary degree deficits and endpoint pairing, grouping identical records with integer multiplicity. A cycle cannot contain a proper closed component inside either half.

The cut graph separates by local checkerboard color. Enumerate all crossing subsets of degree at most two independently in each color and index them by left deficits. Their disjoint union uniquely determines the right deficits. For a compatible pair of types and a crossing subset, fix the outer stub order, contract all inner paths and outer singleton paths, and reject any detached cycle. The remaining graph is a perfect matching of outer nontrivial path endpoints. A complete tour exists exactly when this matching and the outer path matching form one alternating cycle. If no such endpoints exist, test the contracted cycle directly. Cache the sum of compatible outer-signature weights for each induced matching; multiply by the inner multiplicity. This is equivalent to explicitly testing every pair of path-cover signatures, with no approximations. Horizontal mirroring and, for equal halves, exchanging halves group type pairs; multiply by the number of distinct images of each canonical pair. Each original tour is counted once.

For every nonidentity board permutation, generate all edge orbits. A fixed edge set is a union of whole orbits. Enumerate choices meeting degree two at every vertex, rejecting proper cycles as edges are inserted. Burnside's lemma gives the class count as the sum of all fixed counts divided by group size.

The second counter constructs adjacency independently, walks individual Hamiltonian paths from one corner, fixes orientation by its two neighbors, and checks lexicographic minimality of each normalized cycle among all transformed cycles. It shares no path-cover, join, or edge-orbit counting logic. Residual degree pruning cannot discard a completion.

Reference: B. D. McKay, *Knight's Tours of an 8 × 8 Chessboard*, Technical Report TR-CS-97-03 (1997), https://users.cecs.anu.edu.au/~bdm/papers/knights.pdf.

## Observed local qualification

- GCC 14.2.0; virtualized AMD EPYC 9V74, five visible logical CPUs, four-CPU quota, 4 GiB container memory; no GPU. Not a consumer-machine benchmark.
- 26/26 ordered boards of at most 36 squares passed the independent cross-check (0.17 s, peak RSS 2,312 KiB). UBSan cross-check passed.
- All 35 non-default boards completed, matched the baseline, and passed transpose and zero-case checks. Thread-count consistency verified at 1, 4, 16 and 64 workers on 6 × 6.
- Local default runs: 213.49, 212.66, 210.60 s; peak RSS 394980, 394968, 394972 KiB respectively. All exit 0 with exact outputs. First run overlapped other local workloads. Peak tracked heap 402653216 bytes.
- Extra tests: 1,204,285 matching predicate comparisons and 94 nonidentity fixed-count comparisons, zero mismatches.
- CI default runs: 151.20, 152.88, 151.60 s; peak RSS at most 396876 KiB. All exit 0 with exact outputs.
- 649 source lines, maximum length 112, no prohibited numeric literals. Exact integer arithmetic, checked accumulated counts, ordinary-heap limit 12 GiB. OS RSS includes additional stack/runtime overhead and is measured externally by GNU time.
- Baseline exceeded a local 600 s cutoff; it is not the submitted executable. Open tours are not implemented in this closed-tour submission.

The CI workflow captures raw stdout, stderr, exit statuses and timing on a single runner per full qualification job. Expected answers appear only in the external verification workflow, never in the counter.

[Actual raw outputs](RAW_OUTPUTS.txt) · [Successful CI](https://github.com/SaridakisStamatisChristos/KnightTours/actions/runs/49639989211) · [89 original evidence files](https://github.com/SaridakisStamatisChristos/KnightTours/actions/runs/49639989211/artifacts/16928465265).
