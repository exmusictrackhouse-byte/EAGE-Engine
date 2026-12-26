#include "Interaction.h"
#include <cmath>

namespace eage::physics
{
    using namespace math;

    namespace
    {
        constexpr uint64_t kKindDoor = 1, kKindItem = 2;
        uint64_t Pack(uint64_t kind, uint32_t id) { return (kind << 32) | id; }
        void Box(const Vec3& hinge, const Vec3& dir, const DoorDesc& d, Vec3& c, Vec3& h)
        {
            // Skrzydło: od zawiasu w kierunku dir na długość width; grubość prostopadle do dir.
            const bool alongX = std::fabs(dir.x) > 0.5f;
            const Vec3 end = hinge + dir * d.width;
            c = { (hinge.x + end.x) * 0.5f, hinge.y + d.height * 0.5f, (hinge.z + end.z) * 0.5f };
            h = alongX ? Vec3{ d.width * 0.5f, d.height * 0.5f, d.thickness * 0.5f }
                       : Vec3{ d.thickness * 0.5f, d.height * 0.5f, d.width * 0.5f };
        }
    }

    DoorId InteractionSystem::AddDoor(const DoorDesc& desc)
    {
        Door d;
        d.desc = desc;
        Box(desc.hinge, desc.closedDir, desc, d.closedC, d.closedH);
        Box(desc.hinge, desc.openDir, desc, d.openC, d.openH);
        const Vec3 c = desc.closedDir, o = desc.openDir;
        d.openAngle = std::atan2(c.z * o.x - c.x * o.z, c.x * o.x + c.z * o.z); // patrz konwencja Y-rot w MathTypes
        d.body = m_world.AddStaticBox(d.closedC, d.closedH, LayerDoor);
        m_doors.push_back(d);
        const DoorId id = static_cast<DoorId>(m_doors.size());
        m_world.SetUserData(d.body, Pack(kKindDoor, id));
        return id;
    }

    ItemId InteractionSystem::AddItem(int type, const std::string& name, const Vec3& c, const Vec3& h, bool dynamic)
    {
        Item it; it.type = type; it.name = name; it.alive = true;
        it.body = dynamic ? m_world.AddDynamicBox(c, h, 1.0f, LayerItem) : m_world.AddStaticBox(c, h, LayerItem);
        m_items.push_back(it);
        const ItemId id = static_cast<ItemId>(m_items.size());
        m_world.SetUserData(it.body, Pack(kKindItem, id));
        return id;
    }

    bool InteractionSystem::OccupantOverlaps() const
    {
        for (const CharacterController* c : m_occupants)
        {
            const CharacterState& s = c->State();
            const float r = c->Params().radius;
            const Vec3 center = s.position + Vec3{ 0, s.height * 0.5f, 0 };
            const Vec3 pen = m_world.ComputePenetration(center, r, std::max(0.0f, s.height * 0.5f - r), LayerDoor);
            if (LengthSq(pen) > 1e-8f) return true;
        }
        return false;
    }

    void InteractionSystem::Update(float dt)
    {
        for (size_t i = 0; i < m_doors.size(); ++i)
        {
            Door& d = m_doors[i];
            const float rate = d.desc.openSeconds > 1e-3f ? 1.0f / d.desc.openSeconds : 1000.0f;
            const float goal = d.target ? 1.0f : 0.0f;
            if (d.t == goal && d.collisionOpen == d.target) continue;
            d.t = d.t < goal ? std::min(goal, d.t + rate * dt) : std::max(goal, d.t - rate * dt);

            const bool wantOpenCollision = d.t >= 0.5f;
            if (wantOpenCollision != d.collisionOpen)
            {
                m_world.SetBoxShape(d.body, wantOpenCollision ? d.openC : d.closedC, wantOpenCollision ? d.openH : d.closedH);
                if (!wantOpenCollision && OccupantOverlaps())
                {   // ktoś stoi w przejściu: wróć do otwarcia (nie zgniataj)
                    m_world.SetBoxShape(d.body, d.openC, d.openH);
                    d.target = true;
                    m_events.push_back({ InteractionEvent::Type::DoorBlocked, static_cast<uint32_t>(i + 1) });
                }
                else d.collisionOpen = wantOpenCollision;
            }
        }
    }

    Target InteractionSystem::FindTarget(const Vec3& eye, const Vec3& dir, float reach) const
    {
        Target t;
        const RayHit h = m_world.Raycast(eye, eye + Normalize(dir, { 0, 0, 1 }) * reach, LayerAll);
        if (!h.hit) return t;
        const uint64_t u = m_world.GetUserData(h.body);
        const uint32_t kind = static_cast<uint32_t>(u >> 32), id = static_cast<uint32_t>(u & 0xFFFFFFFFu);
        if (kind == kKindDoor) { t.kind = Target::Kind::Door; t.id = id; t.distance = h.fraction * reach; }
        else if (kind == kKindItem && id > 0 && id <= m_items.size() && m_items[id - 1].alive) { t.kind = Target::Kind::Item; t.id = id; t.distance = h.fraction * reach; }
        return t;
    }

    bool InteractionSystem::Interact(const Target& t, Inventory& inv)
    {
        if (t.kind == Target::Kind::Door && t.id > 0 && t.id <= m_doors.size())
        {
            Door& d = m_doors[t.id - 1];
            if (d.desc.locked)
            {
                if (d.desc.keyItemType != 0 && inv.Has(d.desc.keyItemType))
                {
                    d.desc.locked = false;
                    m_events.push_back({ InteractionEvent::Type::DoorUnlocked, t.id });
                }
                else
                {
                    m_events.push_back({ InteractionEvent::Type::DoorLocked, t.id });
                    return true;
                }
            }
            d.target = !d.target;
            m_events.push_back({ d.target ? InteractionEvent::Type::DoorOpened : InteractionEvent::Type::DoorClosed, t.id });
            return true;
        }
        if (t.kind == Target::Kind::Item && t.id > 0 && t.id <= m_items.size())
        {
            Item& it = m_items[t.id - 1];
            if (!it.alive) return false;
            inv.Add(it.type);
            m_world.RemoveBody(it.body);
            it.alive = false;
            m_events.push_back({ InteractionEvent::Type::ItemPicked, t.id });
            return true;
        }
        return false;
    }

    float InteractionSystem::DoorAngle(DoorId id) const
    {
        if (id == 0 || id > m_doors.size()) return 0.0f;
        const Door& d = m_doors[id - 1];
        const float s = d.t * d.t * (3.0f - 2.0f * d.t); // smoothstep: łagodny start/koniec
        return d.openAngle * s;
    }
    bool InteractionSystem::DoorIsOpen(DoorId id) const { return id > 0 && id <= m_doors.size() && m_doors[id - 1].target; }
    Vec3 InteractionSystem::DoorHinge(DoorId id) const { return (id > 0 && id <= m_doors.size()) ? m_doors[id - 1].desc.hinge : Vec3{}; }
    bool InteractionSystem::ItemExists(ItemId id) const { return id > 0 && id <= m_items.size() && m_items[id - 1].alive; }
    const std::string& InteractionSystem::ItemName(ItemId id) const
    {
        static const std::string empty;
        return (id > 0 && id <= m_items.size()) ? m_items[id - 1].name : empty;
    }
}
