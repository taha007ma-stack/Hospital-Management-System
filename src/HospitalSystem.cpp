#include "../include/HospitalSystem.h"
#include <fstream>
#include <iostream>
#include <sstream>

static std::string sanitizePipe(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (char c : s) {
        if (c == '|') out += '/';
        else if (c == '\r' || c == '\n') out += ' ';
        else out += c;
    }
    return out;
}

static std::string escapeJson(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 8);
    for (char c : s) {
        if (c == '"') out += "\\\"";
        else if (c == '\\') out += "\\\\";
        else if (c == '\n') out += "\\n";
        else if (c == '\r') out += "\\r";
        else if (c == '\t') out += "\\t";
        else out += c;
    }
    return out;
}

static std::string escapeCsv(const std::string& s) {
    std::string out = "\"";
    for (char c : s) {
        if (c == '"') out += "\"\"";
        else out += c;
    }
    out += "\"";
    return out;
}

static std::string patientJson(const Patient& p, int pos = -1) {
    std::ostringstream out;
    out << "{\"id\":" << p.id
        << ",\"name\":\"" << escapeJson(p.name) << "\""
        << ",\"age\":" << p.age
        << ",\"condition\":\"" << escapeJson(p.condition) << "\""
        << ",\"priority\":\"" << levelToString(p.priority) << "\""
        << ",\"priorityRank\":" << static_cast<int>(p.priority)
        << ",\"arrivalOrder\":" << p.arrivalOrder
        << ",\"arrivalTime\":\"" << escapeJson(p.arrivalTime) << "\""
        << ",\"arrivalEpoch\":" << p.arrivalEpoch
        << ",\"slaThresholdSec\":" << slaThresholdSeconds(p.priority)
        << ",\"slaEscalated\":" << (p.slaEscalated ? "true" : "false")
        << ",\"targetSpecialty\":\"" << escapeJson(requiredSpecialtyForCondition(p.condition)) << "\"";
    if (pos > 0) {
        out << ",\"position\":" << pos;
    }
    out << "}";
    return out.str();
}

static std::string doctorJson(const Doctor& d, bool active) {
    std::ostringstream out;
    out << "{\"id\":" << d.id
        << ",\"name\":\"" << escapeJson(d.name) << "\""
        << ",\"specialty\":\"" << escapeJson(d.specialty) << "\""
        << ",\"treatedCount\":" << d.treatedCount
        << ",\"onDuty\":" << (active ? "true" : "false")
        << "}";
    return out.str();
}

static bool matchesFilter(const Patient& p, const std::string& rawQuery, int prioFilter) {
    if (prioFilter >= 1 && prioFilter <= 4 && static_cast<int>(p.priority) != prioFilter) {
        return false;
    }
    std::string q = rawQuery;
    while (!q.empty() && (q.front() == ' ' || q.front() == '#')) q.erase(q.begin());
    while (!q.empty() && q.back() == ' ') q.pop_back();
    if (q.empty()) return true;

    if (std::to_string(p.id).find(q) != std::string::npos) return true;
    if (toLowerText(p.name).find(q) != std::string::npos) return true;
    if (toLowerText(p.condition).find(q) != std::string::npos) return true;
    if (toLowerText(levelToString(p.priority)).find(q) != std::string::npos) return true;
    return false;
}

HospitalSystem::HospitalSystem(const std::string& activeFile,
                               const std::string& historyFile,
                               const std::string& doctorsFile)
    : nextArrivalOrder(1), activeFilePath(activeFile),
      historyFilePath(historyFile), doctorsFilePath(doctorsFile) {
    loadFromFiles();
    if (doctorRoster.isEmpty()) {
        doctorRoster.addDoctor(Doctor(201, "Dr. Ayesha Malik", "Emergency Medicine", 0));
        doctorRoster.addDoctor(Doctor(202, "Dr. Usman Tariq", "Cardiology", 0));
        doctorRoster.addDoctor(Doctor(203, "Dr. Sana Raza", "Trauma & Surgery", 0));
        saveToFiles();
    }
}

