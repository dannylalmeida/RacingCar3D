#include "../common/records.hpp"
#include <sstream>
#include <iomanip>
#include <ctime>
#include <limits>

RecordsManager::RecordsManager() {
    // Inicializa recordes como inválidos
}

void RecordsManager::checkAndUpdateRecord(float totalTime, int numLaps) {
    Record* targetRecord = nullptr;
    
    // Seleciona o recorde apropriado baseado no número de voltas
    if (numLaps == 1) {
        targetRecord = &record1Lap;
    } else if (numLaps == 2) {
        targetRecord = &record2Laps;
    } else if (numLaps == 3) {
        targetRecord = &record3Laps;
    } else {
        return; // Número de voltas inválido
    }
    
    // Se não há recorde válido ou o novo tempo é melhor, atualiza
    if (!targetRecord->valid || totalTime < targetRecord->time) {
        targetRecord->time = totalTime;
        targetRecord->date = getCurrentDate();
        targetRecord->valid = true;
    }
}

const Record& RecordsManager::getRecord(int numLaps) const {
    if (numLaps == 1) {
        return record1Lap;
    } else if (numLaps == 2) {
        return record2Laps;
    } else if (numLaps == 3) {
        return record3Laps;
    }
    // Retorna um recorde inválido se o número de voltas não for válido
    static Record invalid;
    return invalid;
}

std::string RecordsManager::formatTime(float time) {
    int minutes = static_cast<int>(time) / 60;
    int seconds = static_cast<int>(time) % 60;
    int centiseconds = static_cast<int>((time - static_cast<int>(time)) * 100);
    
    std::stringstream ss;
    ss << std::setfill('0') << std::setw(2) << minutes << ":"
       << std::setfill('0') << std::setw(2) << seconds << "."
       << std::setfill('0') << std::setw(2) << centiseconds;
    
    return ss.str();
}

std::string RecordsManager::getCurrentDate() {
    std::time_t now = std::time(nullptr);
    std::tm* timeinfo = std::localtime(&now);
    
    std::stringstream ss;
    ss << std::setfill('0') << std::setw(2) << timeinfo->tm_mday << "/"
       << std::setfill('0') << std::setw(2) << (timeinfo->tm_mon + 1) << "/"
       << (1900 + timeinfo->tm_year);
    
    return ss.str();
}

