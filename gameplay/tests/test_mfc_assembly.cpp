#include "mfc/EngineAssembly.h"

#include <cmath>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace eage::mfc;

namespace {
unsigned checks = 0;
#define REQUIRE(condition) do { ++checks; if (!(condition)) \
    throw std::runtime_error(std::string(__FILE__) + ":" + std::to_string(__LINE__) + \
                             " requirement failed: " #condition); } while (false)

std::string Saved(const EngineAssembly& engine) {
    std::ostringstream out;
    REQUIRE(engine.Save(out));
    return out.str();
}

void Install(EngineAssembly& engine, PartId id) {
    REQUIRE(engine.PickUp(id));
    REQUIRE(engine.MountHeld());
    for (unsigned i = 0; i < GetPartDefinition(id).requiredBolts; ++i)
        REQUIRE(engine.Tighten(id));
    REQUIRE(engine.IsFullyTightened(id));
}

void Assemble(EngineAssembly& engine, bool wiring = true) {
    for (const auto& part : GetPartDefinitions()) {
        if (!wiring && (part.id == PartId::WiringHarness || part.id == PartId::Battery)) continue;
        Install(engine, part.id);
    }
}

void RejectWithoutMutation(EngineAssembly& engine, const std::string& bad) {
    const auto before = Saved(engine);
    std::istringstream input(bad);
    REQUIRE(!engine.Load(input));
    REQUIRE(Saved(engine) == before);
}

std::string Changed(std::string value, const std::string& from, const std::string& to) {
    const auto at = value.find(from);
    REQUIRE(at != std::string::npos);
    value.replace(at, from.size(), to);
    return value;
}

void TestOrderingAndHand() {
    EngineAssembly engine;
    REQUIRE(PartCount == 24);
    REQUIRE(engine.MountedCount() == 0);
    REQUIRE(!engine.Start());
    REQUIRE(engine.PickUp(PartId::CylinderHead));
    REQUIRE(!engine.PickUp(PartId::Block));
    REQUIRE(!engine.MountHeld());
    REQUIRE(engine.HeldPart() == PartId::CylinderHead);
    REQUIRE(engine.ReturnHeldToShelf());
    REQUIRE(!engine.ReturnHeldToShelf());
    REQUIRE(engine.PickUp(PartId::Block));
    REQUIRE(engine.MountHeld());
    REQUIRE(!engine.IsFullyTightened(PartId::Block));
    REQUIRE(engine.PickUp(PartId::Crankshaft));
    REQUIRE(!engine.MountHeld());
    for (unsigned i = 0; i < GetPartDefinition(PartId::Block).requiredBolts; ++i)
        REQUIRE(engine.Tighten(PartId::Block));
    REQUIRE(!engine.Tighten(PartId::Block));
    REQUIRE(engine.MountHeld());
    REQUIRE(!engine.Loosen(PartId::Block));
    REQUIRE(!engine.Unmount(PartId::Block));
    REQUIRE(!engine.PickUp(PartId::Count));
    REQUIRE(!engine.Tighten(static_cast<PartId>(255)));
    REQUIRE(!engine.Loosen(PartId::Count));
    REQUIRE(!engine.Unmount(PartId::Count));
}

void TestAllSixPistons() {
    EngineAssembly engine;
    Install(engine, PartId::Block);
    Install(engine, PartId::Crankshaft);
    for (const auto piston : {PartId::Piston1, PartId::Piston2, PartId::Piston3,
                             PartId::Piston4, PartId::Piston5}) Install(engine, piston);
    REQUIRE(engine.PickUp(PartId::HeadGasket));
    REQUIRE(!engine.MountHeld());
    REQUIRE(engine.ReturnHeldToShelf());
    Install(engine, PartId::Piston6);
    Install(engine, PartId::HeadGasket);
    REQUIRE(!engine.Tighten(PartId::HeadGasket));
    REQUIRE(!engine.Loosen(PartId::Piston6));
    REQUIRE(engine.Unmount(PartId::HeadGasket));
    REQUIRE(engine.ReturnHeldToShelf());
    REQUIRE(engine.Loosen(PartId::Piston6));
    REQUIRE(!engine.Unmount(PartId::Piston6));
    REQUIRE(engine.Loosen(PartId::Piston6));
    REQUIRE(engine.Unmount(PartId::Piston6));
    REQUIRE(engine.HeldPart() == PartId::Piston6);
    REQUIRE(engine.ReturnHeldToShelf());
    REQUIRE(engine.State(PartId::Piston6).location == PartLocation::OnShelf);
}

void TestWiringFluidsAndRunning() {
    EngineAssembly engine;
    Assemble(engine, false);
    REQUIRE(engine.SetFluids({true, true, true}));
    REQUIRE(!engine.IsComplete());
    REQUIRE(!engine.Start());
    REQUIRE(engine.DiagnoseStart().size() == 2);
    Install(engine, PartId::WiringHarness);
    REQUIRE(!engine.Start());
    REQUIRE(engine.PickUp(PartId::Battery));
    REQUIRE(engine.MountHeld());
    REQUIRE(!engine.Start());
    REQUIRE(engine.Tighten(PartId::Battery));
    REQUIRE(!engine.Start());
    REQUIRE(engine.Tighten(PartId::Battery));
    REQUIRE(engine.IsComplete());
    for (const auto fluid : {FluidState{false,true,true}, FluidState{true,false,true},
                             FluidState{true,true,false}}) {
        REQUIRE(engine.SetFluids(fluid));
        REQUIRE(!engine.Start());
        REQUIRE(engine.DiagnoseStart().size() == 1);
    }
    REQUIRE(engine.SetFluids({true,true,true}));
    REQUIRE(engine.Start());
    REQUIRE(engine.Running());
    REQUIRE(engine.Rpm() == EngineAssembly::IdleRpm);
    REQUIRE(engine.DiagnoseStart().empty());
    REQUIRE(!engine.Loosen(PartId::Battery));
    REQUIRE(!engine.Unmount(PartId::Battery));
    REQUIRE(!engine.SetFluids({}));
    engine.Update(0.1f, 1.0f);
    REQUIRE(engine.Rpm() > EngineAssembly::IdleRpm);
    REQUIRE(engine.Rpm() <= EngineAssembly::MaximumRpm);
    const float rpm = engine.Rpm();
    engine.Update(std::numeric_limits<float>::quiet_NaN(), 1.0f);
    REQUIRE(engine.Rpm() == rpm);
    engine.Update(0.1f, std::numeric_limits<float>::infinity());
    REQUIRE(engine.Rpm() == rpm);
    REQUIRE(engine.Stop());
    REQUIRE(!engine.Running());
    REQUIRE(engine.Rpm() == 0.0f);
    REQUIRE(engine.Loosen(PartId::Battery));
    REQUIRE(engine.Loosen(PartId::Battery));
    REQUIRE(engine.Unmount(PartId::Battery));
    REQUIRE(engine.ReturnHeldToShelf());
    REQUIRE(engine.Loosen(PartId::WiringHarness));
    REQUIRE(!engine.Start());
}

void TestSaveRoundTripsAndBadData() {
    EngineAssembly source;
    Install(source, PartId::Block);
    REQUIRE(source.PickUp(PartId::Crankshaft));
    REQUIRE(source.SetFluids({true,false,true}));
    auto partial = Saved(source);
    EngineAssembly loaded;
    std::istringstream input(partial);
    REQUIRE(loaded.Load(input));
    REQUIRE(Saved(loaded) == partial);
    REQUIRE(loaded.HeldPart() == PartId::Crankshaft);

    RejectWithoutMutation(loaded, "");
    RejectWithoutMutation(loaded, partial.substr(0, partial.size() / 2));
    RejectWithoutMutation(loaded, Changed(partial,"EAGE_MFC_ASSEMBLY 1", "EAGE_MFC_ASSEMBLY 2"));
    RejectWithoutMutation(loaded, Changed(partial,"FLUIDS 1 0 1", "FLUIDS 2 0 1"));
    RejectWithoutMutation(loaded, Changed(partial,"PARTS 24", "PARTS 23"));
    RejectWithoutMutation(loaded, Changed(partial,"\n0 2 4\n", "\n0 2 5\n"));
    RejectWithoutMutation(loaded, Changed(partial,"\n1 1 0\n", "\n1 1 1\n"));
    RejectWithoutMutation(loaded, Changed(partial,"\n2 0 0\n", "\n2 1 0\n"));
    RejectWithoutMutation(loaded, Changed(partial,"\n2 0 0\n", "\n2 2 2\n"));
    RejectWithoutMutation(loaded, Changed(partial,"\n2 0 0\n", "\n2 -1 0\n"));
    RejectWithoutMutation(loaded, Changed(partial,"\n2 0 0\n", "\n2 0 -1\n"));
    RejectWithoutMutation(loaded, Changed(partial,"\n2 0 0\n", "\n1 0 0\n"));
    RejectWithoutMutation(loaded, Changed(partial,"RUNNING 0", "RUNNING 1"));
    RejectWithoutMutation(loaded, Changed(partial,"RPM 0", "RPM 850"));
    RejectWithoutMutation(loaded, Changed(partial,"RPM 0", "RPM nan"));
    RejectWithoutMutation(loaded, Changed(partial,"RPM 0", "RPM inf"));
    RejectWithoutMutation(loaded, Changed(partial,"RPM 0", "RPM 0evil"));
    RejectWithoutMutation(loaded, partial + "EXTRA\n");

    EngineAssembly running;
    Assemble(running);
    REQUIRE(running.SetFluids({true,true,true}));
    REQUIRE(running.Start());
    running.Update(0.25f, .8f);
    const auto complete = Saved(running);
    std::istringstream completeInput(complete);
    REQUIRE(loaded.Load(completeInput));
    REQUIRE(loaded.Running());
    REQUIRE(loaded.Rpm() == running.Rpm());
    REQUIRE(Saved(loaded) == complete);
    RejectWithoutMutation(loaded, Changed(complete,"FLUIDS 1 1 1", "FLUIDS 1 0 1"));
    RejectWithoutMutation(loaded, Changed(complete,"\n23 2 2\n", "\n23 2 1\n"));

    std::ostringstream broken;
    broken.setstate(std::ios::badbit);
    REQUIRE(!running.Save(broken));
}

void TestReverseAssembly() {
    EngineAssembly engine;
    Assemble(engine);
    REQUIRE(engine.MountedCount() == PartCount);
    for (std::size_t i = PartCount; i-- > 0;) {
        const auto id = static_cast<PartId>(i);
        for (unsigned j = 0; j < GetPartDefinition(id).requiredBolts; ++j)
            REQUIRE(engine.Loosen(id));
        REQUIRE(engine.Unmount(id));
        REQUIRE(engine.ReturnHeldToShelf());
    }
    REQUIRE(engine.MountedCount() == 0);
    REQUIRE(!engine.HeldPart());
    REQUIRE(engine.FullyTightenedCount() == 0);
}
} // namespace

int main() {
    try {
        TestOrderingAndHand();
        TestAllSixPistons();
        TestWiringFluidsAndRunning();
        TestSaveRoundTripsAndBadData();
        TestReverseAssembly();
        std::cout << "MFC assembly: " << checks << " checks passed.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
