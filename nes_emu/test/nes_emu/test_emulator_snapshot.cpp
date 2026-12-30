//  Program:      nes-py
//  File:         test_emulator_snapshot.cpp
//  Description:  Catch2 coverage for controller state in emulator snapshots
//
//  Copyright (c) 2019 Christian Kauten. All rights reserved.
//

#include <catch2/catch_test_macros.hpp>
#include "nes_emu/emulator.hpp"
#include "nes_emu/test/nes_emu/support/emulator_inspector.hpp"
#include "nes_emu/test/nes_emu/support/synthetic_rom.hpp"

namespace {

void require_controller_state_restored(bool use_backup) {
    NESTest::TemporaryROM rom("controller_snapshot", 0, 1, 1);
    NES::Emulator emulator(rom.filename());
    emulator.reset();

    emulator.get_controller(0)[0] = 0x05; // A and Start
    emulator.get_controller(1)[0] = 0x0a; // B and Select
    NES::MainBus& bus = NES::EmulatorInspector::bus(emulator);

    bus.write(NES::JOY1, 1);
    bus.write(NES::JOY1, 0); // strobe off latches both controllers
    REQUIRE(bus.read(NES::JOY1) == 0x41); // bit 0 of 0x05
    REQUIRE(bus.read(NES::JOY2) == 0x40); // bit 0 of 0x0a

    NES::Emulator::Snapshot snapshot;
    if (use_backup)
        emulator.backup();
    else
        snapshot = emulator.save_state();

    // Drain both shift registers, change the pads, and leave strobe on so
    // every controller field differs from the saved state.
    for (int i = 0; i < 8; ++i) {
        bus.read(NES::JOY1);
        bus.read(NES::JOY2);
    }
    emulator.get_controller(0)[0] = 0xff;
    emulator.get_controller(1)[0] = 0xff;
    bus.write(NES::JOY1, 1);

    if (use_backup)
        emulator.restore();
    else
        emulator.load_state(snapshot);

    REQUIRE(emulator.get_controller(0)[0] == 0x05);
    REQUIRE(emulator.get_controller(1)[0] == 0x0a);
    // The remaining bits of the first latch, with strobe off again.
    REQUIRE(bus.read(NES::JOY1) == 0x40); // bit 1 of 0x05
    REQUIRE(bus.read(NES::JOY2) == 0x41); // bit 1 of 0x0a
    REQUIRE(bus.read(NES::JOY1) == 0x41); // bit 2 of 0x05
    REQUIRE(bus.read(NES::JOY2) == 0x40); // bit 2 of 0x0a
    REQUIRE(bus.read(NES::JOY2) == 0x41); // bit 3 of 0x0a
}

}  // namespace

TEST_CASE(
    "emulator snapshots restore both controllers' serial read state",
    "[emulator][snapshot]"
) {
    SECTION("owned snapshot") {
        require_controller_state_restored(false);
    }
    SECTION("backup and restore") {
        require_controller_state_restored(true);
    }
}
