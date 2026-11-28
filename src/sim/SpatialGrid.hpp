#pragma once

#include "sim/Vec2.hpp"

#include <algorithm>
#include <vector>

// Uniformes Gitter zur schnellen Nachbarsuche.
// Zellgroesse = Wechselwirkungsradius, damit reicht es, die 3x3 Nachbarzellen
// abzusuchen. Aufbau per Counting Sort in O(n), ohne dynamische Allokation pro Frame.
class SpatialGrid {
public:
    void configure(float cellSize, float worldWidth, float worldHeight);
    void build(const std::vector<Vec2>& positions);

    // Ruft f(index) fuer jeden Partikel in den 3x3 Zellen um p auf.
    template <class F>
    void forEachCandidate(Vec2 p, F&& f) const {
        const int cx = cellX(p.x);
        const int cy = cellY(p.y);
        const int x0 = std::max(cx - 1, 0), x1 = std::min(cx + 1, m_cols - 1);
        const int y0 = std::max(cy - 1, 0), y1 = std::min(cy + 1, m_rows - 1);
        for (int y = y0; y <= y1; ++y) {
            const int row = y * m_cols;
            for (int x = x0; x <= x1; ++x) {
                const int c = row + x;
                for (int k = m_cellStart[c]; k < m_cellStart[c + 1]; ++k)
                    f(m_indices[k]);
            }
        }
    }

private:
    int cellX(float x) const { return std::clamp(static_cast<int>(x * m_invCell), 0, m_cols - 1); }
    int cellY(float y) const { return std::clamp(static_cast<int>(y * m_invCell), 0, m_rows - 1); }

    float m_invCell = 1.f;
    int m_cols = 1;
    int m_rows = 1;
    std::vector<int> m_cellStart; // Groesse cols*rows + 1
    std::vector<int> m_fill;
    std::vector<int> m_indices;
    std::vector<int> m_cellOf;
};
