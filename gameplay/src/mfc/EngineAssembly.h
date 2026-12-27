#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <iosfwd>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace eage::mfc {

// Stable save identifiers. Append new values and bump the save version when
// changing this model. Bolt counts/dependencies are gameplay simplifications,
// not a repair manual for a real engine.
enum class PartId : std::uint8_t {
    Block, Crankshaft, Piston1, Piston2, Piston3, Piston4, Piston5, Piston6,
    OilPump, OilPan, HeadGasket, CylinderHead, Camshaft, TimingSet, ValveCover,
    InjectionPump, Intake, Exhaust, Starter, Alternator, Belt, OilFilter,
    WiringHarness, Battery, Count
};

inline constexpr std::size_t PartCount = static_cast<std::size_t>(PartId::Count);

enum class PartLocation : std::uint8_t { OnShelf, Held, Mounted };

struct PartDefinition {
    PartId id{};
    const char* name = ""; // ASCII Polish for the existing debug renderer.
    std::vector<PartId> prerequisites;
    unsigned requiredBolts = 0;
};

struct PartState {
    PartLocation location = PartLocation::OnShelf;
    unsigned tightenedBolts = 0;
};

struct FluidState {
    bool oil = false;
    bool diesel = false;
    bool coolant = false;
};

struct ActionResult {
    bool ok = false;
    std::string message;
    explicit operator bool() const noexcept { return ok; }
};

std::span<const PartDefinition> GetPartDefinitions();
const PartDefinition& GetPartDefinition(PartId id); // throws for invalid ids

class EngineAssembly {
public:
    static constexpr unsigned SaveVersion = 1;
    static constexpr float IdleRpm = 850.0f;
    static constexpr float MaximumRpm = 4500.0f;

    const PartState& State(PartId id) const; // throws for invalid ids
    std::optional<PartId> HeldPart() const noexcept;
    unsigned MountedCount() const noexcept;
    unsigned FullyTightenedCount() const;
    bool IsFullyTightened(PartId id) const;
    bool IsComplete() const;

    ActionResult PickUp(PartId id);
    ActionResult ReturnHeldToShelf();
    ActionResult MountHeld();
    ActionResult Tighten(PartId id); // one bolt per action
    ActionResult Loosen(PartId id);  // one bolt per action
    ActionResult Unmount(PartId id); // transfers into the empty hand

    const FluidState& Fluids() const noexcept { return m_fluids; }
    ActionResult SetFluids(FluidState fluids);
    std::vector<std::string> DiagnoseStart() const;
    ActionResult Start();
    ActionResult Stop();
    bool Running() const noexcept { return m_running; }
    float Rpm() const noexcept { return m_rpm; }
    // Test tachometer only: no combustion, torque or drivetrain simulation.
    void Update(float seconds, float throttle);

    // Strict versioned text format. Invalid/truncated/contradictory input never
    // changes this object. Save writes no paths and owns no filesystem state.
    ActionResult Save(std::ostream& output) const;
    ActionResult Load(std::istream& input);

private:
    std::array<PartState, PartCount> m_parts{};
    FluidState m_fluids{};
    bool m_running = false;
    float m_rpm = 0.0f;

    std::optional<PartId> MountedDependent(PartId id) const;
    ActionResult Validate() const;
};

} // namespace eage::mfc
