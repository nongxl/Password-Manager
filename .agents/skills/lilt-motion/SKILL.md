---
name: lilt-motion
description: >-
  Port and apply the lilt spring-physics UI animation system (SwiftUI-style springs,
  zero-heap-allocation scheduler, 4-edge stretching cursor, wave-staggered scrolling,
  rubber-band overscroll, SlideLeft/Sheet transitions, pixel marquee, loading/result marks)
  to embedded C++ (ESP32/Arduino/M5Stack/LovyanGFX/M5GFX) or other GUI projects.
  Use when the user asks to add lilt animations, spring physics, fluid transitions,
  or tactile UI feedback across screens and interactions.
---

# Lilt Motion System

The `lilt` motion system drives **every moving UI element** with one unified SwiftUI-style spring model (`Response`, `Damping`, `Ease`), zero per-frame heap allocation, and non-blocking interruptible interactions.

## Core Design Principles

1. **Everything Springs**: Transitions, cursors, list rows, scroll thumbs, badges, and error shakes all use `lilt::Value` driven by `lilt::Spring`.
2. **Interruptible & Responsive**: Key presses immediately update spring targets or kick velocities; animations never block input polling.
3. **Zero Heap Allocation**: A fixed-size static scheduler (`active[96]`) tracks only moving values; settled values detach automatically and cost 0 CPU.
4. **Pure `float32` Math**: Exponential easing uses a `(2,2)` Padé approximant (`expNeg`) to avoid software `double` math on MCUs.
5. **Retained Frame Rendering**: Views cache the active screen's state so `animateFrame()` can cleanly redraw the full frame (background -> clipped content -> top bar -> cursor) onto a single offscreen canvas.

## SwiftUI Spring Presets

| Preset | Response (s) | Damping | Ease | Primary Usage |
| :--- | :--- | :--- | :--- | :--- |
| `Default` | `0.29` | `0.75` | `false` | List items, layout shifts, horizontal card slide |
| `Smooth` | `0.39` | `0.85` | `false` | Whole screen transitions (`SlideLeft`, `Sheet`), IME bar |
| `Snappy` | `0.31` | `0.80` | `false` | Scrollbar thumb, progress, result check/cross rise |
| `Bouncy` | `0.25` | `0.45` | `false` | Error horizontal shake (`kick(-260)`), popups |
| `Interactive` | `0.14` | `1.00` | `false` | Press squeeze (fast, zero overshoot) |
| `CursorLead` | `0.22` | `1.00` | `true` | Leading edge of cursor when moving |
| `CursorTrail` | `0.52` | `1.00` | `true` | Trailing edge of cursor (creates stretch & catch-up) |
| `CursorRelease` | `0.57` | `0.40` | `false` | Cursor release wobble back to rest |
| `CursorLeap` | `0.63` | `0.45` | `false` | Screen transition cursor lift & landing squash |
| `CursorLean` | `0.35` | `0.70` | `false` | Directional nudge / back-peek lean |
| `ChipSpring` | `0.262` | `0.50` | `false` | Center-out indicator bars & OK fill progress |

## Step-by-Step Integration Workflow

1. **Add the Core Engine**:
   - Copy or adapt `LiltAnim.h` and `LiltAnim.cpp` from [references/lilt-cpp-engine.md](./references/lilt-cpp-engine.md).
   - Ensure `lilt::Value` is non-copyable and its destructor unregisters from `Scheduler`.
2. **Extend View Interface (`IView`) with Optional Hooks**:
   - Add non-pure virtual methods with no-op defaults (`isAnimating()`, `animateFrame()`, `triggerTransition(dir)`, `triggerPressFeedback()`, `triggerNudge(dx, dy)`, `triggerBoundaryBump(dir)`, `triggerErrorShake()`, `playQuickFeedback(ms)`) so unit-test mocks remain unbroken.
3. **Adapt Input Polling**:
   - Reduce polling delay while `lilt::Scheduler::busy()` is true (e.g. `delay(lilt::Scheduler::busy() ? 2 : 10)`) to sustain ~60FPS during motion and low power at rest.
4. **Upgrade View to Retained Rendering**:
   - Cache TopBar and active screen state in the concrete View (`CardputerView`).
   - Render in strict z-order: `fillScreen` -> `setClipRect` + active screen -> `clearClipRect` -> `TopBar` -> `lilt::Cursor`.
   - Implement the 7 UI motion patterns documented in [references/animation-patterns.md](./references/animation-patterns.md).
5. **Wire Selectors & Controllers**:
   - Call `display.triggerTransition(...)` on entry.
   - Inside every `while (true)` input loop, call `if (display.isAnimating()) display.animateFrame();`.
   - Trigger `triggerBoundaryBump`, `triggerPressFeedback` + `playQuickFeedback(75)`, `triggerErrorShake`, or `triggerNudge` on key events.
6. **Verify Build & RAM**:
   - Compile with `pio run` (or target toolchain) and verify zero errors and minimal RAM overhead (single offscreen `M5Canvas` reused).
