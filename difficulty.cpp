#include "difficulty.h"

DifficultyController::Profile DifficultyController::profileForScore(int score) {
    if (score < 5) {
        return {5.00, 180};
    }
    if (score < 10) {
        return {5.25, 176};
    }
    if (score < 15) {
        return {5.50, 172};
    }
    if (score < 20) {
        return {5.75, 168};
    }
    if (score < 25) {
        return {6.00, 164};
    }
    if (score < 30) {
        return {6.25, 160};
    }
    return {6.50, 156};
}
