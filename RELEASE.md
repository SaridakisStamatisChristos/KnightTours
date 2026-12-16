# KnightTours v1.0.1

Qualified source baseline: `ec4cbb975c739daed9a1d7674255d2ef28ceb8d0`.
Frozen reference: `reference/v1.0.0-qualified` at `e0d3c03538dac09b72ce9ef77e132f93855c021b`.
Qualified C++ source blob: `c06474acb0a1d03b90f21045c641631448656509`.

## Exact 8×8 results

| Mode | Count | Up to symmetry |
|---|---:|---:|
| Closed | 13267364410532 | 1658420855433 |
| Strictly open | 8946802763215904 | 1118350345401988 |

Inclusive Hamiltonian paths: 9795914085489952. Closable paths: 849111322274048. All seven nonidentity strictly open fixed counts are zero.

## Qualification

All 52 small-board crosschecks passed. Three full open runs returned identical counts in 3:37:38, 5:00:11 and 4:07:58, with approximately 6.39 GiB peak RSS. Closed qualification achieved under ten minutes. Performance tiers remain provisional pending official consumer-machine grading.

Evidence: [closed qualification](https://github.com/SaridakisStamatisChristos/KnightTours/actions/runs/49639989211), [open run 1](https://github.com/SaridakisStamatisChristos/KnightTours/actions/runs/49645134768/artifacts/16957855267), [open run 2](https://github.com/SaridakisStamatisChristos/KnightTours/actions/runs/49759931590/artifacts/17007689633), [open run 3](https://github.com/SaridakisStamatisChristos/KnightTours/actions/runs/49759931590/artifacts/17032944945). GitHub Actions artifacts may expire.

This release commit records the qualified baseline without changing executable source. A GitHub tag and release object are separate publication operations.

## v1.0.1 changes

Updated README with observed boss-stage results and all three evidence links; credited McKay and Chernov/Stertenbrink (as cited by Knuth); expanded the CI forbidden-literal audit to include both strictly open totals. The executable source is unchanged and the expanded audit passed. No full enumeration rerun was performed.
