# Lilt C++ Spring Animation Engine Reference

## Architecture Summary

- **`lilt::Spring`**: `{ float response; float damping; bool ease; }`
- **`lilt::Scheduler`**: Static pool `Value* active_[96]`. `step(dt)` advances active values using `1/240s` semi-implicit Euler substeps (or `expNeg` for `ease = true`) and removes settled values in `O(1)` via tail-swap.
- **`lilt::Value`**:
  - `set(x)`: animates toward `x`.
  - `jump(x)`: snaps immediately and stops velocity.
  - `shift(d)`: offsets `current_` by `d` while keeping `target_` (used for layout/wave transitions).
  - `kick(v)` / `bump(px)`: adds velocity impulse for bounce/shake/boundary feedback.
  - `setParent(p)`: hierarchical offset composition (`get() = current_ + parent_->get()`).
- **`lilt::Cursor`**:
  - `moveTo(x, y, w, h)`: assigns `CursorLead` to the leading edge and `CursorTrail` to the trailing edge along each axis.
  - `triggerPressRelease()`: snaps `press_` to `1.0` then releases with `CursorRelease`.
  - `leap()`: `lift_.bump(3.0f)` for screen transitions.
  - `nudge(dx, dy)`: `shiftX_/shiftY_.bump(...)` for directional feedback.
- **`lilt::Marquee`**:
  - 4-phase state machine: `HoldStart (1s)` -> `Forward (24 px/s)` -> `HoldEnd (1s)` -> `Back` (spring return to `0`).

## Checklist When Porting to a New C++ Project

- [ ] Include `<cstdint>`, `<cstddef>`, `<cmath>`.
- [ ] Keep `MAX_ACTIVE` sized to `>= 2x` the maximum simultaneous animating values on screen (default `96`).
- [ ] Never store `lilt::Value` inside a `std::vector` that reallocates while animating; keep `Value` in fixed arrays or stable class members.
- [ ] Clamp frame `dt` to `[0.001f, 0.05f]` before calling `lilt::Scheduler::step(dt)`.
