#include "NavGrid.h"
#include <algorithm>
#include <cmath>
#include <queue>

namespace eage::ai
{
    using namespace math;
    using namespace physics;

    NavGrid::NavGrid(const NavParams& p) : m_p(p)
    {
        m_nx = std::max(1, static_cast<int>(std::ceil((p.boundsMax.x - p.boundsMin.x) / p.cellSize)));
        m_nz = std::max(1, static_cast<int>(std::ceil((p.boundsMax.z - p.boundsMin.z) / p.cellSize)));
    }

    void NavGrid::ClearanceCapsule(float groundY, Vec3& c, float& hs) const
    {
        const float h = std::max(2.0f * m_p.agentRadius, m_p.agentHeight - m_p.stepHeight);
        c = { 0.0f, groundY + m_p.stepHeight + 0.03f + h * 0.5f, 0.0f };
        hs = std::max(0.0f, h * 0.5f - m_p.agentRadius);
    }

    void NavGrid::BuildColumn(const IPhysicsWorld& w, int cx, int cz, std::vector<float>& heights) const
    {
        heights.clear();
        const float x = m_p.boundsMin.x + (cx + 0.5f) * m_p.cellSize;
        const float z = m_p.boundsMin.z + (cz + 0.5f) * m_p.cellSize;
        const float slopeCos = std::cos(m_p.maxSlopeDeg * kDeg2Rad);
        const float spacing = m_p.agentHeight;
        for (float y0 = m_p.boundsMax.y; y0 > m_p.boundsMin.y; y0 -= spacing)
        {
            const Vec3 start{ x, y0, z };
            // Start w bryle (np. wewnątrz stropu) - pomiń. Kolejny promień (wyżej/niżej) pokryje powierzchnie.
            if (LengthSq(w.ComputePenetration(start, 0.05f, 0.0f, m_p.nodeMask)) > 1e-10f) continue;
            const RayHit h = w.Raycast(start, { x, y0 - spacing - 0.3f, z }, m_p.nodeMask);
            if (!h.hit || h.normal.y < slopeCos) continue;
            const float gy = h.point.y;
            if (gy < m_p.boundsMin.y) continue;
            // wolna przestrzeń dla kapsuły agenta nad powierzchnią
            Vec3 center; float hs;
            ClearanceCapsule(gy, center, hs);
            center.x = x; center.z = z;
            if (LengthSq(w.ComputePenetration(center, m_p.agentRadius, hs, m_p.nodeMask)) > 1e-10f) continue;
            bool dup = false;
            for (float e : heights) if (std::fabs(e - gy) < 0.05f) { dup = true; break; }
            if (!dup) heights.push_back(gy);
        }
        std::sort(heights.begin(), heights.end());
    }

    void NavGrid::Build(const IPhysicsWorld& w)
    {
        m_nodes.clear();
        m_colStart.assign(static_cast<size_t>(m_nx) * m_nz, 0);
        m_colCount.assign(static_cast<size_t>(m_nx) * m_nz, 0);
        std::vector<float> hs;
        for (int cz = 0; cz < m_nz; ++cz)
            for (int cx = 0; cx < m_nx; ++cx)
            {
                const int col = cz * m_nx + cx;
                BuildColumn(w, cx, cz, hs);
                m_colStart[col] = static_cast<int>(m_nodes.size());
                m_colCount[col] = static_cast<int>(hs.size());
                for (float y : hs) m_nodes.push_back({ y, col });
            }
        m_g.assign(m_nodes.size(), 0.0f);
        m_parent.assign(m_nodes.size(), -1);
        m_stamp.assign(m_nodes.size(), 0);
        m_curStamp = 0;
    }

    void NavGrid::RebuildRegion(const IPhysicsWorld& w, const Vec3&, const Vec3&)
    {
        // Prosta, poprawna implementacja: przebudowa całości (koszt jednorazowy, patrz docs: ~ms-dziesiątki ms dla 40x40 m).
        // Węzły kolumn mają zmienną długość, więc częściowa podmiana wymagałaby przeindeksowania.
        Build(w);
    }

    Vec3 NavGrid::NodePos(int n) const
    {
        const Node& nd = m_nodes[n];
        const int cx = nd.col % m_nx, cz = nd.col / m_nx;
        return { m_p.boundsMin.x + (cx + 0.5f) * m_p.cellSize, nd.y, m_p.boundsMin.z + (cz + 0.5f) * m_p.cellSize };
    }

