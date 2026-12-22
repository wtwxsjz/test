#include "difficulty.h"

DifficultyController::Profile DifficultyController::profileForScore(int score) {
    if (score < 5) {
        return {5.00, 180};
    }
    if (score < 10) {
        return {5.25, 175};
    }
    if (score < 15) {
        return {5.50, 170};
    }
    if (score < 20) {
        return {5.75, 165};
    }
    if (score < 25) {
        return {6.00, 160};
    }
    if (score < 30) {
        return {6.25, 155};
    }
    if (score < 35) {
        return {6.50, 150};
    }
    if (score < 40) {
        return {6.75, 150};
    }
    if (score < 45) {
        return {7.00, 150};
    }
    if (score < 50) {
        return {7.25, 150};
    }
    return {7.50, 150};
}
