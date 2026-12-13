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

struct Patient {
    int id;
    std::string name;
    int age;
    std::string condition;
    EmergencyLevel priority;
    int arrivalOrder;
    std::string arrivalTime;

    Patient()
        : id(0), age(0), priority(EmergencyLevel::LOW), arrivalOrder(0), arrivalTime("--:--") {}

    Patient(int id, const std::string& name, int age,
            const std::string& condition, EmergencyLevel priority,
            int arrivalOrder, const std::string& arrivalTime = "")
        : id(id), name(name), age(age), condition(condition),
          priority(priority), arrivalOrder(arrivalOrder),
          arrivalTime(arrivalTime.empty() ? currentTimeString() : arrivalTime) {}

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