bool HospitalSystem::idExists(int id) const {
    return patientIndex.contains(id);
}

void HospitalSystem::addActivity(const std::string& text) {
    std::string entry = currentTimeString() + " — " + text;
    activityLog.insert(activityLog.begin(), entry);
    if (activityLog.size() > 30) {
        activityLog.pop_back();
    }
}

ActionResult HospitalSystem::admitEmergency(int id, const std::string& name, int age,
                                            const std::string& condition, EmergencyLevel priority) {
    if (id <= 0 || name.empty() || age < 0 || age > 130 || condition.empty()) {
        return {false, "Please fill in valid patient details."};
    }
    if (idExists(id)) {
        return {false, "Patient ID #" + std::to_string(id) + " is already in use."};
    }

    Patient p(id, sanitizePipe(name), age, sanitizePipe(condition), priority, nextArrivalOrder++);
    emergencyQueue.enqueue(p);
    patientIndex.insert(p);
    saveToFiles();

    addActivity("Admitted " + name + " (#" + std::to_string(id) + ") as " + levelToString(priority));
    std::string msg = "Admitted " + name + " to Emergency Queue (" + levelToString(priority) + ").";
    if (priority == EmergencyLevel::CRITICAL) {
        msg += " Prioritized at the front!";
    }
    return {true, msg};
}

ActionResult HospitalSystem::addToRegistration(int id, const std::string& name, int age,
                                               const std::string& condition, EmergencyLevel priority) {
    if (id <= 0 || name.empty() || age < 0 || age > 130 || condition.empty()) {
        return {false, "Please fill in valid patient details."};
    }
    if (idExists(id)) {
        return {false, "Patient ID #" + std::to_string(id) + " is already in use."};
    }

    Patient p(id, sanitizePipe(name), age, sanitizePipe(condition), priority, nextArrivalOrder++);
    registrationQueue.enqueue(p);
    patientIndex.insert(p);
    addActivity("Checked in " + name + " (#" + std::to_string(id) + ") at Registration Desk");
    return {true, "Added " + name + " to Registration Desk."};
}

ActionResult HospitalSystem::processNextRegistration() {
    Patient p;
    if (!registrationQueue.dequeue(p)) {
        return {false, "No patients waiting at the Registration Desk."};
    }

    emergencyQueue.enqueue(p);
    saveToFiles();
    addActivity("Moved " + p.name + " (#" + std::to_string(p.id) + ") to Emergency Queue");
    return {true, "Moved " + p.name + " into the Emergency Queue."};
}

void HospitalSystem::refreshSlaEscalations() {
    auto escalated = emergencyQueue.applySlaEscalation(static_cast<long long>(std::time(nullptr)));
    if (escalated.empty()) return;
    for (const auto& p : escalated) {
        addActivity("SLA Auto-Escalated " + p.name + " (#" + std::to_string(p.id) +
                    ") to " + levelToString(p.priority));
    }
    saveToFiles();
}

ActionResult HospitalSystem::treatNextPatient() {
    refreshSlaEscalations();
    Patient p;
    if (!emergencyQueue.dequeue(p)) {
        return {false, "Emergency Queue is currently empty."};
    }

    treatedHistory.append(p);

    Doctor assigned;
    bool specialtyMatched = false;
    std::string targetSpec = requiredSpecialtyForCondition(p.condition);
    std::string docSuffix;
    if (doctorRoster.recordMatchedTreatmentAndRotate(targetSpec, assigned, specialtyMatched)) {
        docSuffix = " by " + assigned.name +
                    (specialtyMatched ? " (" + assigned.specialty + " match)" : "");
    }

    saveToFiles();
    addActivity("Treated " + p.name + " (#" + std::to_string(p.id) + ", " +
                levelToString(p.priority) + ")" + docSuffix);
    return {true, "Now treating " + p.name + " (" + levelToString(p.priority) + ")" + docSuffix + "."};
}

