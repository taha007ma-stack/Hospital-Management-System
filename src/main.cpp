#include "../include/HospitalSystem.h"
#include <iostream>
#include <limits>
#include <string>

static void flushCin() {
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

static int askInt(const std::string& label) {
    int num;
    while (true) {
        std::cout << label;
        if (std::cin >> num) {
            flushCin();
            return num;
        }
        std::cout << "  Please enter a valid number.\n";
        flushCin();
    }
}

static std::string askText(const std::string& label) {
    std::string line;
    std::cout << label;
    std::getline(std::cin, line);
    return line;
}

static EmergencyLevel askPriority() {
    std::cout << "  Priority (1=Critical, 2=High, 3=Medium, 4=Low): ";
    int lvl = askInt("");
    while (lvl < 1 || lvl > 4) {
        lvl = askInt("  Enter a number between 1 and 4: ");
    }
    return intToLevel(lvl);
}

static void showMenu() {
    std::cout << "\n--- Smart Hospital Emergency Queue System ---\n"
              << " 1. Admit Emergency Patient\n"
              << " 2. Add to Registration Desk\n"
              << " 3. Move Next Registration to Emergency Queue\n"
              << " 4. Call & Treat Next Patient\n"
              << " 5. Update / Re-Triage Waiting Patient\n"
              << " 6. View Emergency Queue\n"
              << " 7. View Registration Desk\n"
              << " 8. Search Patient by ID\n"
              << " 9. Search Patient by Name\n"
              << "10. Cancel Waiting Patient\n"
              << "11. Restore Last Cancelled Patient\n"
              << "12. View Cancelled Patients\n"
              << "13. View Treated History (Oldest First)\n"
              << "14. View Treated History (Latest First)\n"
              << "15. Sort Treated History by Severity\n"
              << "16. Sort Treated History by Arrival\n"
              << "17. System Summary & Save\n"
              << " 0. Save & Exit\n";
}

int main() {
    HospitalSystem hospital("data/active_patients.txt", "data/treated_history.txt");

    while (true) {
        showMenu();
        int choice = askInt("Select option: ");

        if (choice == 0) {
            hospital.saveToFiles();
            std::cout << "Records saved. Goodbye!\n";
            break;
        }

        switch (choice) {
            case 1: {
                int id = askInt("  Patient ID: ");
                std::string name = askText("  Full Name: ");
                int age = askInt("  Age: ");
                std::string cond = askText("  Medical Condition: ");
                EmergencyLevel lvl = askPriority();
                std::cout << "  " << hospital.admitEmergency(id, name, age, cond, lvl).message << "\n";
                break;
            }
            case 2: {
                int id = askInt("  Patient ID: ");
                std::string name = askText("  Full Name: ");
                int age = askInt("  Age: ");
                std::string cond = askText("  Medical Condition: ");
                EmergencyLevel lvl = askPriority();
                std::cout << "  " << hospital.addToRegistration(id, name, age, cond, lvl).message << "\n";
                break;
            }
            case 3:
                std::cout << "  " << hospital.processNextRegistration().message << "\n";
                break;
            case 4:
                std::cout << "  " << hospital.treatNextPatient().message << "\n";
                break;
            case 5: {
                int id = askInt("  Waiting Patient ID to update: ");
                std::string cond = askText("  Updated Condition (leave blank to keep): ");
                EmergencyLevel lvl = askPriority();
                std::cout << "  " << hospital.updateWaitingPatient(id, cond, lvl).message << "\n";
                break;
            }
            case 6:
                hospital.showEmergencyQueue();
                break;
            case 7:
                hospital.showRegistrationQueue();
                break;
            case 8:
                hospital.searchByIdConsole(askInt("  Enter Patient ID: "));
                break;
            case 9:
                hospital.searchByNameConsole(askText("  Enter Name: "));
                break;
            case 10:
                std::cout << "  " << hospital.cancelPatient(askInt("  Patient ID to cancel: ")).message << "\n";
                break;
            case 11:
                std::cout << "  " << hospital.restoreLastCancelled().message << "\n";
                break;
            case 12:
                hospital.showCancelled();
                break;
            case 13:
                hospital.showTreatedHistory(false);
                break;
            case 14:
                hospital.showTreatedHistory(true);
                break;
            case 15:
                std::cout << "  " << hospital.sortHistory("priority").message << "\n";
                hospital.showTreatedHistory(false);
                break;
            case 16:
                std::cout << "  " << hospital.sortHistory("arrival").message << "\n";
                hospital.showTreatedHistory(false);
                break;
            case 17:
                hospital.showSummary();
                hospital.saveToFiles();
                std::cout << "  Records saved.\n";
                break;
            default:
                std::cout << "  Invalid option.\n";
        }
    }
    return 0;
}
