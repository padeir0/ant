<!-- MIT License — Copyright 2025 Artur Iure Vianna Fernandes -->
# Benchmark

Machine: linux x64, AMD EPYC 9V45 96-Core Processor; Node v24.24.0; cc (Debian 14.2.0-19) 14.2.0.

12 games, cap 32000, single worker, C process start/assembly included. Stage-26 legacy programs are converted in a temporary directory only.

| Repeat | JS seconds | C seconds | Speedup | Actual cycles |
|---:|---:|---:|---:|---:|
| 1 | 18.550 | 0.749 | 24.8× | 377964 |
| 2 | 18.062 | 0.734 | 24.6× | 377964 |

All compared outcomes were identical.