ActionResult HospitalSystem::cancelPatient(int id) {
    Patient removed;
    if (!emergencyQueue.removeById(id, removed)) {
        return {false, "Patient #" + std::to_string(id) + " not found in Emergency Queue."};
    }

    cancelledStack.push(removed);
    patientIndex.remove(id);
    saveToFiles();
    addActivity("Cancelled visit for " + removed.name + " (#" + std::to_string(id) + ")");
    return {true, "Cancelled " + removed.name + ". You can restore them from the Cancelled tab."};
}

ActionResult HospitalSystem::restoreLastCancelled() {
    Patient restored;
    if (!cancelledStack.pop(restored)) {
        return {false, "No cancelled patients available to restore."};
    }

    emergencyQueue.enqueue(restored);
    patientIndex.insert(restored);
    saveToFiles();
    addActivity("Restored " + restored.name + " (#" + std::to_string(restored.id) + ") to Emergency Queue");
    return {true, "Restored " + restored.name + " back into the Emergency Queue."};
}

ActionResult HospitalSystem::updateWaitingPatient(int id, const std::string& newCondition,
                                                  EmergencyLevel newPriority) {
    Patient existing;
    if (!emergencyQueue.removeById(id, existing)) {
        return {false, "Patient #" + std::to_string(id) + " not found in Emergency Queue."};
    }

    std::string oldLevel = levelToString(existing.priority);
    if (!newCondition.empty()) {
        existing.condition = sanitizePipe(newCondition);
    }
    existing.priority = newPriority;

    // Re-insert so the queue stays ordered by the updated urgency
    emergencyQueue.enqueue(existing);
    patientIndex.insert(existing);
    saveToFiles();

    addActivity("Re-triaged " + existing.name + " (#" + std::to_string(id) + "): " +
                oldLevel + " -> " + levelToString(newPriority));
    return {true, "Updated " + existing.name + " to " + levelToString(newPriority) + " priority."};
}

ActionResult HospitalSystem::sortHistory(const std::string& by) {
    if (by == "priority") {
        treatedHistory.sortByPriority();
        saveToFiles();
        addActivity("Sorted treated records by severity");
        return {true, "Treated history sorted by severity."};
    }
    treatedHistory.sortByArrival();
    saveToFiles();
    addActivity("Sorted treated records by arrival order");
    return {true, "Treated history sorted by arrival order."};
}

ActionResult HospitalSystem::addDoctor(int id, const std::string& name,
                                       const std::string& specialty) {
    if (id <= 0 || name.empty() || specialty.empty()) {
        return {false, "Please provide valid doctor ID, name, and specialty."};
    }
    if (doctorRoster.idExists(id)) {
        return {false, "Doctor ID #" + std::to_string(id) + " already exists in rotation."};
    }
    doctorRoster.addDoctor(Doctor(id, sanitizePipe(name), sanitizePipe(specialty), 0));
    saveToFiles();
    addActivity("Added " + name + " (" + specialty + ") to on-duty rotation");
    return {true, "Added " + name + " to on-duty doctor rotation."};
}

ActionResult HospitalSystem::removeDoctor(int id) {
    Doctor removed;
    if (!doctorRoster.removeById(id, removed)) {
        return {false, "Doctor ID #" + std::to_string(id) + " not found."};
    }
    saveToFiles();
    addActivity("Removed " + removed.name + " from on-duty rotation");
    return {true, "Removed " + removed.name + " from rotation."};
}

ActionResult HospitalSystem::rotateDoctorShift() {
    Doctor nextDoc;
    if (!doctorRoster.rotateNext(nextDoc)) {
        return {false, "No doctors available in rotation."};
    }
    addActivity("Rotated duty shift -> " + nextDoc.name + " (" + nextDoc.specialty + ") now on duty");
    return {true, nextDoc.name + " (" + nextDoc.specialty + ") is now on duty."};
}

void HospitalSystem::searchByIdConsole(int id) const {
    Patient found;
    int pos = 0;
    if (emergencyQueue.findById(id, found, pos)) {
        std::cout << "\nFound in Emergency Queue (Position #" << pos << "):\n";
        found.printRow(pos);
        return;
    }
    if (registrationQueue.findById(id, found, pos)) {
        std::cout << "\nFound at Registration Desk (Position #" << pos << "):\n";
        found.printRow(pos);
        return;
    }
    if (treatedHistory.findById(id, found)) {
        std::cout << "\nFound in Treated History:\n";
        found.printRow();
        return;
    }
    std::cout << "\nNo patient found with ID " << id << ".\n";
}

