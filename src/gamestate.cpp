#include "../common/gamestate.hpp"
#include <algorithm>
#include <limits>

GameState::GameState()
    : elapsedTime(0.0f),
      lapStartTime(0.0f),
      lastLapTime(0.0f),
      bestLapTime(std::numeric_limits<float>::max()),
      currentLap(0),
      maxLaps(3),
      raceFinished(false),
      hasCrossedStart(false) {
}

void GameState::update(float deltaTime) {
    if (!raceFinished) {
        elapsedTime += deltaTime;
    }
}

void GameState::reset() {
    elapsedTime = 0.0f;
    lapStartTime = 0.0f;
    lastLapTime = 0.0f;
    currentLap = 0;
    raceFinished = false;
    hasCrossedStart = false;
}

void GameState::onFinishLineCrossed() {
    if (currentLap == 0) {
        // Primeira vez passando pela linha de meta - inicia a corrida
        currentLap = 1;
        lapStartTime = elapsedTime;
        hasCrossedStart = true;
    } else if (hasCrossedStart) {
        // Completa uma volta
        float lapTime = elapsedTime - lapStartTime;
        lastLapTime = lapTime;
        
        if (lapTime < bestLapTime) {
            bestLapTime = lapTime;
        }
        
        currentLap++;
        lapStartTime = elapsedTime;
        
        // Verifica se a corrida terminou
        if (currentLap > maxLaps) {
            raceFinished = true;
        }
    }
}

