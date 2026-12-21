# Lilt UI Animation Patterns & Pitfalls

## 1. Screen Transitions (`SlideLeft`, `SlideRight`, `Sheet`)
- **SlideLeft (`dir > 0`)**: `screenOffsetX_.jump(160); screenOffsetX_.set(0); cursor_.leap();`
- **SlideRight (`dir < 0`)**: `screenOffsetX_.jump(-80); screenOffsetX_.set(0); cursor_.leap();`
- **Sheet (`dir == 2`)**: `screenOffsetY_.jump(105); screenOffsetY_.set(0); cursor_.leap();`
- **Spring**: `Springs::Smooth`.

## 2. Four-Edge Stretching Cursor
- Draw the focus rectangle using `cursor_.getRect(cx, cy, cw, ch)` **after** rendering the screen content so it floats cleanly above items.
- On OK confirmation, call `triggerPressFeedback()` followed by `playQuickFeedback(75)` so the user sees the squeeze-and-bounce without noticeable latency.

## 3. Wave-Staggered Vertical List & Boundary Bump
- Track `scrollTop` continuously instead of jumping by full pages.
- When `scrollTop` shifts by `deltaRows`, compute `deltaPx = deltaRows * rowHeight`.
- For each visible row `r`, compute distance `k = abs(r - focusRow)` from the focused row:
  - `waveSprings[k] = { Default.response * (1.0f + 0.20f * k), Default.damping, false }`
  - `rowOffsets[r].setSpring(&waveSprings[k]);`
  - `rowOffsets[r].shift(deltaPx);`
- Always wrap list drawing with `Canvas.setClipRect(0, TOP_BAR_HEIGHT, W, H - TOP_BAR_HEIGHT)` and `Canvas.clearClipRect()` so wave overshoot never bleeds into the TopBar.
- At list top/bottom boundaries, call `triggerBoundaryBump(dir)` (`rowOffsets[i].bump(dir * -10.0f)`).

## 4. Horizontal Carousel & Page Indicator
- Compute shortest wrap-around direction (`dir = +1` or `-1`), `cardOffsetX_.jump(dir * 95); cardOffsetX_.set(0);`.
- Slide the bottom page-indicator pill with `Springs::ChipSpring`.

## 5. Prompts, Error Shake & Caret
- Rise prompts as a `Sheet`.
- On invalid submit (e.g. length `< minLength`), call `triggerErrorShake()` (`errorShakeX_.kick(-260.0f)` with `Springs::Bouncy`).
- Grow the `OK` button fill from center outward using `Springs::ChipSpring` once `value.length() >= minLength`.

## 6. Pixel-Smooth Marquee
- Clip the text box (`Canvas.setClipRect(textX, y, maxWidth, rowH)`), render at `textX - round(marquee_.offset())`, then restore the parent clip rect.

## 7. Status SubMessage (Loading / Success / Error)
- **Loading**: 3 dots bouncing in a sine wave (`3.0f * fabsf(sinf(t * 7.0f - i * 0.8f))`).
- **Success**: Checkmark rising in with `Springs::Snappy`.
- **Error**: `errorShakeX_.kick(-260.0f)` + cross mark rising in.
- **Important**: Replace blocking `delay(ms)` with a 60FPS `animateFrame()` loop for the duration of `delayMs`.
