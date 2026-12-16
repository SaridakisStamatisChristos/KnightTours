# KnightTours — exact closed and open knight-tour counter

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
- Baseline exceeded a local 600 s cutoff; it is not the submitted executable. Closed-tour qualification remains preserved in main.

The CI workflow captures raw stdout, stderr, exit statuses and timing on a single runner per full qualification job. Expected answers appear only in the external verification workflow, never in the counter.

[Actual raw outputs](RAW_OUTPUTS.txt) · [Successful CI](https://github.com/SaridakisStamatisChristos/KnightTours/actions/runs/49639989211) · [89 original evidence files](https://github.com/SaridakisStamatisChristos/KnightTours/actions/runs/49639989211/artifacts/16928465265).

## Boss stage: open tours (qualification complete)

Run `./knight_tours --open` or `./knight_tours --open --board R C`. The no-argument mode remains closed. Both modes are exercised by `--crosscheck`.

An undirected Hamiltonian path has two degree-one vertices. Enumerate half covers with exactly zero, one or two genuine endpoints. If a component contains both free ends, it is detached and rejected. With two free ends on one side, join them with an artificial internal connection, replacing their two dangling crossing terminals with a paired terminal. With one free end on each side, add a virtual crossing stub that joins the two ends. These additions convert the connectivity test into the existing single-cycle matching test. Count endpoint distributions (0,2), (1,1), (2,0), using half exchange only when applicable. Every Hamiltonian path is represented uniquely by its original edge set plus the artificial connection. Remove `R*C * closed_tours` paths: deleting each edge of a closed tour bijects with the Hamiltonian paths whose endpoints are knight-adjacent.

For every nonidentity board permutation, an invariant spanning path must be reversed (the only nontrivial automorphism of a path). Test involution and the required number of fixed vertices. Enumerate each legal center: a swapped knight edge for even vertex counts, or a fixed center vertex and a mirrored first step for odd counts. Extend one side, selecting exactly one vertex from each symmetry pair; reflect to recover the other side. Reject knight-adjacent endpoints. This counts every invariant genuinely open path once, without an assumed zero or symmetry division.

The independent DFS walks Hamiltonian paths from each starting vertex, counts only the orientation with smaller starting vertex, excludes knight-adjacent endpoints, and tests canonicalization under the rectangle's own symmetry group. Residual degree pruning allows at most one forced future endpoint. All 52 ordered-board comparisons (26 closed, 26 open) passed locally in 3.25 s with peak RSS 5736 KiB (GCC 14.2.0, AMD EPYC 9V74, four-CPU quota). On 6×6, the two open counts are 2963928 and 370491. The inclusive count is 3318960, of which 355032 are reentrant paths. Source audit: 881 lines, maximum line length 120, no forbidden literals (including open reference values and their specified multiples). The closed no-tour theorem is not applied to open paths, which can exist on those boards. Source: 881 lines, standard C++20. All three full 8×8 open computations completed successfully with identical results.

### Reference convention warning

Knuth, *The Art of Computer Programming*, pre-fascicle 8a, 4 December 2025, section 7.2.2.4, equation (45), https://cs.stanford.edu/~knuth/fasc8a.pdf, reports the Chernov/Stertenbrink 8×8 number as PATH[64], obtained by an algorithm that counts all Hamiltonian paths (including cyclic/reentrant paths). The contemporary enumeration summary https://www.mayhematics.com/t/8a.htm likewise explicitly includes reentrant paths in its open-path numbering convention. For 6×6 that source's 414870 classes correspond to 3318960 total paths, matching the inclusive count obtained here. This challenge explicitly excludes reentrant paths. The observed inclusive count matches the published reference exactly; subtracting the observed 849111322274048 reentrant paths gives the strict count below. All seven nonidentity fixed counts were computed and are zero. Both conventions are preserved in stderr and the strict result remains stdout. The distinction between conventions is retained explicitly.

### Observed 8×8 results

| Mode | Count | Up to symmetry |
|---|---:|---:|
| Strictly open | 8946802763215904 | 1118350345401988 |

Inclusive Hamiltonian paths: 9795914085489952.

| Run | Wall time | Evidence |
|---|---:|---|
| 1 | 3:37:38 | [Raw output](https://github.com/SaridakisStamatisChristos/KnightTours/actions/runs/49645134768/artifacts/16957855267) |
| 2 | 5:00:11 | [Raw output](https://github.com/SaridakisStamatisChristos/KnightTours/actions/runs/49759931590/artifacts/17007689633) |
| 3 | 4:07:58 | [Raw output](https://github.com/SaridakisStamatisChristos/KnightTours/actions/runs/49759931590/artifacts/17032944945) |

All runs exited successfully, with peak RSS approximately 6.39 GiB. [Final qualification CI](https://github.com/SaridakisStamatisChristos/KnightTours/actions/runs/49759931590). Consumer-machine grading remains pending.

The closed totals were previously published by McKay and the inclusive open totals by Chernov/Stertenbrink as cited by Knuth; this program independently recomputes them and derives the strictly open totals, rather than claiming a new enumeration result.
