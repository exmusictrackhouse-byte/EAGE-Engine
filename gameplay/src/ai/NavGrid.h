#pragma once
// Siatka nawigacyjna wielopoziomowa budowana z zapytań IPhysicsWorld (raycast + kapsuła), A* z wygładzaniem.
// Krawędzie sprawdzane są leniwie (przy ekspansji A*), więc zmiana stanu drzwi działa bez przebudowy;
// zmianę geometrii statycznej obejmuje RebuildRegion().
#include "../physics/PhysicsWorld.h"
#include <vector>

namespace eage::ai
{
    using physics::IPhysicsWorld;
    using math::Vec3;

    struct NavParams
    {
        Vec3  boundsMin{ -20, -1, -20 };
        Vec3  boundsMax{ 20, 8, 20 };
        float cellSize     = 0.5f;
        float agentRadius  = 0.3f;
        float agentHeight  = 1.8f;
        float stepHeight   = 0.35f;
        float maxSlopeDeg  = 50.0f;
        // Węzły (poziomy podłogi) liczone tylko względem geometrii statycznej, żeby zmiana stanu drzwi nie
        // unieważniała siatki; drzwi (i inne ruchome blokady) sprawdzane są leniwie przy krawędziach.
        uint32_t nodeMask = physics::LayerStatic;
        uint32_t edgeMask = physics::LayerStatic | physics::LayerDoor; // bez LayerDoor: NPC "przechodzi" przez drzwi
    };

    class NavGrid
    {
    public:
        explicit NavGrid(const NavParams& p);

        void Build(const IPhysicsWorld& world);
        void RebuildRegion(const IPhysicsWorld& world, const Vec3& mn, const Vec3& mx); // przebudowuje nawet całą siatkę, jeśli region duży
        // Zwraca false, jeśli brak ścieżki. out: pozycje stóp, bez punktu startowego, z punktem końcowym.
        bool FindPath(const IPhysicsWorld& world, const Vec3& from, const Vec3& to, std::vector<Vec3>& out, bool smooth = true);

        size_t NodeCount() const { return m_nodes.size(); }
        size_t LastExpanded() const { return m_lastExpanded; }
        const NavParams& Params() const { return m_p; }

    private:
        struct Node { float y; int col; };
        void BuildColumn(const IPhysicsWorld& world, int cx, int cz, std::vector<float>& heights) const;
        int  FindNode(const Vec3& p) const;
        bool EdgeClear(const IPhysicsWorld& world, int a, int b) const;
        Vec3 NodePos(int n) const;
        // Kapsuła prześwitu: dolne stepHeight ignorowane (kontroler pokona to krokiem), więc schody nie
        // unieważniają węzłów. Zwraca środek i połowę odcinka.
        void ClearanceCapsule(float groundY, Vec3& center, float& halfSeg) const;

        NavParams m_p;
        int m_nx = 0, m_nz = 0;
        std::vector<Node> m_nodes;
        std::vector<int>  m_colStart, m_colCount; // węzły kolumny: [start, start+count)
        // dane A* (ponownie używane między zapytaniami)
        std::vector<float> m_g;
        std::vector<int>   m_parent;
        std::vector<uint32_t> m_stamp;
        uint32_t m_curStamp = 0;
        size_t m_lastExpanded = 0;
    };
}
