#include "sim/SpatialGrid.hpp"

#include <cmath>

void SpatialGrid::configure(float cellSize, float worldWidth, float worldHeight) {
    m_invCell = 1.f / cellSize;
    m_cols = std::max(1, static_cast<int>(std::ceil(worldWidth * m_invCell)));
    m_rows = std::max(1, static_cast<int>(std::ceil(worldHeight * m_invCell)));
    m_cellStart.assign(static_cast<size_t>(m_cols * m_rows + 1), 0);
    m_fill.assign(static_cast<size_t>(m_cols * m_rows), 0);
}

void SpatialGrid::build(const std::vector<Vec2>& positions) {
    const int n = static_cast<int>(positions.size());
    const int cells = m_cols * m_rows;

    m_cellOf.resize(static_cast<size_t>(n));
    m_indices.resize(static_cast<size_t>(n));
    std::fill(m_cellStart.begin(), m_cellStart.end(), 0);

    // 1) Partikel pro Zelle zaehlen
    for (int i = 0; i < n; ++i) {
        const int c = cellY(positions[i].y) * m_cols + cellX(positions[i].x);
        m_cellOf[i] = c;
        ++m_cellStart[c + 1];
    }
    // 2) Praefixsumme -> Startindex jeder Zelle
    for (int c = 0; c < cells; ++c)
        m_cellStart[c + 1] += m_cellStart[c];
    // 3) Indizes einsortieren
    std::copy(m_cellStart.begin(), m_cellStart.end() - 1, m_fill.begin());
    for (int i = 0; i < n; ++i)
        m_indices[m_fill[m_cellOf[i]]++] = i;
}
