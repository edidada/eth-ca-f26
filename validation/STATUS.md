# CA Fall 2026 Lab1 implementation status

Official specification: https://safari.ethz.ch/architecture/fall2026/lib/exe/fetch.php?media=lab1_ca_fall2026.pdf

The starter is not a completed lab. This branch begins implementation with dirty-bit preserving LRU cache operations and dirty-victim reporting. Original course inputs and run.py remain intact.

Remaining required work:

- Task 1: unified 512-set/16-way L2, 16 MSHRs, 15-cycle hits, independent I/D stalls and canceled instruction fills.
- Task 2: eight-bank DRAM, full future bus/bank reservations, FR-FCFS arbitration and 160/260/360-cycle idle miss latencies.
- Task 3: integrate dirty eviction events through L1/L2 and asynchronous DRAM writes, including specified insertion ordering.
- Task 4: periodic bank/row refresh requests with priority, bank blocking and command reservations.
- Remote architectural regression against pristine starter, independent cycle assertions, all four writeback/refresh configurations.
- Measured writeback/refresh comparison and required PDF report; archive final SHA Actions evidence in langnote catalog.

The cache workflow verifies only cache primitives and simulator compilation. A green result does not establish completion of Tasks 1-4.
