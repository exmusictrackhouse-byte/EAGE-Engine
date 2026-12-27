#include "EngineAssembly.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <istream>
#include <limits>
#include <locale>
#include <ostream>
#include <sstream>
#include <stdexcept>

namespace eage::mfc {
namespace {

constexpr std::size_t Index(PartId id) noexcept {
    return static_cast<std::size_t>(id);
}
constexpr bool ValidId(PartId id) noexcept { return Index(id) < PartCount; }

const std::array<PartDefinition, PartCount> definitions{{
    {PartId::Block, "Blok R6", {}, 4},
    {PartId::Crankshaft, "Wal korbowy", {PartId::Block}, 6},
    {PartId::Piston1, "Tlok 1 z korbowodem", {PartId::Crankshaft}, 2},
    {PartId::Piston2, "Tlok 2 z korbowodem", {PartId::Crankshaft}, 2},
    {PartId::Piston3, "Tlok 3 z korbowodem", {PartId::Crankshaft}, 2},
    {PartId::Piston4, "Tlok 4 z korbowodem", {PartId::Crankshaft}, 2},
    {PartId::Piston5, "Tlok 5 z korbowodem", {PartId::Crankshaft}, 2},
    {PartId::Piston6, "Tlok 6 z korbowodem", {PartId::Crankshaft}, 2},
    {PartId::OilPump, "Pompa oleju", {PartId::Crankshaft}, 3},
    {PartId::OilPan, "Miska olejowa", {PartId::Piston1, PartId::Piston2,
        PartId::Piston3, PartId::Piston4, PartId::Piston5, PartId::Piston6,
        PartId::OilPump}, 12},
    {PartId::HeadGasket, "Uszczelka glowicy", {PartId::Piston1, PartId::Piston2,
        PartId::Piston3, PartId::Piston4, PartId::Piston5, PartId::Piston6}, 0},
    {PartId::CylinderHead, "Glowica R6", {PartId::HeadGasket}, 10},
    {PartId::Camshaft, "Walek rozrzadu", {PartId::CylinderHead}, 6},
    {PartId::TimingSet, "Naped rozrzadu", {PartId::Camshaft, PartId::Crankshaft}, 4},
    {PartId::ValveCover, "Pokrywa zaworow", {PartId::TimingSet}, 6},
    {PartId::InjectionPump, "Mechaniczna pompa wtryskowa", {PartId::TimingSet}, 3},
    {PartId::Intake, "Kolektor dolotowy", {PartId::CylinderHead}, 6},
    {PartId::Exhaust, "Kolektor wydechowy", {PartId::CylinderHead}, 6},
    {PartId::Starter, "Rozrusznik", {PartId::Block}, 2},
    {PartId::Alternator, "Alternator", {PartId::Block}, 2},
    {PartId::Belt, "Pasek osprzetu", {PartId::Alternator, PartId::TimingSet}, 1},
    {PartId::OilFilter, "Filtr oleju", {PartId::OilPump}, 1},
    {PartId::WiringHarness, "Wiazka elektryczna", {PartId::Starter,
        PartId::Alternator, PartId::InjectionPump}, 3},
    {PartId::Battery, "Akumulator", {PartId::WiringHarness}, 2}
}};

ActionResult Ok(std::string text) { return {true, std::move(text)}; }
ActionResult Error(std::string text) { return {false, std::move(text)}; }
ActionResult RunningError() { return Error("Najpierw wylacz silnik."); }
ActionResult InvalidIdError() { return Error("Nieznana czesc."); }

} // namespace

std::span<const PartDefinition> GetPartDefinitions() { return definitions; }

const PartDefinition& GetPartDefinition(PartId id) {
    if (!ValidId(id)) throw std::out_of_range("MFC: invalid part id");
    return definitions[Index(id)];
}

const PartState& EngineAssembly::State(PartId id) const {
    if (!ValidId(id)) throw std::out_of_range("MFC: invalid part id");
    return m_parts[Index(id)];
}

std::optional<PartId> EngineAssembly::HeldPart() const noexcept {
    for (std::size_t i = 0; i < PartCount; ++i)
        if (m_parts[i].location == PartLocation::Held) return static_cast<PartId>(i);
    return std::nullopt;
}

unsigned EngineAssembly::MountedCount() const noexcept {
    return static_cast<unsigned>(std::count_if(m_parts.begin(), m_parts.end(),
        [](const PartState& p) { return p.location == PartLocation::Mounted; }));
}

bool EngineAssembly::IsFullyTightened(PartId id) const {
    if (!ValidId(id)) return false;
    const auto& state = m_parts[Index(id)];
    return state.location == PartLocation::Mounted &&
           state.tightenedBolts == definitions[Index(id)].requiredBolts;
}

unsigned EngineAssembly::FullyTightenedCount() const {
    unsigned result = 0;
    for (const auto& definition : definitions)
        if (IsFullyTightened(definition.id)) ++result;
    return result;
}

bool EngineAssembly::IsComplete() const { return FullyTightenedCount() == PartCount; }

ActionResult EngineAssembly::PickUp(PartId id) {
    if (!ValidId(id)) return InvalidIdError();
    if (m_running) return RunningError();
    if (HeldPart()) return Error("Masz juz czesc w reku. Q odklada ja na polke.");
    auto& state = m_parts[Index(id)];
    if (state.location != PartLocation::OnShelf)
        return Error("Ta czesc nie lezy na polce.");
    state.location = PartLocation::Held;
    return Ok(std::string("Podniesiono: ") + definitions[Index(id)].name);
}

ActionResult EngineAssembly::ReturnHeldToShelf() {
    if (m_running) return RunningError();
    const auto held = HeldPart();
    if (!held) return Error("Nie trzymasz zadnej czesci.");
    m_parts[Index(*held)] = {PartLocation::OnShelf, 0};
    return Ok(std::string("Odlozono na polke: ") + definitions[Index(*held)].name);
}

ActionResult EngineAssembly::MountHeld() {
    if (m_running) return RunningError();
    const auto held = HeldPart();
    if (!held) return Error("Najpierw podnies czesc z polki.");
    const auto& definition = definitions[Index(*held)];
    for (const auto prerequisite : definition.prerequisites) {
        if (!IsFullyTightened(prerequisite))
            return Error(std::string("Najpierw zamontuj i dokrec: ") +
                         definitions[Index(prerequisite)].name);
    }
    m_parts[Index(*held)] = {PartLocation::Mounted, 0};
    return Ok(std::string("Zamontowano: ") + definition.name +
        (definition.requiredBolts ? ". Dokrec mocowania." : "."));
}

std::optional<PartId> EngineAssembly::MountedDependent(PartId id) const {
    for (const auto& definition : definitions) {
        if (m_parts[Index(definition.id)].location != PartLocation::Mounted) continue;
        if (std::find(definition.prerequisites.begin(), definition.prerequisites.end(),
                      id) != definition.prerequisites.end()) return definition.id;
    }
    return std::nullopt;
}

ActionResult EngineAssembly::Tighten(PartId id) {
    if (!ValidId(id)) return InvalidIdError();
    if (m_running) return RunningError();
    auto& state = m_parts[Index(id)];
    const auto& definition = definitions[Index(id)];
    if (state.location != PartLocation::Mounted) return Error("Czesc nie jest zamontowana.");
    if (state.tightenedBolts >= definition.requiredBolts)
        return Error(definition.requiredBolts ? "Wszystkie mocowania sa dokrecone."
                                             : "Ta czesc nie wymaga srub.");
    ++state.tightenedBolts;
    return Ok("Dokrecono mocowanie " + std::to_string(state.tightenedBolts) + "/" +
              std::to_string(definition.requiredBolts) + ".");
}

ActionResult EngineAssembly::Loosen(PartId id) {
    if (!ValidId(id)) return InvalidIdError();
    if (m_running) return RunningError();
    auto& state = m_parts[Index(id)];
    if (state.location != PartLocation::Mounted) return Error("Czesc nie jest zamontowana.");
    if (!state.tightenedBolts) return Error("Wszystkie mocowania sa odkrecone.");
    if (const auto dependent = MountedDependent(id))
        return Error(std::string("Najpierw zdemontuj: ") + definitions[Index(*dependent)].name);
    --state.tightenedBolts;
    return Ok("Odkrecono jedno mocowanie. Pozostalo: " +
              std::to_string(state.tightenedBolts) + ".");
}

ActionResult EngineAssembly::Unmount(PartId id) {
    if (!ValidId(id)) return InvalidIdError();
    if (m_running) return RunningError();
    auto& state = m_parts[Index(id)];
    if (state.location != PartLocation::Mounted) return Error("Czesc nie jest zamontowana.");
    if (HeldPart()) return Error("Najpierw odloz trzymana czesc na polke.");
    if (const auto dependent = MountedDependent(id))
        return Error(std::string("Najpierw zdemontuj: ") + definitions[Index(*dependent)].name);
    if (state.tightenedBolts) return Error("Najpierw odkrec wszystkie mocowania.");
    state = {PartLocation::Held, 0};
    return Ok(std::string("Zdemontowano do reki: ") + definitions[Index(id)].name);
}

ActionResult EngineAssembly::SetFluids(FluidState fluids) {
    if (m_running) return RunningError();
    m_fluids = fluids;
    return Ok("Zaktualizowano olej, diesel i chlodziwo.");
}

std::vector<std::string> EngineAssembly::DiagnoseStart() const {
    std::vector<std::string> issues;
    for (const auto& definition : definitions) {
        const auto& state = m_parts[Index(definition.id)];
        if (state.location != PartLocation::Mounted)
            issues.push_back(std::string("Brak: ") + definition.name + ".");
        else if (state.tightenedBolts != definition.requiredBolts)
            issues.push_back(std::string("Nie dokrecono: ") + definition.name + " (" +
                std::to_string(state.tightenedBolts) + "/" +
                std::to_string(definition.requiredBolts) + ").");
    }
    if (!m_fluids.oil) issues.emplace_back("Brak oleju silnikowego.");
    if (!m_fluids.diesel) issues.emplace_back("Brak oleju napedowego (diesel).");
    if (!m_fluids.coolant) issues.emplace_back("Brak chlodziwa.");
    return issues;
}

ActionResult EngineAssembly::Start() {
    if (m_running) return Ok("Silnik juz pracuje.");
    const auto issues = DiagnoseStart();
    if (!issues.empty()) return Error(issues.front());
    m_running = true;
    m_rpm = IdleRpm;
    return Ok("Rozruch testowy: silnik pracuje.");
}

ActionResult EngineAssembly::Stop() {
    m_running = false;
    m_rpm = 0.0f;
    return Ok("Silnik wylaczony.");
}

void EngineAssembly::Update(float seconds, float throttle) {
    if (!m_running) { m_rpm = 0.0f; return; }
    if (!std::isfinite(seconds) || seconds <= 0.0f || !std::isfinite(throttle)) return;
    const float target = IdleRpm + (MaximumRpm - IdleRpm) * std::clamp(throttle, 0.0f, 1.0f);
    const float factor = 1.0f - std::exp(-std::min(seconds, 1.0f) * 6.0f);
    m_rpm = std::clamp(m_rpm + (target - m_rpm) * factor, IdleRpm, MaximumRpm);
}

ActionResult EngineAssembly::Validate() const {
    unsigned held = 0;
    for (const auto& definition : definitions) {
        const auto& state = m_parts[Index(definition.id)];
        if (state.location != PartLocation::OnShelf && state.location != PartLocation::Held &&
            state.location != PartLocation::Mounted) return Error("Nieprawidlowy stan czesci.");
        if (state.location == PartLocation::Held) ++held;
        if (state.tightenedBolts > definition.requiredBolts ||
            (state.location != PartLocation::Mounted && state.tightenedBolts != 0))
            return Error("Nieprawidlowa liczba dokreconych mocowan.");
        if (state.location == PartLocation::Mounted)
            for (const auto prerequisite : definition.prerequisites)
                if (!IsFullyTightened(prerequisite))
                    return Error("Zapis narusza kolejnosc montazu.");
    }
    if (held > 1) return Error("Zapis zawiera kilka czesci w reku.");
    if (!std::isfinite(m_rpm)) return Error("Nieprawidlowe obroty silnika.");
    if (m_running) {
        if (m_rpm < IdleRpm || m_rpm > MaximumRpm || !DiagnoseStart().empty())
            return Error("Zapis zawiera niemozliwy stan pracujacego silnika.");
    } else if (m_rpm != 0.0f) return Error("Wylaczony silnik musi miec zerowe obroty.");
    return Ok("Stan poprawny.");
}

ActionResult EngineAssembly::Save(std::ostream& output) const {
    if (const auto valid = Validate(); !valid) return valid;
    try {
        std::ostringstream data;
        data.imbue(std::locale::classic());
        data << "EAGE_MFC_ASSEMBLY " << SaveVersion << '\n'
             << "FLUIDS " << static_cast<int>(m_fluids.oil) << ' '
             << static_cast<int>(m_fluids.diesel) << ' ' << static_cast<int>(m_fluids.coolant) << '\n'
             << "RUNNING " << static_cast<int>(m_running) << '\n'
             << "RPM " << std::setprecision(std::numeric_limits<float>::max_digits10) << m_rpm << '\n'
             << "PARTS " << PartCount << '\n';
        for (std::size_t i = 0; i < PartCount; ++i)
            data << i << ' ' << static_cast<unsigned>(m_parts[i].location) << ' '
                 << m_parts[i].tightenedBolts << '\n';
        data << "END\n";
        output << data.str();
        if (!output) return Error("Nie udalo sie zapisac stanu silnika.");
        return Ok("Zapisano stan silnika.");
    } catch (const std::ios_base::failure&) {
        return Error("Blad strumienia podczas zapisu silnika.");
    }
}

ActionResult EngineAssembly::Load(std::istream& input) {
    // Parse into an independent object; commit only after the entire file and
    // all cross-part invariants have been validated.
    EngineAssembly candidate;
    try {
        std::string tag;
        int version = 0, oil = 0, diesel = 0, coolant = 0, running = 0;
        std::size_t count = 0;
        if (!(input >> tag >> version) || tag != "EAGE_MFC_ASSEMBLY" || version != SaveVersion)
            return Error("Nieobslugiwany naglowek lub wersja zapisu MFC.");
        if (!(input >> tag >> oil >> diesel >> coolant) || tag != "FLUIDS" ||
            (oil != 0 && oil != 1) || (diesel != 0 && diesel != 1) ||
            (coolant != 0 && coolant != 1)) return Error("Nieprawidlowy zapis plynow.");
        if (!(input >> tag >> running) || tag != "RUNNING" || (running != 0 && running != 1))
            return Error("Nieprawidlowy zapis stanu rozruchu.");
        // The serialized number always uses the classic decimal point. Parse
        // it in a separate classic-locale stream, independent of caller locale.
        std::string rpmToken;
        if (!(input >> tag >> rpmToken) || tag != "RPM") return Error("Brak obrotow w zapisie.");
        std::istringstream rpmStream(rpmToken);
        rpmStream.imbue(std::locale::classic());
        if (!(rpmStream >> candidate.m_rpm) || !rpmStream.eof() || !std::isfinite(candidate.m_rpm))
            return Error("Nieprawidlowe obroty w zapisie.");
        if (!(input >> tag >> count) || tag != "PARTS" || count != PartCount)
            return Error("Nieprawidlowa liczba czesci w zapisie.");
        for (std::size_t i = 0; i < PartCount; ++i) {
            int id = -1, location = -1, bolts = -1;
            if (!(input >> id >> location >> bolts) || id != static_cast<int>(i) ||
                location < 0 || location > static_cast<int>(PartLocation::Mounted) || bolts < 0 ||
                static_cast<unsigned>(bolts) > definitions[i].requiredBolts)
                return Error("Nieprawidlowy rekord czesci w zapisie.");
            candidate.m_parts[i] = {static_cast<PartLocation>(location), static_cast<unsigned>(bolts)};
        }
        if (!(input >> tag) || tag != "END") return Error("Zapis jest niekompletny.");
        // Ignore trailing whitespace, reject any other data. peek() avoids
        // setting failbit on the ordinary successful end-of-file path.
        input >> std::ws;
        if (input.bad() || (input.fail() && !input.eof()) ||
            (!input.eof() && input.peek() != std::char_traits<char>::eof()))
            return Error("Dodatkowe lub uszkodzone dane po koncu zapisu.");
        candidate.m_fluids = {oil == 1, diesel == 1, coolant == 1};
        candidate.m_running = running == 1;
        if (const auto valid = candidate.Validate(); !valid) return valid;
        *this = std::move(candidate);
        return Ok("Wczytano stan silnika.");
    } catch (const std::ios_base::failure&) {
        return Error("Blad strumienia podczas odczytu silnika.");
    }
}

} // namespace eage::mfc
