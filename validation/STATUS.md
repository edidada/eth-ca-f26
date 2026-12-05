# CA Fall 2026 Lab1 implementation status

Official specification: https://safari.ethz.ch/architecture/fall2026/lib/exe/fetch.php?media=lab1_ca_fall2026.pdf

Implemented: unified 512-set/16-way L2, 16 MSHRs, delayed hit/fill events, future bus/bank reservations, FR-FCFS arbitration, dirty L1/L2 eviction writes, configurable refresh queue, pipeline I/D stalls and cancellation of wrong-path L1 instruction fills. Original course input files and run.py remain unchanged.

Remote checks cover cache dirty/LRU invariants, closed/hit/conflict timing, concurrent-bank data-bus contention, MSHR exhaustion, refresh blocking, and architectural regression against the pristine starter across all four macro configurations. Inspect the final commit's Actions run before asserting its result.

Acceptance includes exact arbitration oracles for row-hit, read/write and memory/fetch priority, final-cycle cross-block/same-block redirect checks, and same-cycle MSHR reuse. The workflow generates results/report_writeback_refresh.pdf from all four measurement JSON files. Download the lab1-results artifact for the report and raw data.

Public self-study scope is implemented and covered by the listed deterministic checks; private grading and exhaustive timing equivalence are unverified. Optional extra-credit cache exploration is excluded. The final successful run, report rendering review and catalog entry are archived in langnote/courses/lab-reports/CA-lab1-analysis.md.
