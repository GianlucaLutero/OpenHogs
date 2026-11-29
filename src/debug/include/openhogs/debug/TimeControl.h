// TimeControl.h
//
// The debug environment's clock: it turns the real time of a frame into
// the time the match moves on by, so a tester can stop the match, watch it
// in slow motion (1/2, 1/4) or go one simulation step at a time to look at
// an animation or an explosion closely.
//
// The match itself always moves in fixed steps (game::FixedTimestep); this
// only decides how much time it is given.

#pragma once

#include <string>

namespace openhogs::debug {

enum class TimeSpeed { Normal, Half, Quarter };

class TimeControl {
public:
    void togglePause() { paused_ = !paused_; }
    bool paused() const { return paused_; }

    // Normal -> 1/2 -> 1/4 -> Normal.
    void cycleSpeed();
    void setSpeed(TimeSpeed speed) { speed_ = speed; }
    TimeSpeed speed() const { return speed_; }
    double factor() const;  // 1, 0.5 or 0.25

    // While paused: let the match move on by exactly one step next frame
    // (ignored while running, so it cannot fire later by surprise).
    void requestStep() { stepRequested_ = paused_; }

    // How long the match moves on in a frame that took `realSeconds`:
    // nothing while paused (one `stepSeconds` if a step was requested),
    // otherwise the real time times the speed factor.
    double gameSeconds(double realSeconds, double stepSeconds);

    // "", "x1/2", "x1/4", "PAUSED" (for the debug panel).
    std::string label() const;

private:
    bool paused_ = false;
    bool stepRequested_ = false;
    TimeSpeed speed_ = TimeSpeed::Normal;
};

} // namespace openhogs::debug
