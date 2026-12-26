#pragma once
// Interakcje z drzwiami i przedmiotami. Drzwi są osobnymi obiektami: kolizja to pudełko AABB w jednym z dwóch
// stanów (zamknięte / otwarte 90°); kąt animacji (do renderu) jest ciągły. Kolizja przełącza się w połowie
// ruchu. Drzwi nie zamkną się na postaci stojącej w przejściu (zatrzymają się i wrócą do otwarcia).
#include "CharacterController.h"
#include <string>
#include <vector>

namespace eage::physics
{
    using DoorId = uint32_t;
    using ItemId = uint32_t;

    struct DoorDesc
    {
        Vec3  hinge{};                 // punkt zawiasu na podłodze (świat)
        Vec3  closedDir{ 1, 0, 0 };    // oś-wyrównany kierunek skrzydła w stanie zamkniętym (±X lub ±Z)
        Vec3  openDir{ 0, 0, -1 };     // kierunek skrzydła po otwarciu (prostopadły do closedDir)
        float width = 0.9f, height = 2.0f, thickness = 0.08f;
        float openSeconds = 0.8f;
        bool  locked = false;
        int   keyItemType = 0;         // typ przedmiotu odblokowującego (0 = brak)
    };

    struct Target
    {
        enum class Kind { None, Door, Item } kind = Kind::None;
        uint32_t id = 0;
        float distance = 0.0f;
    };

    struct InteractionEvent
    {
        enum class Type { DoorOpened, DoorClosed, DoorLocked, DoorUnlocked, DoorBlocked, ItemPicked } type;
        uint32_t id = 0;
    };

    class Inventory
    {
    public:
        void Add(int itemType) { m_items.push_back(itemType); }
        bool Has(int itemType) const { for (int t : m_items) if (t == itemType) return true; return false; }
        size_t Count() const { return m_items.size(); }
        const std::vector<int>& Items() const { return m_items; }
    private:
        std::vector<int> m_items;
    };

    class InteractionSystem
    {
    public:
        explicit InteractionSystem(IPhysicsWorld& world) : m_world(world) {}

        DoorId AddDoor(const DoorDesc& desc);
        ItemId AddItem(int itemType, const std::string& name, const Vec3& center, const Vec3& half, bool dynamic = false);

        // Postacie, które nie mogą zostać przygniecione zamykanymi drzwiami.
        void RegisterOccupant(const CharacterController* c) { m_occupants.push_back(c); }

        void Update(float dt);

        // Promień z oczu postaci wzdłuż kierunku patrzenia; zwraca pierwszy obiekt interaktywny w zasięgu.
        Target FindTarget(const Vec3& eye, const Vec3& dir, float reach = 2.0f) const;
        // Wykonuje akcję (otwórz/zamknij/podnieś). Zwraca true, jeśli coś się wydarzyło.
        bool Interact(const Target& t, Inventory& inv);

        // Dla renderu:
        float DoorAngle(DoorId id) const;    // radiany, obrót wokół osi Y względem stanu zamkniętego (konwencja XMMatrixRotationY)
        bool  DoorIsOpen(DoorId id) const;   // docelowy stan
        Vec3  DoorHinge(DoorId id) const;
        bool  ItemExists(ItemId id) const;
        const std::string& ItemName(ItemId id) const;

        std::vector<InteractionEvent> TakeEvents() { auto e = std::move(m_events); m_events.clear(); return e; }

    private:
        struct Door
        {
            DoorDesc desc;
            BodyId body = kInvalidBody;
            Vec3 closedC, closedH, openC, openH;
            float openAngle = 0.0f, t = 0.0f; // t: 0 zamknięte .. 1 otwarte
            bool target = false, collisionOpen = false;
        };
        struct Item { int type = 0; std::string name; BodyId body = kInvalidBody; bool alive = false; };

        bool OccupantOverlaps() const;

        IPhysicsWorld& m_world;
        std::vector<Door> m_doors;   // DoorId = indeks + 1
        std::vector<Item> m_items;   // ItemId = indeks + 1
        std::vector<const CharacterController*> m_occupants;
        std::vector<InteractionEvent> m_events;
    };
}
