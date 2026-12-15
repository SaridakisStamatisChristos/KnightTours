# KnightTours — exact closed knight-tour counter

**Qualification:** implementation and small-board validation complete; full default-run qualification is not yet established. No performance tier is claimed.

## Build and run

Tested with GCC 14.2.0, C++20, on x86-64 Linux.

```sh
g++ -std=c++20 -O3 -march=native -pthread knight_tours.cpp -o knight_tours
```

Run `./knight_tours` for the standard board, `./knight_tours --board R C` for dimensions 3–8, and `./knight_tours --crosscheck` for independent verification. Optional `--threads N` controls join workers (1–64). Standard board invocations emit exactly two lines on stdout; diagnostics, fixed counts and timings go to stderr. No data files or network are used by the executable.

## Exactness derivation

The knight graph has one vertex per square and one undirected edge per legal move. A Hamiltonian cycle corresponds bijectively to a connected spanning degree-two edge set. Normalize the board dimensions and split along the longer axis. In each half enumerate all acyclic internal edge sets with degree at most two and sufficient available crossing degree. Every component is a path, including a possible singleton. Record its boundary degree deficits and endpoint pairing, grouping identical records with integer multiplicity. A cycle cannot contain a proper closed component inside either half.

The cut graph separates by the two local checkerboard colors. Enumerate all crossing subsets of degree at most two independently in each color and index them by left deficits. Their disjoint union uniquely determines the right deficits. For each compatible half-type pair and crossing subset, contract each internal path to a connection between its two crossing stubs. Both sides induce perfect matchings on the crossing edges. Their union is a single alternating cycle exactly when the original edge set is connected. Multiply the two path-cover multiplicities for each successful join. Horizontal mirroring and, for equal halves, exchanging halves permit grouping type pairs; multiply by the number of distinct images of each canonical type pair. This counts edge sets once, without orientation or starting-point factors.

For each nonidentity board permutation, generate all edge orbits. A fixed edge set is a union of whole orbits. Enumerate orbit choices meeting degree two at every vertex, rejecting proper cycles as edges are inserted. This computes each fixed count, including zero values, independently of the identity join. Burnside's lemma gives the class count as the sum of all fixed counts divided by group size.

The second counter constructs adjacency independently, walks individual Hamiltonian paths from one corner, fixes orientation using the corner's two neighbors, and checks whether each normalized cycle is lexicographically minimal among all transformed cycles. It shares no path-cover enumeration, join, or orbit counting logic with the primary method. Residual degree pruning cannot discard a completion.

Reference: B. D. McKay, *Knight's Tours of an 8 × 8 Chessboard*, Technical Report TR-CS-97-03 (1997), https://users.cecs.anu.edu.au/~bdm/papers/knights.pdf.

## Observed local qualification

- GCC 14.2.0; virtualized AMD EPYC 9V74, five visible logical CPUs, four-CPU quota, 4 GiB container memory; no GPU used. This is not a consumer-machine benchmark.
- All 26 ordered boards of at most 36 squares passed the independent cross-check; measured wall time 0.19 s, peak RSS 2,304 KiB (GNU time).
- All 35 non-default board invocations completed, all transposes matched and all required impossible boards returned zero. The 7 × 8 run took 42.67 s, peak RSS 26,328 KiB, with two join threads and concurrent workloads.
- The first default run's half enumeration produced 70,433,448 covers and 7,934,470 signatures, matching the reference's independently reported intermediates; this alone does not establish the final result.
- 571 source lines, maximum line length 112, no prohibited numeric literals; integer arithmetic with overflow checks. A process-wide ordinary-allocation tracker reports peak tracked heap and enforces a 12 GiB cap. OS RSS includes additional stack/runtime overhead and is measured externally by GNU time.
- The full run and three repetitions must be completed and checked before any claim of passing. Open tours remain locked.

The qualification workflow captures raw stdout, stderr, exit statuses and timing on a single runner per full qualification job. Expected answers appear only in the external verification workflow, never in the counter.
