// Aiming by turning the controller. What its sensors say becomes a way of the view in degrees; input.cpp hands it to the game beside the way of the mouse. No device and no game in it: tests/small/gyro_test.cpp feeds it with made-up hands.
// Axes as SDL gives them: x to the right, y up, z towards the player; a turn is plus against the clock when one looks at the arrow's tip: +x the front goes up, +y to the left, +z the left side goes down. Radians a second and metres a second squared.
#pragma once
#include <algorithm>
#include <cmath>
namespace tmx::input {
enum class GyroSpace { PLAYER, WORLD, YAW, ROLL };                     // what turns the view sideways. PLAYER: turning or tilting the controller, however it is held; WORLD: only around the line to the ground; YAW, ROLL: one axis of the controller
struct GyroWish { float speed = 2.5f, up = 1, steady = .3f; GyroSpace space = GyroSpace::PLAYER; bool flip_x = false, flip_y = false; float smooth = 0; };      // speed 1: the view turns as far as the controller. up: part of it for up and down. steady: degrees a second, slower turns are made smaller, never later. smooth: seconds, over which small movements are spread; 0 none
// A sensor that says "I turn" while it lies still makes the view creep. So rest is looked for all the time: a second in which the turning hardly changes, the weight stays where it is and nobody touches a stick or a button. What the sensor says then is its fault, and is taken off from then on.
// A hand that turns slowly and evenly looks nearly the same. It trembles more than a table, and once it is known the fault hardly changes: a value far from it is believed only after five seconds.
class GyroRest {
public:
    float fault[3]{}; bool known = false;                              // degrees a second
    bool by_itself = true; enum Asked { NO, WAITS, DONE, MOVED } asked = NO;      // by_itself: rest is looked for all the time; false: only when the player asks for it. asked: what became of the last time they did
    bool feed(const float* g, const float* a, double dt, bool busy) {  // g: degrees a second, a: parts of the weight. true: taken just now
        if (asked == WAITS && (waited += dt) > PATIENCE) asked = MOVED; if (!by_itself && asked != WAITS) { count = 0; still = 0; return false; }
        if (!busy && count) { bool even = true; for (int i = 0; i < 3; i++) even &= std::max(high[i], g[i]) - std::min(low[i], g[i]) < EVEN && std::max(high[3 + i], a[i]) - std::min(low[3 + i], a[i]) < WEIGHT; if (!even) count = 0, still = 0; }
        if (busy) { count = 0; still = 0; return false; }
        for (int i = 0; i < 3; i++) { if (!count) low[i] = high[i] = g[i], low[3 + i] = high[3 + i] = a[i], sum[i] = 0; low[i] = std::min(low[i], g[i]); high[i] = std::max(high[i], g[i]); low[3 + i] = std::min(low[3 + i], a[i]); high[3 + i] = std::max(high[3 + i], a[i]); sum[i] += g[i]; }
        if (!count++) began = still; still += dt; if (still - began < 1) return false;
        float mean[3], away = 0, most = 0, step = 0; for (int i = 0; i < 3; i++) mean[i] = (float)(sum[i] / count), step = std::max(step, std::fabs(mean[i] - last[i])), last[i] = mean[i], away = std::max(away, std::fabs(mean[i] - fault[i])), most = std::max(most, std::fabs(mean[i])); if (step > NEAR_) still -= began; count = 0;      // another rest than in the second before
        if (most > MOST || (away > (known ? NEAR_ : FIRST) && still < 5 && asked != WAITS)) return false; const float part = known && away <= NEAR_ && asked != WAITS ? .5f : 1; for (int i = 0; i < 3; i++) fault[i] += (mean[i] - fault[i]) * part; known = true; if (asked == WAITS) asked = DONE; return true;
    }
    void again() { count = 0; still = 5; asked = WAITS; waited = 0; }              // the player says that it lies still: the next even second counts
    static constexpr float EVEN = 1.2f, WEIGHT = .03f, NEAR_ = .25f, FIRST = 1.5f, MOST = 12, PATIENCE = 10;
private:
    float low[6]{}, high[6]{}; double sum[3]{}, began = 0, still = 0, waited = 0; float last[3]{}; unsigned count = 0;
};
class Gyro {
public:
    GyroRest rest;
    void weighs(const float* a) { const float n = std::sqrt(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]); for (int i = 0; i < 3; i++) weight[i] = a[i] / 9.80665f; if (n < 1) return; if (!placed) { placed = true; for (int i = 0; i < 3; i++) up[i] = a[i] / n; } }
    void turns(const float* rad, double dt, bool busy, bool counts, const GyroWish& w) {      // dt: from the sensor before, by its own clock. counts: the view goes by it now
        if (!(dt > 0)) return; dt = std::min(dt, .1); constexpr float DEGREES = 57.29578f; const float g[3]{ rad[0] * DEGREES, rad[1] * DEGREES, rad[2] * DEGREES }; rest.feed(g, weight, dt, busy); float t[3]; for (int i = 0; i < 3; i++) t[i] = g[i] - rest.fault[i];
        // where up is: it turns against the controller, and is pulled slowly to where the weight says it is, as long as nobody shakes it
        const float h = (float)dt / DEGREES, u[3]{ up[0] + (up[1] * t[2] - up[2] * t[1]) * h, up[1] + (up[2] * t[0] - up[0] * t[2]) * h, up[2] + (up[0] * t[1] - up[1] * t[0]) * h }; const float heavy = std::sqrt(weight[0] * weight[0] + weight[1] * weight[1] + weight[2] * weight[2]), pull = std::fabs(heavy - 1) < .15f ? std::min((float)dt * 1.5f, 1.f) : 0; float n = 0;
        for (int i = 0; i < 3; i++) up[i] = u[i] + (pull > 0 ? (weight[i] / heavy - u[i]) * pull : 0), n += up[i] * up[i]; n = std::sqrt(n); if (n > .01f) for (float& x : up) x /= n;
        if (!counts) { late[0] = late[1] = 0; return; } float yaw = t[1], pitch = t[0];
        if (w.space == GyroSpace::ROLL) yaw = t[2];
        else if (w.space == GyroSpace::PLAYER) { const float world = t[1] * up[1] + t[2] * up[2]; yaw = std::copysign(std::min(std::fabs(world) * 1.41f, std::hypot(t[1], t[2])), world); }
        else if (w.space == GyroSpace::WORLD) { yaw = t[0] * up[0] + t[1] * up[1] + t[2] * up[2]; float side[3]{ 1 - up[0] * up[0], -up[0] * up[1], -up[0] * up[2] }; if (const float l = std::sqrt(side[0] * side[0] + side[1] * side[1] + side[2] * side[2]); l > .2f) pitch = (t[0] * side[0] + t[1] * side[1] + t[2] * side[2]) / l; }
        const float fast = std::hypot(yaw, pitch), part = w.steady > 0 && fast < w.steady ? fast / w.steady : 1;
        if (w.smooth > 0) {                                            // only what is slow comes later: below 5 degrees a second all of it, above 10 nothing, so a real turn stays at once. What waits is given out in the end, so the way stays as long as it was
            const float soft = std::clamp((SMOOTH_MOST - fast) / (SMOOTH_MOST - SMOOTH_ALL), 0.f, 1.f), out = 1 - std::exp(-(float)dt / w.smooth); float* both[2]{ &yaw, &pitch };
            for (int i = 0; i < 2; i++) { late[i] += *both[i] * part * soft * (float)dt; const float now = late[i] * out; late[i] -= now; *both[i] = *both[i] * part * (1 - soft) + now / (float)dt; }
        } else late[0] = late[1] = 0, yaw *= part, pitch *= part;
        right -= (double)(yaw * w.speed * (w.flip_x ? -1 : 1)) * dt; down -= (double)(pitch * w.speed * w.up * (w.flip_y ? -1 : 1)) * dt;
    }
    void take(double& x, double& y) { x = right; y = down; right = down = 0; }      // degrees since the last call
private:
    static constexpr float SMOOTH_ALL = 5, SMOOTH_MOST = 10; float late[2]{};      // degrees a second; degrees that are still to come
    float weight[3]{}, up[3]{ 0, 1, 0 }; bool placed = false; double right = 0, down = 0;
};
}