    int NavGrid::FindNode(const Vec3& p) const
    {
        const int cx0 = static_cast<int>(std::floor((p.x - m_p.boundsMin.x) / m_p.cellSize));
        const int cz0 = static_cast<int>(std::floor((p.z - m_p.boundsMin.z) / m_p.cellSize));
        int best = -1; float bestScore = 1e9f;
        for (int ring = 0; ring <= 2 && best < 0; ++ring)
            for (int dz = -ring; dz <= ring; ++dz)
                for (int dx = -ring; dx <= ring; ++dx)
                {
                    if (std::max(std::abs(dx), std::abs(dz)) != ring) continue;
                    const int cx = cx0 + dx, cz = cz0 + dz;
                    if (cx < 0 || cz < 0 || cx >= m_nx || cz >= m_nz) continue;
                    const int col = cz * m_nx + cx;
                    for (int k = 0; k < m_colCount[col]; ++k)
                    {
                        const int n = m_colStart[col] + k;
                        const float dy = std::fabs(m_nodes[n].y - p.y);
                        if (dy > 1.0f) continue;
                        const Vec3 np = NodePos(n);
                        const float score = Length(Vec3{ np.x - p.x, dy * 2.0f, np.z - p.z });
                        if (score < bestScore) { bestScore = score; best = n; }
                    }
                }
        return best;
    }

    bool NavGrid::EdgeClear(const IPhysicsWorld& w, int a, int b) const
    {
        const Vec3 pa = NodePos(a), pb = NodePos(b);
        const float hi = std::max(pa.y, pb.y);
        Vec3 c; float hs;
        ClearanceCapsule(hi, c, hs);   // na wyższym poziomie, z pominięciem dolnych stepHeight
        const Vec3 from{ pa.x, c.y, pa.z }, to{ pb.x, c.y, pb.z };
        return !w.SweepCapsule(from, to, m_p.agentRadius, hs, m_p.edgeMask).hit;
    }

    bool NavGrid::FindPath(const IPhysicsWorld& w, const Vec3& from, const Vec3& to, std::vector<Vec3>& out, bool smooth)
    {
        out.clear();
        m_lastExpanded = 0;
        if (m_nodes.empty()) return false;
        const int s = FindNode(from), g = FindNode(to);
        if (s < 0 || g < 0) return false;
        if (s == g) { out.push_back(NodePos(g)); return true; }

        ++m_curStamp;
        auto octile = [&](int n) {
            const Vec3 a = NodePos(n), b = NodePos(g);
            const float dx = std::fabs(a.x - b.x), dz = std::fabs(a.z - b.z);
            return (dx + dz) + (1.41421356f - 2.0f) * std::min(dx, dz) + std::fabs(a.y - b.y) * 0.5f;
        };
        using QE = std::pair<float, int>;
        std::priority_queue<QE, std::vector<QE>, std::greater<QE>> open;
        std::vector<char> closed(m_nodes.size(), 0);
        m_g[s] = 0.0f; m_parent[s] = -1; m_stamp[s] = m_curStamp;
        open.push({ octile(s), s });

        bool found = false;
        while (!open.empty())
        {
            const int cur = open.top().second; open.pop();
            if (closed[cur]) continue;
            closed[cur] = 1;
            ++m_lastExpanded;
            if (cur == g) { found = true; break; }

            const int cx = m_nodes[cur].col % m_nx, cz = m_nodes[cur].col / m_nx;
            for (int dz = -1; dz <= 1; ++dz)
                for (int dx = -1; dx <= 1; ++dx)
                {
                    if (!dx && !dz) continue;
                    const int nx = cx + dx, nz = cz + dz;
                    if (nx < 0 || nz < 0 || nx >= m_nx || nz >= m_nz) continue;
                    const int col = nz * m_nx + nx;
                    for (int k = 0; k < m_colCount[col]; ++k)
                    {
                        const int nb = m_colStart[col] + k;
                        if (closed[nb]) continue;
                        const float dy = std::fabs(m_nodes[nb].y - m_nodes[cur].y);
                        if (dy > m_p.stepHeight + 0.02f) continue;
                        if (!EdgeClear(w, cur, nb)) continue;
                        const float step = (dx && dz ? 1.41421356f : 1.0f) * m_p.cellSize + dy * 0.5f;
                        const float ng = m_g[cur] + step;
                        if (m_stamp[nb] != m_curStamp || ng < m_g[nb])
                        {
                            m_stamp[nb] = m_curStamp; m_g[nb] = ng; m_parent[nb] = cur;
                            open.push({ ng + octile(nb), nb });
                        }
                    }
                }
        }
        if (!found) return false;

        std::vector<int> chain;
        for (int n = g; n >= 0; n = m_parent[n]) chain.push_back(n);
        std::reverse(chain.begin(), chain.end());

        // Wygładzanie: skracaj tylko po płaskim terenie (schody zostawiamy węzeł po węźle).
        std::vector<int> keep;
        keep.push_back(chain.front());
        size_t i = 0;
        while (i + 1 < chain.size())
        {
            size_t j = chain.size() - 1;
            if (smooth)
            {
                for (; j > i + 1; --j)
                {
                    bool flat = true;
                    for (size_t k = i; k <= j && flat; ++k) flat = std::fabs(m_nodes[chain[k]].y - m_nodes[chain[i]].y) < 0.05f;
                    if (flat && EdgeClear(w, chain[i], chain[j])) break;
                }
            }
            else j = i + 1;
            keep.push_back(chain[j]);
            i = j;
        }
        for (size_t k = 1; k < keep.size(); ++k) out.push_back(NodePos(keep[k]));
        if (out.empty()) out.push_back(NodePos(g));
        return true;
    }
}