void HospitalSystem::searchByNameConsole(const std::string& query) const {
    std::string q = toLowerText(query);
    bool any = false;

    std::cout << "\n-- Emergency Queue --\n";
    auto active = emergencyQueue.getAll();
    for (size_t i = 0; i < active.size(); ++i) {
        if (toLowerText(active[i].name).find(q) != std::string::npos) {
            active[i].printRow(static_cast<int>(i + 1));
            any = true;
        }
    }
    if (!any) std::cout << "  (No matches)\n";

    any = false;
    std::cout << "\n-- Treated History --\n";
    auto hist = treatedHistory.getAll(false);
    for (const auto& p : hist) {
        if (toLowerText(p.name).find(q) != std::string::npos) {
            p.printRow();
            any = true;
        }
    }
    if (!any) std::cout << "  (No matches)\n";
}

void HospitalSystem::showSummary() const {
    std::cout << "\n--- Hospital Summary ---\n"
              << "Waiting in Emergency Queue : " << emergencyQueue.size() << "\n"
              << "Waiting at Registration    : " << registrationQueue.size() << "\n"
              << "Total Treated Patients     : " << treatedHistory.size() << "\n"
              << "Recently Cancelled         : " << cancelledStack.size() << "\n";
}

std::string HospitalSystem::buildStateJson(bool reverseHistory,
                                           const std::string& search,
                                           int priorityFilter) const {
    std::string lowerQ = toLowerText(search);
    int suggestedId = 100 + nextArrivalOrder;
    while (idExists(suggestedId)) suggestedId++;

    auto activeAll = emergencyQueue.getAll();
    auto regAll = registrationQueue.getAll();
    auto histAll = treatedHistory.getAll(reverseHistory);
    auto cancelledAll = cancelledStack.getAll();
    auto docsAll = doctorRoster.getAll();

    int nextDocId = 201 + doctorRoster.size();
    while (doctorRoster.idExists(nextDocId)) nextDocId++;

    int cCrit = 0, cHigh = 0, cMed = 0, cLow = 0;
    for (const auto& p : activeAll) {
        if (p.priority == EmergencyLevel::CRITICAL) cCrit++;
        else if (p.priority == EmergencyLevel::HIGH) cHigh++;
        else if (p.priority == EmergencyLevel::MEDIUM) cMed++;
        else cLow++;
    }

    std::ostringstream out;
    out << "{";
    out << "\"stats\":{"
        << "\"emergencyCount\":" << emergencyQueue.size() << ","
        << "\"registrationCount\":" << registrationQueue.size() << ","
        << "\"treatedCount\":" << treatedHistory.size() << ","
        << "\"cancelledCount\":" << cancelledStack.size() << ","
        << "\"doctorCount\":" << doctorRoster.size() << ","
        << "\"nextSuggestedId\":" << suggestedId << ","
        << "\"nextDoctorId\":" << nextDocId << ","
        << "\"breakdown\":{"
        << "\"critical\":" << cCrit << ","
        << "\"high\":" << cHigh << ","
        << "\"medium\":" << cMed << ","
        << "\"low\":" << cLow << "}"
        << "},";

    out << "\"currentDoctor\":";
    Doctor curDoc;
    if (doctorRoster.getCurrent(curDoc)) {
        out << doctorJson(curDoc, true);
    } else {
        out << "null";
    }
    out << ",";

    out << "\"doctors\":[";
    for (size_t i = 0; i < docsAll.size(); ++i) {
        if (i > 0) out << ",";
        out << doctorJson(docsAll[i], i == 0);
    }
    out << "],";

    // Next up patient (always unfiltered top of emergency queue)
    out << "\"nextPatient\":";
    if (!activeAll.empty()) {
        out << patientJson(activeAll[0], 1);
    } else {
        out << "null";
    }
    out << ",";

    out << "\"nextMatchedDoctor\":";
    if (!activeAll.empty()) {
        Doctor matchedDoc;
        bool isSpecMatch = false;
        std::string targetSpec = requiredSpecialtyForCondition(activeAll[0].condition);
        if (doctorRoster.peekMatchedDoctor(targetSpec, matchedDoc, isSpecMatch)) {
            out << "{\"id\":" << matchedDoc.id
                << ",\"name\":\"" << escapeJson(matchedDoc.name) << "\""
                << ",\"specialty\":\"" << escapeJson(matchedDoc.specialty) << "\""
                << ",\"specialtyMatched\":" << (isSpecMatch ? "true" : "false")
                << ",\"targetSpecialty\":\"" << escapeJson(targetSpec) << "\"}";
        } else {
            out << "null";
        }
    } else {
        out << "null";
    }
    out << ",";

    out << "\"emergencyQueue\":[";
    bool first = true;
    for (size_t i = 0; i < activeAll.size(); ++i) {
        if (matchesFilter(activeAll[i], lowerQ, priorityFilter)) {
            if (!first) out << ",";
            out << patientJson(activeAll[i], static_cast<int>(i + 1));
            first = false;
        }
    }
    out << "],";

    out << "\"registrationQueue\":[";
    first = true;
    for (size_t i = 0; i < regAll.size(); ++i) {
        if (matchesFilter(regAll[i], lowerQ, priorityFilter)) {
            if (!first) out << ",";
            out << patientJson(regAll[i], static_cast<int>(i + 1));
            first = false;
        }
    }
    out << "],";

    out << "\"treatedHistory\":[";
    first = true;
    for (const auto& p : histAll) {
        if (matchesFilter(p, lowerQ, priorityFilter)) {
            if (!first) out << ",";
            out << patientJson(p);
            first = false;
        }
    }
    out << "],";

    out << "\"cancelledList\":[";
    first = true;
    for (const auto& p : cancelledAll) {
        if (matchesFilter(p, lowerQ, priorityFilter)) {
            if (!first) out << ",";
            out << patientJson(p);
            first = false;
        }
    }
    out << "],";

    out << "\"activityLog\":[";
    for (size_t i = 0; i < activityLog.size(); ++i) {
        if (i > 0) out << ",";
        out << "\"" << escapeJson(activityLog[i]) << "\"";
    }
    out << "],";

    auto bstInorder = patientIndex.inorder();
    out << "\"bst\":{\"size\":" << patientIndex.size()
        << ",\"height\":" << patientIndex.height()
        << ",\"inorder\":[";
    for (size_t i = 0; i < bstInorder.size(); ++i) {
        if (i > 0) out << ",";
        out << patientJson(bstInorder[i]);
    }
    out << "]}}";

    return out.str();
}

