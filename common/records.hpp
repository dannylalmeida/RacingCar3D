#pragma once

#include <string>
#include <ctime>

/**
 * Estrutura para armazenar um recorde de tempo
 */
struct Record {
    float time;           // Tempo em segundos
    std::string date;     // Data no formato "DD/MM/YYYY"
    bool valid;           // Se o recorde é válido (foi estabelecido)
    
    Record() : time(0.0f), date(""), valid(false) {}
};

/**
 * Classe para gerenciar recordes de tempos de corrida
 */
class RecordsManager {
public:
    RecordsManager();
    
    /**
     * Verifica e atualiza recordes quando uma corrida termina
     * @param totalTime Tempo total da corrida
     * @param numLaps Número de voltas completadas
     */
    void checkAndUpdateRecord(float totalTime, int numLaps);
    
    /**
     * Obtém o recorde para um número específico de voltas
     * @param numLaps Número de voltas (1, 2 ou 3)
     * @return Referência ao recorde
     */
    const Record& getRecord(int numLaps) const;
    
    /**
     * Formata tempo em string (MM:SS.mm)
     */
    static std::string formatTime(float time);
    
    /**
     * Obtém data atual formatada (DD/MM/YYYY)
     */
    static std::string getCurrentDate();

private:
    Record record1Lap;   // Recorde de 1 volta
    Record record2Laps;  // Recorde de 2 voltas
    Record record3Laps;  // Recorde de 3 voltas
};

