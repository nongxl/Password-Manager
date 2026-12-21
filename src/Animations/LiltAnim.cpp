#include "LiltAnim.h"
#include <cmath>

namespace lilt {

namespace {
constexpr float TWO_PI = 6.2831855f;
constexpr float E_CONST = 2.7182817f;
constexpr float SUBSTEP = 1.0f / 240.0f;
constexpr float PRESS_DEPTH = 3.0f;
constexpr float LEAP_HEIGHT = 3.0f;
constexpr float LEAP_GROW = 2.0f;

inline float absf(float x) {
    return x < 0.0f ? -x : x;
}
} // namespace

// --- Spring ---

float Spring::rate() const {
    return response > 0.0001f ? (TWO_PI / response) : (TWO_PI / 0.0001f);
}

void Spring::coefficients(float& k, float& c) const {
    float w = rate();
    k = w * w;
    c = 2.0f * damping * w;
}

namespace Springs {
    Spring Default       = {0.29f, 0.75f, false};
    Spring Smooth        = {0.39f, 0.85f, false};
    Spring Snappy        = {0.31f, 0.80f, false};
    Spring Bouncy        = {0.25f, 0.45f, false};
    Spring Interactive   = {0.14f, 1.00f, false};
    Spring CursorLead    = {0.22f, 1.00f, true};
    Spring CursorTrail   = {0.52f, 1.00f, true};
    Spring CursorRelease = {0.57f, 0.40f, false};
    Spring CursorLeap    = {0.63f, 0.45f, false};
    Spring CursorLean    = {0.35f, 0.70f, false};
    Spring ChipSpring    = {0.262f, 0.50f, false};
}

float expNeg(float x) {
    if (x <= 0.0f) return 1.0f;
    if (x > 16.0f) return 0.0f;
    int n = 0;
    while (x > 0.5f) {
        x *= 0.5f;
        n++;
    }
    float x2 = x * x / 12.0f;
    float h = x * 0.5f;
    float r = (1.0f - h + x2) / (1.0f + h + x2);
    while (n > 0) {
        r *= r;
        n--;
    }
    return r;
}

float rubberBand(float x, float dim, float coeff) {
    if (dim <= 0.0f) return 0.0f;
    bool neg = x < 0.0f;
    if (neg) x = -x;
    float y = (1.0f - 1.0f / (x * coeff / dim + 1.0f)) * dim;
    return neg ? -y : y;
}

// --- Scheduler ---

float Scheduler::timeScale = 1.0f;
Value* Scheduler::active_[Scheduler::MAX_ACTIVE] = {};
size_t Scheduler::count_ = 0;

void Scheduler::registerValue(Value* v) {
    if (!v || v->active_) return;
    if (count_ >= MAX_ACTIVE) {
        // Fallback: settle immediately if pool is full
        v->current_ = v->target_;
        v->velocity_ = 0.0f;
        return;
    }
    v->active_ = true;
    active_[count_++] = v;
}

void Scheduler::unregisterValue(Value* v) {
    if (!v || !v->active_) return;
    for (size_t i = 0; i < count_; ++i) {
        if (active_[i] == v) {
            active_[i] = active_[--count_];
            active_[count_] = nullptr;
            break;
        }
    }
    v->active_ = false;
}

bool Scheduler::step(float dt) {
    if (count_ == 0) return false;
    dt *= timeScale;
    if (dt <= 0.0f) return true;
    for (size_t i = 0; i < count_;) {
        Value* v = active_[i];
        v->step(dt);
        if (v->active_) {
            ++i;
        } else {
            active_[i] = active_[--count_];
            active_[count_] = nullptr;
        }
    }
    return true;
}

bool Scheduler::busy() {
    return count_ > 0;
}

// --- Value ---

Value::Value(float initial, const Spring* spring)
    : current_(initial),
      target_(initial),
      velocity_(0.0f),
      precision_(0.05f),
      spring_(spring),
      parent_(nullptr),
      active_(false) {}

Value::~Value() {
    Scheduler::unregisterValue(this);
}

float Value::get() const {
    if (parent_ != nullptr) {
        return current_ + parent_->get();
    }
    return current_;
}

void Value::set(float x) {
    if (x == target_) return;
    target_ = x;
    wake();
}

void Value::jump(float x) {
    current_ = x;
    target_ = x;
    velocity_ = 0.0f;
    if (active_) {
        Scheduler::unregisterValue(this);
    }
}

void Value::shift(float d) {
    if (d == 0.0f) return;
    current_ += d;
    wake();
}

void Value::kick(float velocity) {
    if (velocity == 0.0f) return;
    velocity_ += velocity;
    wake();
}

void Value::bump(float px) {
    const Spring* s = curve();
    if (s->ease) return;
    kick(px * s->rate() * E_CONST);
}

void Value::wake() {
    if (!active_) {
        Scheduler::registerValue(this);
    }
}

const Spring* Value::curve() const {
    return spring_ ? spring_ : &Springs::Default;
}

void Value::step(float dt) {
    const Spring* s = curve();
    float x = current_ - target_;
    float vel = velocity_;

    if (s->ease) {
        x = x * expNeg(s->rate() * dt);
        vel = 0.0f;
    } else {
        float k = 0.0f, c = 0.0f;
        s->coefficients(k, c);
        int n = static_cast<int>(dt / SUBSTEP) + 1;
        if (n > 40) n = 40;
        float h = dt / static_cast<float>(n);
        for (int i = 0; i < n; ++i) {
            vel += (-k * x - c * vel) * h;
            x += vel * h;
        }
    }

    float p = precision_ > 0.0f ? precision_ : 0.05f;
    if (absf(x) < p && absf(vel) < p * 10.0f) {
        current_ = target_;
        velocity_ = 0.0f;
        active_ = false;
        return;
    }
    current_ = target_ + x;
    velocity_ = vel;
}

// --- Cursor ---

Cursor::Cursor()
    : leanX_(0.0f),
      leanY_(0.0f),
      targetX_(0.0f),
      targetY_(0.0f),
      targetW_(0.0f),
      targetH_(0.0f),
      has_(false) {
    press_.setPrecision(0.01f);
    lift_.setSpring(&Springs::CursorLeap);
    shiftX_.setSpring(&Springs::CursorLean);
    shiftY_.setSpring(&Springs::CursorLean);
}

void Cursor::edgeSpring(Value& lo, Value& hi, float delta) {
    if (delta > 0.0f) {
        lo.setSpring(&Springs::CursorTrail);
        hi.setSpring(&Springs::CursorLead);
    } else if (delta < 0.0f) {
        lo.setSpring(&Springs::CursorLead);
        hi.setSpring(&Springs::CursorTrail);
    } else {
        lo.setSpring(&Springs::CursorLead);
        hi.setSpring(&Springs::CursorLead);
    }
}

void Cursor::moveTo(float x, float y, float w, float h) {
    if (!has_) {
        popFromCenter(x, y, w, h);
        return;
    }
    if (x == targetX_ && y == targetY_ && w == targetW_ && h == targetH_) {
        return;
    }
    float oldCx = targetX_ + targetW_ * 0.5f;
    float oldCy = targetY_ + targetH_ * 0.5f;
    float newCx = x + w * 0.5f;
    float newCy = y + h * 0.5f;

    edgeSpring(l_, r_, newCx - oldCx);
    edgeSpring(t_, b_, newCy - oldCy);

    targetX_ = x;
    targetY_ = y;
    targetW_ = w;
    targetH_ = h;

    l_.set(x);
    t_.set(y);
    r_.set(x + w);
    b_.set(y + h);
}

void Cursor::jumpTo(float x, float y, float w, float h) {
    has_ = true;
    targetX_ = x;
    targetY_ = y;
    targetW_ = w;
    targetH_ = h;
    l_.jump(x);
    t_.jump(y);
    r_.jump(x + w);
    b_.jump(y + h);
}

void Cursor::popFromCenter(float x, float y, float w, float h) {
    float cx = x + w * 0.5f;
    float cy = y + h * 0.5f;
    l_.jump(cx);
    r_.jump(cx);
    t_.jump(cy);
    b_.jump(cy);
    has_ = true;
    targetX_ = cx;
    targetY_ = cy;
    targetW_ = 0.0f;
    targetH_ = 0.0f;
    moveTo(x, y, w, h);
}

void Cursor::hide() {
    if (!has_) return;
    has_ = false;
    float cx = targetX_ + targetW_ * 0.5f;
    float cy = targetY_ + targetH_ * 0.5f;
    l_.set(cx);
    r_.set(cx);
    t_.set(cy);
    b_.set(cy);
}

void Cursor::setPressed(bool down) {
    if (down) {
        press_.setSpring(&Springs::Interactive);
        press_.set(1.0f);
    } else {
        press_.setSpring(&Springs::CursorRelease);
        press_.set(0.0f);
    }
}

void Cursor::triggerPressRelease() {
    press_.jump(1.0f);
    press_.setSpring(&Springs::CursorRelease);
    press_.set(0.0f);
}

void Cursor::leap() {
    lift_.bump(LEAP_HEIGHT);
}

void Cursor::nudge(float dx, float dy) {
    if (dx != 0.0f) shiftX_.bump(dx);
    if (dy != 0.0f) shiftY_.bump(dy);
}

void Cursor::lean(float dx, float dy) {
    leanX_ = dx;
    leanY_ = dy;
    shiftX_.set(dx);
    shiftY_.set(dy);
}

bool Cursor::getRect(float& x, float& y, float& w, float& h) const {
    if (!has_ && l_.settled() && r_.settled()) {
        return false;
    }
    float lift = lift_.get();
    float in = press_.get() * PRESS_DEPTH - lift * (LEAP_GROW / LEAP_HEIGHT);
    float dx = shiftX_.get();
    float dy = shiftY_.get() - lift;

    x = l_.get() + in + dx;
    y = t_.get() + in * 0.5f + dy;
    w = r_.get() - in + dx - x;
    h = b_.get() - in * 0.5f + dy - y;
    return w >= 1.0f && h >= 1.0f;
}

// --- Marquee ---

Marquee::Marquee()
    : phase_(HoldStart), timer_(0.0f), scroll_(0.0f, &Springs::Default) {
    scroll_.setPrecision(0.05f);
}

void Marquee::reset() {
    phase_ = HoldStart;
    timer_ = 0.0f;
    scroll_.jump(0.0f);
}

void Marquee::update(float dt, float overflowPx, bool active) {
    if (overflowPx <= GAP || !active) {
        if (phase_ != HoldStart || timer_ != 0.0f || scroll_.currentVal() != 0.0f) {
            phase_ = HoldStart;
            timer_ = 0.0f;
            scroll_.set(0.0f);
        }
        return;
    }

    timer_ += dt;
    switch (phase_) {
        case HoldStart:
            if (timer_ >= PAUSE) {
                phase_ = Forward;
                timer_ = 0.0f;
            }
            break;
        case Forward: {
            float x = timer_ * SPEED;
            if (x >= overflowPx) {
                x = overflowPx;
                phase_ = HoldEnd;
                timer_ = 0.0f;
            }
            scroll_.jump(x);
            break;
        }
        case HoldEnd:
            if (timer_ >= PAUSE) {
                phase_ = Back;
                timer_ = 0.0f;
                scroll_.set(0.0f);
            }
            break;
        case Back:
            if (scroll_.settled()) {
                phase_ = HoldStart;
                timer_ = 0.0f;
            }
            break;
    }
}

bool Marquee::animating() const {
    return phase_ == Forward || !scroll_.settled() || phase_ == HoldStart || phase_ == HoldEnd;
}

} // namespace lilt
