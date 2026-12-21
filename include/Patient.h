#ifndef PATIENT_H
#define PATIENT_H

#include <ctime>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

enum class EmergencyLevel {
    CRITICAL = 1,
    HIGH = 2,
    MEDIUM = 3,
    LOW = 4
};

inline std::string levelToString(EmergencyLevel level) {
    switch (level) {
        case EmergencyLevel::CRITICAL: return "Critical";
        case EmergencyLevel::HIGH:     return "High";
        case EmergencyLevel::MEDIUM:   return "Medium";
        case EmergencyLevel::LOW:      return "Low";
        default:                       return "Low";
    }
}

inline EmergencyLevel intToLevel(int val) {
    if (val == 1) return EmergencyLevel::CRITICAL;
    if (val == 2) return EmergencyLevel::HIGH;
    if (val == 3) return EmergencyLevel::MEDIUM;
    return EmergencyLevel::LOW;
}

inline std::string currentTimeString() {
    std::time_t now = std::time(nullptr);
    std::tm* lt = std::localtime(&now);
    if (!lt) return "--:--";
    std::ostringstream oss;
    oss << std::put_time(lt, "%I:%M %p");
    return oss.str();
}

inline int slaThresholdSeconds(EmergencyLevel level) {
    switch (level) {
        case EmergencyLevel::CRITICAL: return 300;   // 5 min
        case EmergencyLevel::HIGH:     return 900;   // 15 min
        case EmergencyLevel::MEDIUM:   return 1800;  // 30 min
        case EmergencyLevel::LOW:      return 3600;  // 60 min
        default:                       return 3600;
    }
}

inline std::string requiredSpecialtyForCondition(const std::string& condition) {
    std::string c = condition;
    for (char& ch : c) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    if (c.find("chest") != std::string::npos || c.find("cardiac") != std::string::npos ||
        c.find("heart") != std::string::npos || c.find("angina") != std::string::npos) {
        return "Cardiology";
    }
    if (c.find("trauma") != std::string::npos || c.find("surgery") != std::string::npos ||
        c.find("bleed") != std::string::npos || c.find("wound") != std::string::npos) {
        return "Trauma & Surgery";
    }
    if (c.find("stroke") != std::string::npos || c.find("head") != std::string::npos ||
        c.find("seizure") != std::string::npos || c.find("neuro") != std::string::npos ||
        c.find("concussion") != std::string::npos) {
        return "Neurology";
    }
    if (c.find("fracture") != std::string::npos || c.find("bone") != std::string::npos ||
        c.find("sprain") != std::string::npos || c.find("dislocation") != std::string::npos) {
        return "Orthopedics";
    }
    if (c.find("breath") != std::string::npos || c.find("asthma") != std::string::npos ||
        c.find("lung") != std::string::npos || c.find("respiratory") != std::string::npos) {
        return "Pulmonology";
    }
    if (c.find("pediatric") != std::string::npos || c.find("child") != std::string::npos ||
        c.find("infant") != std::string::npos) {
        return "Pediatrics";
    }
    return "Emergency Medicine";
}

struct Patient {
    int id;
    std::string name;
    int age;
    std::string condition;
    EmergencyLevel priority;
    int arrivalOrder;
    std::string arrivalTime;
    long long arrivalEpoch;
    bool slaEscalated;

    Patient()
        : id(0), age(0), priority(EmergencyLevel::LOW), arrivalOrder(0),
          arrivalTime("--:--"), arrivalEpoch(static_cast<long long>(std::time(nullptr))),
          slaEscalated(false) {}

    Patient(int id, const std::string& name, int age,
            const std::string& condition, EmergencyLevel priority,
            int arrivalOrder, const std::string& arrivalTime = "")
        : id(id), name(name), age(age), condition(condition),
          priority(priority), arrivalOrder(arrivalOrder),
          arrivalTime(arrivalTime.empty() ? currentTimeString() : arrivalTime),
          arrivalEpoch(static_cast<long long>(std::time(nullptr))),
          slaEscalated(false) {}

    void printRow(int pos = -1) const {
        if (pos > 0) {
            std::cout << std::left << std::setw(6) << pos;
        }
        std::cout << std::left
                  << std::setw(8)  << id
                  << std::setw(20) << name
                  << std::setw(6)  << age
                  << std::setw(22) << condition
                  << std::setw(11) << levelToString(priority)
                  << std::setw(10) << arrivalTime
                  << "\n";
    }
};

#endif
