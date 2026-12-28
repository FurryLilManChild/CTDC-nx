// Run on a desktop with the project's doctest header and runtime/tests/test_main.cpp.
#include <limits>

#include "doctest.h"
#include "easy_controls.h"

namespace {
using namespace dream::maple;
using namespace ctdc;

struct PadTest {
    ControllerState pad{};
    EasyControls controls{};
    void frame(SwitchButtons keys, DrivingState status) {
        pad = {};
        controls.apply(pad, keys, status);
    }
    bool down(std::uint16_t button) const { return (pad.buttons & button) == 0; }
};

constexpr DrivingState menu{false, false, 0};
constexpr DrivingState title{true, false, 0};
constexpr DrivingState stopped{false, true, 0};
constexpr SwitchButtons a{.a = true}, b{.b = true}, plus{.plus = true};
constexpr SwitchButtons zl{.zl = true}, zr{.zr = true}, both{.zl = true, .zr = true};
}  // namespace

TEST_CASE("A leaves the title only once and accepts the next selection on the next press") {
    PadTest s;
    s.frame(a, title);
    CHECK(s.down(kStart));
    CHECK_FALSE(s.down(kA));
    s.frame(a, menu);
    CHECK(s.pad.buttons == 0xFFFF);
    s.frame({}, menu);
    s.frame(a, menu);
    CHECK(s.down(kA));
    CHECK_FALSE(s.down(kStart));
    CHECK_FALSE(s.down(kB));
    s.frame(b, menu);
    CHECK(s.down(kB));
    s.frame(plus, stopped);
    CHECK(s.down(kStart));
}

TEST_CASE("The overlay consumes its closing button until release") {
    for (auto key : {a, b, plus}) {
        PadTest s;
        s.controls.overlay();
        s.frame(key, menu);
        CHECK(s.pad.buttons == 0xFFFF);
        s.frame({}, menu);
        s.frame(key, menu);
        CHECK(s.pad.buttons != 0xFFFF);
    }
}

TEST_CASE("ZL selects reverse while braking and adds power only after stopping") {
    PadTest s;
    for (unsigned i = 0; i < 180; ++i)
        s.frame(zl, {false, true, 1.0f});
    CHECK(s.down(kA));
    CHECK_FALSE(s.down(kB));
    CHECK(s.pad.ltrigger == 255);
    CHECK(s.pad.rtrigger == 0);
    for (unsigned i = 0; i < 7; ++i) {
        s.frame(zl, stopped);
        CHECK(s.pad.rtrigger == 0);
    }
    s.frame(zl, {false, true, -0.01f});
    CHECK(s.down(kA));
    CHECK(s.pad.ltrigger == 0);
    CHECK(s.pad.rtrigger == 255);
    s.frame({}, stopped);
    CHECK(s.pad.buttons == 0xFFFF);
    CHECK(s.pad.rtrigger == 0);
    CHECK(s.pad.ltrigger == 0);
    s.frame(zl, {false, true, -1.0f});
    CHECK(s.pad.rtrigger == 255);
    s.frame(zr, {false, true, -1.0f});
    CHECK(s.down(kB));
    CHECK_FALSE(s.down(kA));
    CHECK(s.pad.rtrigger == 255);
    CHECK(s.pad.ltrigger == 0);
}

TEST_CASE("Both pedals hold the brake, released taps do not accumulate, and menus never shift") {
    PadTest s;
    for (int i = 0; i < 20; ++i) {
        s.frame(both, stopped);
        CHECK(s.pad.buttons == 0xFFFF);
        CHECK(s.pad.ltrigger == 255);
        CHECK(s.pad.rtrigger == 0);
    }
    for (int i = 0; i < 12; ++i) {
        s.frame(zl, stopped);
        CHECK(s.pad.rtrigger == 0);
        s.frame({}, stopped);
    }
    for (auto key : {zl, zr, both}) {
        s.frame(key, menu);
        CHECK(s.pad.buttons == 0xFFFF);
    }
    s.frame({.plus = true, .zl = true}, stopped);
    CHECK(s.down(kStart));
    CHECK_FALSE(s.down(kA));
    for (int i = 0; i < 12; ++i)
        s.frame(zl, {false, true, std::numeric_limits<float>::quiet_NaN()});
    CHECK(s.pad.rtrigger == 0);
}

TEST_CASE("Reverse needs consecutive stopped frames after an interruption") {
    for (auto interruption : {menu, DrivingState{false, true, 1.0f}}) {
        PadTest s;
        for (int i = 0; i < 7; ++i)
            s.frame(zl, stopped);
        s.frame(zl, interruption);
        for (int i = 0; i < 7; ++i) {
            s.frame(zl, stopped);
            CHECK(s.pad.ltrigger == 255);
            CHECK(s.pad.rtrigger == 0);
        }
        s.frame(zl, stopped);
        CHECK(s.pad.rtrigger == 255);
        CHECK(s.pad.ltrigger == 0);
    }
}

TEST_CASE("Steering, d-pad and the destination reminder survive the gear change") {
    PadTest s;
    s.pad.joy_x = 42;
    s.pad.buttons = static_cast<std::uint16_t>(~(kLeft | kX | kA));
    s.controls.apply(s.pad, zr, stopped);
    CHECK(s.down(kLeft));
    CHECK(s.down(kX));
    CHECK(s.down(kB));
    CHECK_FALSE(s.down(kA));
    CHECK(s.pad.joy_x == 42);
}

TEST_CASE("The USA game state excludes the demo, driver selection, results and pause") {
    struct Memory {
        std::uint32_t mode, phase, paused;
        std::uint32_t read32(std::uint32_t address) const {
            switch (address) {
                case 0x0C1EBF54: return mode;
                case 0x0C1EBF58: return phase;
                case 0x0C29EF1C: return paused;
                case 0x0C176FA8: return std::bit_cast<std::uint32_t>(-2.0f);
                default: FAIL("Unexpected memory access"); return 0;
            }
        }
    };
    for (auto m : {Memory{0, 3, 0}, Memory{1, 5, 0}, Memory{2, 1, 0},
                   Memory{3, 1, 0}, Memory{1, 1, 1}}) {
        CHECK_FALSE(DrivingState::read(m).driving);
    }
    Memory m{1, 1, 0};
    CHECK(DrivingState::read(m).driving);
    CHECK(DrivingState::read(m).forward_speed == -2.0f);
}
