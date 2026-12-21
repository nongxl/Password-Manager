#ifndef LILT_ANIM_H
#define LILT_ANIM_H

#include <cstdint>
#include <cstddef>

namespace lilt {

/**
 * @brief SwiftUI-style spring parameters.
 * Response: period of undamped oscillation in seconds.
 * Damping: fraction of critical damping (1 settles without overshoot, <1 bounces).
 * Ease: when true, drops spring physics for exponential easing (ignores Damping).
 */
struct Spring {
    float response;
    float damping;
    bool ease;

    float rate() const;
    void coefficients(float& k, float& c) const;
};

// Global spring presets (mutable pointers/structs so runtime retuning affects all users)
namespace Springs {
    extern Spring Default;
    extern Spring Smooth;
    extern Spring Snappy;
    extern Spring Bouncy;
    extern Spring Interactive;
    extern Spring CursorLead;
    extern Spring CursorTrail;
    extern Spring CursorRelease;
    extern Spring CursorLeap;
    extern Spring CursorLean;
    extern Spring ChipSpring;
}

// Fast float32 Padé approximant for e^(-x) (x >= 0) avoiding software double math.
float expNeg(float x);

// UIScrollView-style overscroll resistance mapping.
float rubberBand(float x, float dim, float coeff = 0.55f);

class Value;

/**
 * @brief Zero-heap-allocation scheduler holding only active animating values.
 */
class Scheduler {
public:
    static constexpr size_t MAX_ACTIVE = 96;
    static float timeScale;

    static bool step(float dt);
    static bool busy();
    static void registerValue(Value* v);
    static void unregisterValue(Value* v);

private:
    static Value* active_[MAX_ACTIVE];
    static size_t count_;
};

/**
 * @brief Animated float value driven by spring physics or exponential easing.
 * Non-copyable because the scheduler holds a raw pointer to it.
 */
class Value {
public:
    Value(float initial = 0.0f, const Spring* spring = nullptr);
    ~Value();

    Value(const Value&) = delete;
    Value& operator=(const Value&) = delete;

    float get() const;
    float currentVal() const { return current_; }
    float targetVal() const { return target_; }
    float velocityVal() const { return velocity_; }
    bool settled() const { return !active_; }

    void set(float x);
    void jump(float x);
    void shift(float d);
    void kick(float velocity);
    void bump(float px);

    void setSpring(const Spring* s) { spring_ = s; }
    void setParent(const Value* p) { parent_ = p; }
    void setPrecision(float p) { precision_ = p; }

private:
    friend class Scheduler;

    void wake();
    const Spring* curve() const;
    void step(float dt);

    float current_;
    float target_;
    float velocity_;
    float precision_;
    const Spring* spring_;
    const Value* parent_;
    bool active_;
};

/**
 * @brief 4-edge independent spring cursor with press squeeze, release wobble,
 * leap lift, and directional lean/nudge.
 */
class Cursor {
public:
    Cursor();

    void moveTo(float x, float y, float w, float h);
    void jumpTo(float x, float y, float w, float h);
    void popFromCenter(float x, float y, float w, float h);
    void hide();

    void triggerPressRelease();
    void setPressed(bool down);
    void leap();
    void nudge(float dx, float dy = 0.0f);
    void lean(float dx, float dy);

    bool visible() const { return has_; }
    bool getRect(float& x, float& y, float& w, float& h) const;

private:
    static void edgeSpring(Value& lo, Value& hi, float delta);

    Value l_, t_, r_, b_;
    Value press_;
    Value lift_;
    Value shiftX_, shiftY_;
    float leanX_, leanY_;

    float targetX_, targetY_, targetW_, targetH_;
    bool has_;
};

/**
 * @brief Pixel-smooth marquee controller for overflowing single-line text.
 * HoldStart -> Forward (24 px/s) -> HoldEnd -> Spring Back.
 */
class Marquee {
public:
    static constexpr float SPEED = 24.0f;
    static constexpr float PAUSE = 1.0f;
    static constexpr float GAP = 4.0f;

    Marquee();

    void reset();
    void update(float dt, float overflowPx, bool active);
    float offset() const { return scroll_.get(); }
    bool animating() const;

private:
    enum Phase : uint8_t {
        HoldStart = 0,
        Forward,
        HoldEnd,
        Back
    };

    Phase phase_;
    float timer_;
    Value scroll_;
};

} // namespace lilt

#endif // LILT_ANIM_H
