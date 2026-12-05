# CA Fall 2026 Lab1 implementation status

Official specification: https://safari.ethz.ch/architecture/fall2026/lib/exe/fetch.php?media=lab1_ca_fall2026.pdf

Implemented: unified 512-set/16-way L2, 16 MSHRs, delayed hit/fill events, future bus/bank reservations, FR-FCFS arbitration, dirty L1/L2 eviction writes, configurable refresh queue, pipeline I/D stalls and cancellation of wrong-path L1 instruction fills. Original course input files and run.py remain unchanged.

Remote checks cover cache dirty/LRU invariants, closed/hit/conflict timing, concurrent-bank data-bus contention, MSHR exhaustion, refresh blocking, and architectural regression against the pristine starter across all four macro configurations. Inspect the final commit's Actions run before asserting its result.

Remaining acceptance work: broader independent arbitration/writeback/cancellation cycle oracles, performance analysis and required PDF report, final SHA evidence archive and catalog update. This implementation is not yet recorded as a completed Lab.
