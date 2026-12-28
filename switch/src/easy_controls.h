#pragma once

#include <bit>
#include <cmath>
#include <cstdint>

#include "dream/runtime/maple/maple.h"

namespace ctdc {

// Sample on the game thread once per guest VBlank. These are offsets in Crazy
// Taxi USA MK-51035 V1.004, shared by the handheld and docked builds. Never
// write the game's state: shifting and braking still use the normal controller.
struct DrivingState {
    bool title;
    bool driving;
    float forward_speed;

    template<class Memory>
    static DrivingState read(Memory& memory) {
        const auto mode = memory.read32(0x0C1EBF54u);
        const auto phase = memory.read32(0x0C1EBF58u);
        const bool paused = memory.read32(0x0C29EF1Cu) != 0;
        // Arcade, Original and Crazy Box all run in mode 1. Loading the map
        // and selecting a driver also use that mode, with different phases.
        const bool playing = mode == 1 && phase == 1 && !paused;
        const float speed = playing ? std::bit_cast<float>(memory.read32(0x0C176FA8u)) : 0.0f;
        return {mode == 0, playing, speed};
    }
};

struct SwitchButtons {
    bool a, b, plus, zl, zr;
};

class EasyControls {
public:
    // A button used to close the port's overlay must not select an item in the
    // game underneath it. Other buttons are available as soon as it closes.
    void overlay() {
        *this = {};
        block_a_ = block_b_ = block_plus_ = true;
    }

    void apply(dream::maple::ControllerState& pad, SwitchButtons keys, DrivingState state) {
        using namespace dream::maple;
        block_a_ &= keys.a;
        block_b_ &= keys.b;
        block_plus_ &= keys.plus;
        const bool a = keys.a && !block_a_;
        const bool b = keys.b && !block_b_;
        const bool plus = keys.plus && !block_plus_;

        // A on the title (or its demo) means Start. Keep that press from
        // becoming a second confirmation when the mode list appears.
        if (a && !was_a_)
            title_press_ = state.title;
        was_a_ = a;
        const bool start = plus || (a && title_press_ && state.title);
        std::uint16_t held = start ? kStart : 0;
        if (a && !title_press_)
            held |= kA;
        if (b)
            held |= kB;

        // Easy mode owns these five physical controls. The stick, directional
        // pad, X and Y still come from the player's normal bindings.
        pad.ltrigger = keys.zl ? 255 : 0;
        pad.rtrigger = keys.zr ? 255 : 0;
        const bool pedals = state.driving && !start && (keys.zl || keys.zr);
        if (!pedals || keys.zr)
            stopped_frames_ = 0;
        if (pedals) {
            if (keys.zl && keys.zr) {
                // Hold still at a pickup or brake without committing to reverse.
                held = 0;
                pad.rtrigger = 0;
            } else if (keys.zr) {
                held = kB;  // Drive and accelerator
            } else {
                held = kA;  // Reverse and brake until the cab has stopped
                if (!std::isfinite(state.forward_speed) || state.forward_speed > kRest)
                    stopped_frames_ = 0;
                else if (state.forward_speed < -kRest)
                    stopped_frames_ = kHold;  // already rolling backwards
                else if (stopped_frames_ < kHold)
                    ++stopped_frames_;
                if (stopped_frames_ == kHold) {
                    // On the Dreamcast the brake wins over the accelerator.
                    pad.ltrigger = 0;
                    pad.rtrigger = 255;
                }
            }
        }
        // Maple buttons are active low.
        pad.buttons = static_cast<std::uint16_t>((pad.buttons | kA | kB | kStart) & ~held);
    }

private:
    // A stationary cab can drift by about 0.01 world units per frame on a slope.
    static constexpr float kRest = 0.06f;
    static constexpr unsigned kHold = 8;  // about 130 ms at rest to release a normal stop
    unsigned stopped_frames_ = 0;
    bool was_a_ = false, title_press_ = false;
    bool block_a_ = false, block_b_ = false, block_plus_ = false;
};

}  // namespace ctdc