std::string HospitalSystem::exportHistoryCsv() const {
    std::ostringstream out;
    out << "Status,Patient ID,Name,Age,Medical Condition,Priority,Arrival Time\n";

    for (const auto& p : emergencyQueue.getAll()) {
        out << "Waiting," << p.id << "," << escapeCsv(p.name) << "," << p.age << ","
            << escapeCsv(p.condition) << "," << levelToString(p.priority) << ","
            << escapeCsv(p.arrivalTime) << "\n";
    }
    for (const auto& p : treatedHistory.getAll(false)) {
        out << "Treated," << p.id << "," << escapeCsv(p.name) << "," << p.age << ","
            << escapeCsv(p.condition) << "," << levelToString(p.priority) << ","
            << escapeCsv(p.arrivalTime) << "\n";
    }
    return out.str();
}

void HospitalSystem::saveToFiles() const {
    std::ofstream activeOut(activeFilePath);
    if (activeOut.is_open()) {
        for (const auto& p : emergencyQueue.getAll()) {
            activeOut << p.id << "|" << p.name << "|" << p.age << "|"
                      << p.condition << "|" << static_cast<int>(p.priority) << "|"
                      << p.arrivalOrder << "|" << p.arrivalTime << "|"
                      << p.arrivalEpoch << "|" << (p.slaEscalated ? 1 : 0) << "\n";
        }
    }

    std::ofstream histOut(historyFilePath);
    if (histOut.is_open()) {
        for (const auto& p : treatedHistory.getAll(false)) {
            histOut << p.id << "|" << p.name << "|" << p.age << "|"
                    << p.condition << "|" << static_cast<int>(p.priority) << "|"
                    << p.arrivalOrder << "|" << p.arrivalTime << "|"
                    << p.arrivalEpoch << "|" << (p.slaEscalated ? 1 : 0) << "\n";
        }
    }

    std::ofstream docOut(doctorsFilePath);
    if (docOut.is_open()) {
        for (const auto& d : doctorRoster.getAll()) {
            docOut << d.id << "|" << d.name << "|" << d.specialty << "|"
                   << d.treatedCount << "\n";
        }
    }
}

