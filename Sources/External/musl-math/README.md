# musl libm subset (the engine's portable math)

From musl 1.2.6 (https://musl.libc.org/releases/musl-1.2.6.tar.gz, sha256
`d585fd3b613c66151fc3249e8ed44f77020cb5e6c1e635a616d3f9f82460512a`), MIT, see
`COPYRIGHT`: from `src/math/`, `sin`, `cos`, `tan`, `asin`, `acos`, `atan`,
`atan2`, `exp`, `log` and `pow` with the helpers and tables they use
(`__sin`, `__cos`, `__tan`, `__rem_pio2`, `__rem_pio2_large`, `exp_data`,
`log_data`, `pow_data`, `__math_*`).

Why: gameplay runs in lockstep on every machine of a network game, and demos and
saves replay it, so a float has to come out the same to the last bit everywhere.
Each C library (glibc, the MinGW CRT, macOS's) gives its own last bit for these
functions; built from the same source, with the engine's flags (no FMA
contraction, no fast-math), they agree. The gameplay code (`Sources/Entities`, the
engine's `Sin`/`Cos`/`ATan2`... in `Engine/Math/Functions.h`, `Quaternion.h`)
calls them as `se1m_sin` and so on (`se1m.h`); rendering, sound and the menus
keep the C library's.

Changes from musl:
- `libm.h` is musl's `src/internal/libm.h` trimmed to this subset: no long
  double, no `endian.h` or `fp_arch.h`.
- `se1m_names.h` (ours) renames every function to `se1m_*` and the inner helpers
  out of the C library's reserved names, and stands in for musl's `<features.h>`
  in the `*_data.h` headers.
- `__FP_FAST_FMA` is `SE1M_FAST_FMA` (0) in `log.c`, `pow.c`, `log_data.c` and
  `log_data.h`: musl takes a fused multiply-add path where the compiler says FMA
  is fast, which would change the last bits between machines.

32-bit x86 builds use SSE2 for float math (`-msse2 -mfpmath=sse`, see
`Sources/CMakeLists.txt`): the x87 FPU rounds in its own way and wouldn't match.
