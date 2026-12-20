#ifndef HOSPITAL_SYSTEM_H
#define HOSPITAL_SYSTEM_H

#include "DataStructures.h"
#include "Patient.h"
#include <string>
#include <vector>

struct ActionResult {
    bool ok;
    std::string message;
};

class HospitalSystem {
private:
    EmergencyPriorityQueue emergencyQueue;
    RegistrationQueue registrationQueue;
    PatientHistoryList treatedHistory;
    CancelledStack cancelledStack;
    DoctorRotationList doctorRoster;

    int nextArrivalOrder;
    std::string activeFilePath;
    std::string historyFilePath;
    std::string doctorsFilePath;
    std::vector<std::string> activityLog;

    bool idExists(int id) const;
    void addActivity(const std::string& text);

public:
    HospitalSystem(const std::string& activeFile = "data/active_patients.txt",
                   const std::string& historyFile = "data/treated_history.txt",
                   const std::string& doctorsFile = "data/doctors.txt");

    // Core operations (used by both console app and web server)
    ActionResult admitEmergency(int id, const std::string& name, int age,
                                const std::string& condition, EmergencyLevel priority);
    ActionResult addToRegistration(int id, const std::string& name, int age,
                                   const std::string& condition, EmergencyLevel priority);
    ActionResult processNextRegistration();
    ActionResult treatNextPatient();
    void refreshSlaEscalations();
    ActionResult cancelPatient(int id);
    ActionResult restoreLastCancelled();
    ActionResult updateWaitingPatient(int id, const std::string& newCondition, EmergencyLevel newPriority);
    ActionResult sortHistory(const std::string& by);

    // Doctor shift rotation operations (Circular Linked List)
    ActionResult addDoctor(int id, const std::string& name,
                           const std::string& specialty, const std::string& shift);
    ActionResult removeDoctor(int id);
    ActionResult rotateDoctorShift();

    // Console helpers
    void searchByIdConsole(int id) const;
    void searchByNameConsole(const std::string& query) const;
    void showEmergencyQueue() const { emergencyQueue.display(); }
    void showRegistrationQueue() const { registrationQueue.display(); }
    void showTreatedHistory(bool reverse = false) const { treatedHistory.display(reverse); }
    void showCancelled() const { cancelledStack.display(); }
    void showDoctors() const { doctorRoster.display(); }
    void showSummary() const;

    // Web serialization & export
    std::string buildStateJson(bool reverseHistory = false,
                               const std::string& search = "",
                               int priorityFilter = 0) const;
    std::string exportHistoryCsv() const;

    // Persistence
    void saveToFiles() const;
    void loadFromFiles();
};

#endif
