#include "difficulty.h"

#include <algorithm>

DifficultyController::Profile DifficultyController::profileForScore(int score)
{
    const int safeScore = std::max(0, score);
    // Smooth Ghibli World Tour difficulty progression calibrated for 960x540 @ 50Hz
    const qreal speed = std::min<qreal>(6.80, 4.40 + static_cast<qreal>(safeScore / 5) * 0.24);
    const int gap = std::max(166, 198 - (safeScore / 6) * 4);
    return { speed, gap };
}
