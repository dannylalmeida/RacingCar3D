#pragma once

#include <chrono>

class GameState {
public:
    GameState();
    
    void update(float deltaTime);
    void reset();
    void onFinishLineCrossed();
    
    // Getters
    float getElapsedTime() const { return elapsedTime; }
    int getCurrentLap() const { return currentLap; }
    int getMaxLaps() const { return maxLaps; }
    bool isRaceFinished() const { return raceFinished; }
    float getLastLapTime() const { return lastLapTime; }
    float getBestLapTime() const { return bestLapTime; }
    
    // Setters
    void setMaxLaps(int laps) { maxLaps = laps; }
    
private:
    float elapsedTime;      // Tempo total decorrido
    float lapStartTime;     // Tempo quando a volta começou
    float lastLapTime;      // Tempo da última volta completada
    float bestLapTime;      // Melhor tempo de volta
    int currentLap;         // Volta atual (começa em 0, primeira volta é 1)
    int maxLaps;            // Número máximo de voltas (padrão: 3)
    bool raceFinished;      // Se a corrida terminou
    bool hasCrossedStart;   // Para evitar múltiplas detecções
};

