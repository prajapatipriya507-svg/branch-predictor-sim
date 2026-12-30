# branch-predictor-sim

A trace-driven branch predictor simulator written in C++20. I built this from scratch to understand how modern CPU front-ends handle conditional branches and to see the actual tradeoff between prediction accuracy and hardware SRAM size.

Currently implements three classic predictors:
- **Bimodal** (local 2-bit saturating counters)
- **Gshare** (`PC >> 2` XORed with a Global History Register)
- **Tournament Hybrid** (runs Bimodal and Gshare in parallel with a 2-bit chooser MUX)

## Why I built it

Every time a pipelined CPU mispredicts a branch, it has to flush everything in flight and waste cycles. On paper, throwing more SRAM at a predictor sounds like an easy fix—until you realize simple local tables can't track correlated branches no matter how big you make them.

I wanted to model the actual hardware rules in C++ instead of just writing math formulas:
- **Read-before-write:** `predict()` reads the table state *before* `update()` modifies any counter or shifts the `GHR`.
- **Exact bit budgets:** Tracking SRAM usage in actual bits/Kbits (instead of just comparing table heights) so the benchmark is an apples-to-apples iso-area comparison.
- **Modular design:** A single `BranchPredictor` base class (`include/predictor.hpp`) so `main.cpp` doesn't care which predictor it's running.

## Results (100K synthetic trace)

I wrote a quick Python script (`scripts/benchmark_sweep.py`) to generate a 100,000-branch trace mixing nested loops (40%), correlated `if/else` chains (35%), 3-step periodic toggles (15%), and noisy branches (10%). Then it sweeps table sizes from `m=5` up to `m=16` and plots **MPKI vs. SRAM budget**.

![MPKI vs SRAM Budget](docs/mpki_vs_sram.png)

### What actually stood out in the graph

- **Bimodal stayed completely flat (~47.5 MPKI):** Going from 64 bits all the way up to 128 Kbits changed nothing. Because the synthetic trace only uses 64 distinct branch PCs, capacity wasn't the bottleneck—history was. Local counters just oscillate on correlated `if/else` and `T, T, N` patterns.
- **Gshare cut MPKI by ~40% immediately (~28.5 → 25.5 MPKI):** Even a tiny Gshare beat a huge Bimodal by ~19 MPKI. There's a small bump around `2^1` Kbits because the sweep increased `GHR` length (`n`) at the same rate as `m`, causing warm-up aliasing before the table got wide enough past `2^3` Kbits.
- **Tournament won at low SRAM, then tied Gshare (~25.4–25.7 MPKI):** Below 8 Kbits, the chooser table earned its keep by routing loops to Bimodal and correlated branches to Gshare. Once the budget hit 8–32 Kbits, standalone Gshare caught up—showing why spending extra area on a 3rd table has diminishing returns if the main PHT is already big enough.

## Project layout

```text
branch-predictor-sim/
├── include/
│   ├── predictor.hpp       # Base interface + accuracy/MPKI counters
│   ├── bimodal.hpp
│   ├── gshare.hpp
│   └── tournament.hpp
├── src/
│   ├── main.cpp            # Trace reader & CLI runner
│   ├── bimodal.cpp
│   ├── gshare.cpp
│   └── tournament.cpp
├── scripts/
│   └── benchmark_sweep.py  # Generates 100K trace, sweeps m=5..16, plots graph
├── traces/
│   └── test.trace          # 32-branch sanity check trace (Bimodal=10, Gshare=6, Tournament=5)
└── docs/
    └── mpki_vs_sram.png
