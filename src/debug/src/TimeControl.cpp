// TimeControl.cpp - see TimeControl.h for an overview.

#include "openhogs/debug/TimeControl.h"

namespace openhogs::debug {

void TimeControl::cycleSpeed() {
    switch (speed_) {
    case TimeSpeed::Normal: speed_ = TimeSpeed::Half; break;
    case TimeSpeed::Half: speed_ = TimeSpeed::Quarter; break;
    case TimeSpeed::Quarter: speed_ = TimeSpeed::Normal; break;
    }
}

double TimeControl::factor() const {
    switch (speed_) {
    case TimeSpeed::Half: return 0.5;
    case TimeSpeed::Quarter: return 0.25;
    case TimeSpeed::Normal: break;
    }
    return 1.0;
}

double TimeControl::gameSeconds(double realSeconds, double stepSeconds) {
    if (!paused_) return realSeconds * factor();
    if (!stepRequested_) return 0.0;
    stepRequested_ = false;
    return stepSeconds;
}

std::string TimeControl::label() const {
    if (paused_) return "PAUSED";
    switch (speed_) {
    case TimeSpeed::Half: return "x1/2";
    case TimeSpeed::Quarter: return "x1/4";
    case TimeSpeed::Normal: break;
    }
    return "";
}

} // namespace openhogs::debug
