---
name: "hlsc-dev"
description: "Guides synthesizable HLS C/C++ development. Invoke when writing, reviewing, or refactoring HLS C modules, testbenches, or compute kernels."
---

# HLS C Development

Use this skill when writing, reviewing, or refactoring HLS C/C++ code under `src/HlsC`, especially compute kernels, stream-processing blocks, fixed-point arithmetic, and testbenches.

## Project Code Style

- Prefer synthesizable C++ written as small stateful classes with a public `run()` method.
- Keep persistent hardware state as private class members, usually with a trailing underscore.
- Use explicit-width Algorithmic C types such as `ac_int<W, Signed>` instead of plain `int` for hardware-visible values.
- Use `ac_channel<T>` for streaming interfaces and internal pipeline connections.
- Prefer non-blocking channel reads when a pipeline stage may stall, and blocking writes when producing required downstream data.
- Keep protocol packets in small `struct` types, grouped by interface meaning rather than by implementation convenience.
- Put reusable bit manipulation, clipping, mapping, and arithmetic helpers in inline functions.
- Use fixed-point scaling explicitly in names or comments, for example values scaled by 256.
- Decode packed bus words with `.slc<W>(offset)` and construct packed fields with `set_slc()` where possible.
- Use finite-state-machine style control for multi-cycle behavior instead of dynamic allocation or unsynthesizable control flow.
- Reset per-transaction context in a dedicated helper instead of scattering state initialization across the datapath.
- Keep top-level code mostly structural: instantiate stages, connect channels, and call each stage once per `run()`.
- Avoid STL containers, heap allocation, recursion, virtual dispatch, exceptions, and other constructs that are usually unsuitable for HLS synthesis.
- Protect simulation-only checks with `#ifndef __SYNTHESIS__`.

## HLS Design Rules

- Think in cycles, FIFOs, valid data, backpressure, and bounded storage rather than only sequential software behavior.
- Every loop should have clear static bounds or documented synthesis expectations.
- Arrays used in parallel datapaths should have intentional banking or partitioning decisions.
- Arithmetic width growth must be deliberate: widen before multiply, accumulation, division, and signed shifts.
- Check signedness at every cast between packed fields and arithmetic values.
- Prefer simple helper functions that expose hardware intent over clever expressions.
- Separate data fetch, compute, and writeback behavior when the block naturally has pipeline stages.
- Keep magic constants named unless they directly represent small bit widths, masks, or protocol literals.
- Document latency-sensitive assumptions near the code that depends on them.

## Testbench Expectations

- Put HLS C testbenches under `src/HlsC/tb`.
- Build small deterministic tests first, then randomized regression tests.
- Compare hardware-style outputs against a simple golden model that uses normal C++ or Python semantics.
- Test valid and invalid boundary cases, stream stalls, empty inputs, first transaction, last transaction, and reset-like context transitions.
- Keep testbench code separate from synthesizable code; simulation helpers should not leak into the kernel.

## Recommended HLS Libraries

- Use `https://github.com/hlslibs/` as the first reference for Algorithmic C and MatchLib-style HLS utilities.
- `ac_types` provides fixed-width integer and fixed-point datatypes such as `ac_int`.
- `ac_math` provides synthesizable math functions, including division and other arithmetic helpers.
- `ac_dsp` is useful for signal-processing style kernels.
- `ac_ml` is relevant for ML-oriented HLS building blocks.
- `matchlib_connections` is useful when studying latency-insensitive channels and more advanced communication patterns.
- `hls_tutorials` is useful for examples and recommended HLS coding idioms.

## Review Checklist

- Confirm all hardware-visible types have explicit width and signedness.
- Confirm all channel reads and writes have a clear blocking or non-blocking reason.
- Confirm every persistent state variable is initialized and reset for the intended transaction boundary.
- Confirm packed bit fields use correct offsets, widths, and signed conversions.
- Confirm loops, arrays, and buffers are synthesis-friendly and have bounded resource implications.
- Confirm top-level interfaces and internal stage connections are stable before optimizing pragmas.
- Confirm testbench coverage includes normal flow, stalls, boundary values, and final output draining.

## When Unsure

- Start with a simple functional version that is easy to verify.
- Add HLS pragmas only after correctness is clear.
- Record the reason for each optimization: throughput, latency, memory bandwidth, DSP usage, or BRAM banking.
- Prefer readable hardware intent over compact software style.