void HospitalSystem::loadFromFiles() {
    auto parseRecord = [&](const std::string& line, Patient& p) -> bool {
        std::stringstream ss(line);
        std::string tok;
        try {
            if (!std::getline(ss, tok, '|')) return false;
            p.id = std::stoi(tok);
            if (!std::getline(ss, p.name, '|')) return false;
            if (!std::getline(ss, tok, '|')) return false;
            p.age = std::stoi(tok);
            if (!std::getline(ss, p.condition, '|')) return false;
            if (!std::getline(ss, tok, '|')) return false;
            p.priority = intToLevel(std::stoi(tok));
            if (!std::getline(ss, tok, '|')) return false;
            p.arrivalOrder = std::stoi(tok);
            if (!std::getline(ss, p.arrivalTime, '|') || p.arrivalTime.empty()) {
                p.arrivalTime = "--:--";
            }
            if (std::getline(ss, tok, '|') && !tok.empty()) {
                p.arrivalEpoch = std::stoll(tok);
            } else {
                p.arrivalEpoch = static_cast<long long>(std::time(nullptr));
            }
            if (std::getline(ss, tok, '|') && !tok.empty()) {
                p.slaEscalated = (std::stoi(tok) != 0);
            } else {
                p.slaEscalated = false;
            }
            if (p.arrivalOrder >= nextArrivalOrder) {
                nextArrivalOrder = p.arrivalOrder + 1;
            }
            return true;
        } catch (...) {
            return false;
        }
    };

    std::ifstream activeIn(activeFilePath);
    std::string line;
    while (activeIn.is_open() && std::getline(activeIn, line)) {
        if (line.empty()) continue;
        Patient p;
        if (parseRecord(line, p)) {
            emergencyQueue.enqueue(p);
            patientIndex.insert(p);
        }
    }

    std::ifstream histIn(historyFilePath);
    while (histIn.is_open() && std::getline(histIn, line)) {
        if (line.empty()) continue;
        Patient p;
        if (parseRecord(line, p)) {
            treatedHistory.append(p);
            patientIndex.insert(p);
        }
    }

    std::ifstream docIn(doctorsFilePath);
    while (docIn.is_open() && std::getline(docIn, line)) {
        if (line.empty()) continue;
        std::stringstream ss(line);
        std::string tok;
        Doctor d;
        try {
            if (!std::getline(ss, tok, '|')) continue;
            d.id = std::stoi(tok);
            if (!std::getline(ss, d.name, '|')) continue;
            if (!std::getline(ss, d.specialty, '|')) continue;
            if (std::getline(ss, tok, '|') && !tok.empty()) {
                // Backward-compatible: handles both "id|name|spec|count" and legacy "id|name|spec|shift|count"
                std::string nextTok;
                if (std::getline(ss, nextTok, '|') && !nextTok.empty()) {
                    d.treatedCount = std::stoi(nextTok);
                } else {
                    try { d.treatedCount = std::stoi(tok); } catch (...) { d.treatedCount = 0; }
                }
            }
            doctorRoster.addDoctor(d);
        } catch (...) {
            continue;
        }
    }
}
