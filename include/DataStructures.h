#ifndef DATA_STRUCTURES_H
#define DATA_STRUCTURES_H

#include "Patient.h"
#include <algorithm>
#include <cctype>
#include <iostream>
#include <string>
#include <vector>

inline std::string toLowerText(std::string text) {
    for (char& ch : text) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    return text;
}

// Singly linked list node shared by queue and stack structures
struct ListNode {
    Patient data;
    ListNode* next;
    ListNode(const Patient& p) : data(p), next(nullptr) {}
};

// Priority queue backed by a sorted singly linked list (lower enum value = higher urgency)
class EmergencyPriorityQueue {
private:
    ListNode* head;
    int count;

public:
    EmergencyPriorityQueue() : head(nullptr), count(0) {}
    EmergencyPriorityQueue(const EmergencyPriorityQueue&) = delete;
    EmergencyPriorityQueue& operator=(const EmergencyPriorityQueue&) = delete;
    ~EmergencyPriorityQueue() { clear(); }

    bool isEmpty() const { return head == nullptr; }
    int size() const { return count; }

    void enqueue(const Patient& p) {
        ListNode* node = new ListNode(p);
        int pRank = static_cast<int>(p.priority);

        if (!head || pRank < static_cast<int>(head->data.priority)) {
            node->next = head;
            head = node;
        } else {
            ListNode* curr = head;
            while (curr->next && static_cast<int>(curr->next->data.priority) <= pRank) {
                curr = curr->next;
            }
            node->next = curr->next;
            curr->next = node;
        }
        count++;
    }

    bool dequeue(Patient& out) {
        if (!head) return false;
        ListNode* temp = head;
        out = temp->data;
        head = head->next;
        delete temp;
        count--;
        return true;
    }

    bool removeById(int id, Patient& removed) {
        if (!head) return false;
        if (head->data.id == id) {
            return dequeue(removed);
        }

        ListNode* curr = head;
        while (curr->next && curr->next->data.id != id) {
            curr = curr->next;
        }
        if (!curr->next) return false;

        ListNode* target = curr->next;
        removed = target->data;
        curr->next = target->next;
        delete target;
        count--;
        return true;
    }

    bool findById(int id, Patient& found, int& pos) const {
        ListNode* curr = head;
        int idx = 1;
        while (curr) {
            if (curr->data.id == id) {
                found = curr->data;
                pos = idx;
                return true;
            }
            curr = curr->next;
            idx++;
        }
        return false;
    }

    std::vector<Patient> getAll() const {
        std::vector<Patient> list;
        ListNode* curr = head;
        while (curr) {
            list.push_back(curr->data);
            curr = curr->next;
        }
        return list;
    }

    void display() const {
        if (!head) {
            std::cout << "  No patients waiting in the emergency queue.\n";
            return;
        }
        std::cout << std::left << std::setw(6) << "Pos" << std::setw(8) << "ID"
                  << std::setw(20) << "Name" << std::setw(6) << "Age"
                  << std::setw(22) << "Condition" << std::setw(11) << "Priority"
                  << std::setw(10) << "Time" << "\n";
        std::cout << std::string(83, '-') << "\n";

        ListNode* curr = head;
        int pos = 1;
        while (curr) {
            curr->data.printRow(pos++);
            curr = curr->next;
        }
    }

    // Dynamic SLA Aging: promotes patients who exceed their tier's max wait time
    std::vector<Patient> applySlaEscalation(long long nowEpoch) {
        std::vector<Patient> escalated;
        if (!head) return escalated;

        std::vector<Patient> all = getAll();
        bool changed = false;
        for (auto& p : all) {
            if (p.priority == EmergencyLevel::CRITICAL || p.arrivalEpoch <= 0) continue;
            long long waited = nowEpoch - p.arrivalEpoch;
            int threshold = slaThresholdSeconds(p.priority);
            if (waited >= threshold) {
                int rank = static_cast<int>(p.priority);
                if (rank > 1) {
                    p.priority = intToLevel(rank - 1);
                    p.slaEscalated = true;
                    escalated.push_back(p);
                    changed = true;
                }
            }
        }
        if (changed) {
            clear();
            for (const auto& p : all) {
                enqueue(p);
            }
        }
        return escalated;
    }

    void clear() {
        while (head) {
            ListNode* temp = head;
            head = head->next;
            delete temp;
        }
        count = 0;
    }
};

// Standard FIFO queue for routine check-in before triage
class RegistrationQueue {
private:
    ListNode* front;
    ListNode* rear;
    int count;

public:
    RegistrationQueue() : front(nullptr), rear(nullptr), count(0) {}
    RegistrationQueue(const RegistrationQueue&) = delete;
    RegistrationQueue& operator=(const RegistrationQueue&) = delete;
    ~RegistrationQueue() { clear(); }

    bool isEmpty() const { return front == nullptr; }
    int size() const { return count; }

    void enqueue(const Patient& p) {
        ListNode* node = new ListNode(p);
        if (!rear) {
            front = rear = node;
        } else {
            rear->next = node;
            rear = node;
        }
        count++;
    }

    bool dequeue(Patient& out) {
        if (!front) return false;
        ListNode* temp = front;
        out = temp->data;
        front = front->next;
        if (!front) rear = nullptr;
        delete temp;
        count--;
        return true;
    }

    bool findById(int id, Patient& found, int& pos) const {
        ListNode* curr = front;
        int idx = 1;
        while (curr) {
            if (curr->data.id == id) {
                found = curr->data;
                pos = idx;
                return true;
            }
            curr = curr->next;
            idx++;
        }
        return false;
    }

    std::vector<Patient> getAll() const {
        std::vector<Patient> list;
        ListNode* curr = front;
        while (curr) {
            list.push_back(curr->data);
            curr = curr->next;
        }
        return list;
    }

    void display() const {
        if (!front) {
            std::cout << "  Registration desk queue is empty.\n";
            return;
        }
        std::cout << std::left << std::setw(6) << "Pos" << std::setw(8) << "ID"
                  << std::setw(20) << "Name" << std::setw(6) << "Age"
                  << std::setw(22) << "Condition" << std::setw(11) << "Priority"
                  << std::setw(10) << "Time" << "\n";
        std::cout << std::string(83, '-') << "\n";

        ListNode* curr = front;
        int pos = 1;
        while (curr) {
            curr->data.printRow(pos++);
            curr = curr->next;
        }
    }

    void clear() {
        while (front) {
            ListNode* temp = front;
            front = front->next;
            delete temp;
        }
        rear = nullptr;
        count = 0;
    }
};

// Doubly linked list for treated patient records (supports forward/reverse viewing & sorting)
struct HistoryNode {
    Patient data;
    HistoryNode* prev;
    HistoryNode* next;
    HistoryNode(const Patient& p) : data(p), prev(nullptr), next(nullptr) {}
};

class PatientHistoryList {
private:
    HistoryNode* head;
    HistoryNode* tail;
    int count;

public:
    PatientHistoryList() : head(nullptr), tail(nullptr), count(0) {}
    PatientHistoryList(const PatientHistoryList&) = delete;
    PatientHistoryList& operator=(const PatientHistoryList&) = delete;
    ~PatientHistoryList() { clear(); }

    bool isEmpty() const { return head == nullptr; }
    int size() const { return count; }

    void append(const Patient& p) {
        HistoryNode* node = new HistoryNode(p);
        if (!tail) {
            head = tail = node;
        } else {
            tail->next = node;
            node->prev = tail;
            tail = node;
        }
        count++;
    }

    bool findById(int id, Patient& found) const {
        HistoryNode* curr = head;
        while (curr) {
            if (curr->data.id == id) {
                found = curr->data;
                return true;
            }
            curr = curr->next;
        }
        return false;
    }

    void sortByPriority() {
        if (!head || !head->next) return;
        bool swapped = true;
        while (swapped) {
            swapped = false;
            HistoryNode* curr = head;
            while (curr->next) {
                int p1 = static_cast<int>(curr->data.priority);
                int p2 = static_cast<int>(curr->next->data.priority);
                if (p1 > p2 || (p1 == p2 && curr->data.arrivalOrder > curr->next->data.arrivalOrder)) {
                    std::swap(curr->data, curr->next->data);
                    swapped = true;
                }
                curr = curr->next;
            }
        }
    }

    void sortByArrival() {
        if (!head || !head->next) return;
        bool swapped = true;
        while (swapped) {
            swapped = false;
            HistoryNode* curr = head;
            while (curr->next) {
                if (curr->data.arrivalOrder > curr->next->data.arrivalOrder) {
                    std::swap(curr->data, curr->next->data);
                    swapped = true;
                }
                curr = curr->next;
            }
        }
    }

    std::vector<Patient> getAll(bool reverse = false) const {
        std::vector<Patient> list;
        if (!reverse) {
            for (HistoryNode* curr = head; curr; curr = curr->next) {
                list.push_back(curr->data);
            }
        } else {
            for (HistoryNode* curr = tail; curr; curr = curr->prev) {
                list.push_back(curr->data);
            }
        }
        return list;
    }

    void display(bool reverse = false) const {
        if (!head) {
            std::cout << "  No treated patient records yet.\n";
            return;
        }
        std::cout << std::left << std::setw(8) << "ID"
                  << std::setw(20) << "Name" << std::setw(6) << "Age"
                  << std::setw(22) << "Condition" << std::setw(11) << "Priority"
                  << std::setw(10) << "Time" << "\n";
        std::cout << std::string(77, '-') << "\n";

        auto rows = getAll(reverse);
        for (const auto& p : rows) {
            p.printRow();
        }
    }

    void clear() {
        while (head) {
            HistoryNode* temp = head;
            head = head->next;
            delete temp;
        }
        tail = nullptr;
        count = 0;
    }
};

// Linked-list stack to keep recently cancelled visits for quick restore
class CancelledStack {
private:
    ListNode* top;
    int count;

public:
    CancelledStack() : top(nullptr), count(0) {}
    CancelledStack(const CancelledStack&) = delete;
    CancelledStack& operator=(const CancelledStack&) = delete;
    ~CancelledStack() { clear(); }

    bool isEmpty() const { return top == nullptr; }
    int size() const { return count; }

    void push(const Patient& p) {
        ListNode* node = new ListNode(p);
        node->next = top;
        top = node;
        count++;
    }

    bool pop(Patient& out) {
        if (!top) return false;
        ListNode* temp = top;
        out = temp->data;
        top = top->next;
        delete temp;
        count--;
        return true;
    }

    std::vector<Patient> getAll() const {
        std::vector<Patient> list;
        for (ListNode* curr = top; curr; curr = curr->next) {
            list.push_back(curr->data);
        }
        return list;
    }

    void display() const {
        if (!top) {
            std::cout << "  No recently cancelled patients.\n";
            return;
        }
        std::cout << std::left << std::setw(8) << "ID"
                  << std::setw(20) << "Name" << std::setw(6) << "Age"
                  << std::setw(22) << "Condition" << std::setw(11) << "Priority"
                  << std::setw(10) << "Time" << "\n";
        std::cout << std::string(77, '-') << "\n";

        for (ListNode* curr = top; curr; curr = curr->next) {
            curr->data.printRow();
        }
    }

    void clear() {
        while (top) {
            ListNode* temp = top;
            top = top->next;
            delete temp;
        }
        count = 0;
    }
};

struct Doctor {
    int id;
    std::string name;
    std::string specialty;
    int treatedCount;

    Doctor() : id(0), treatedCount(0) {}
    Doctor(int id, const std::string& name, const std::string& specialty, int treatedCount = 0)
        : id(id), name(name), specialty(specialty), treatedCount(treatedCount) {}
};

struct DoctorNode {
    Doctor data;
    DoctorNode* next;
    DoctorNode(const Doctor& d) : data(d), next(nullptr) {}
};

// Circular linked list for round-robin on-duty doctor shift rotation (tail->next == head)
class DoctorRotationList {
private:
    DoctorNode* tail;
    DoctorNode* current;
    int count;

public:
    DoctorRotationList() : tail(nullptr), current(nullptr), count(0) {}
    DoctorRotationList(const DoctorRotationList&) = delete;
    DoctorRotationList& operator=(const DoctorRotationList&) = delete;
    ~DoctorRotationList() { clear(); }

    bool isEmpty() const { return tail == nullptr; }
    int size() const { return count; }

    bool idExists(int id) const {
        if (!tail) return false;
        DoctorNode* curr = tail->next;
        do {
            if (curr->data.id == id) return true;
            curr = curr->next;
        } while (curr != tail->next);
        return false;
    }

    void addDoctor(const Doctor& d) {
        DoctorNode* node = new DoctorNode(d);
        if (!tail) {
            node->next = node;
            tail = node;
            current = node;
        } else {
            node->next = tail->next;
            tail->next = node;
            tail = node;
        }
        count++;
    }

    bool removeById(int id, Doctor& removed) {
        if (!tail) return false;

        DoctorNode* prev = tail;
        DoctorNode* curr = tail->next;

        do {
            if (curr->data.id == id) {
                removed = curr->data;
                if (curr == tail && curr->next == tail) {
                    delete curr;
                    tail = nullptr;
                    current = nullptr;
                } else {
                    prev->next = curr->next;
                    if (curr == tail) tail = prev;
                    if (curr == current) current = curr->next;
                    delete curr;
                }
                count--;
                return true;
            }
            prev = curr;
            curr = curr->next;
        } while (curr != tail->next);

        return false;
    }

    bool rotateNext(Doctor& nextDoc) {
        if (!current) return false;
        current = current->next;
        nextDoc = current->data;
        return true;
    }

    bool getCurrent(Doctor& out) const {
        if (!current) return false;
        out = current->data;
        return true;
    }

    bool recordTreatmentAndRotate(Doctor& assigned) {
        if (!current) return false;
        current->data.treatedCount++;
        assigned = current->data;
        current = current->next;
        return true;
    }

    bool peekMatchedDoctor(const std::string& targetSpecialty, Doctor& out, bool& specialtyMatched) const {
        specialtyMatched = false;
        if (!current) return false;
        DoctorNode* match = findBestDoctorNode(targetSpecialty, specialtyMatched);
        out = match->data;
        return true;
    }

    bool recordMatchedTreatmentAndRotate(const std::string& targetSpecialty,
                                         Doctor& assigned, bool& specialtyMatched) {
        specialtyMatched = false;
        if (!current) return false;
        DoctorNode* match = findBestDoctorNode(targetSpecialty, specialtyMatched);
        match->data.treatedCount++;
        assigned = match->data;
        if (match == current) {
            current = current->next;
        }
        return true;
    }

private:
    static bool specialtyMatches(const std::string& docSpec, const std::string& targetSpec) {
        std::string s = toLowerText(docSpec);
        std::string t = toLowerText(targetSpec);
        if (s.find(t) != std::string::npos || t.find(s) != std::string::npos) return true;
        static const char* stems[] = {"cardi", "neuro", "ortho", "pulmo", "pediat", "trauma", "surger"};
        for (const char* stem : stems) {
            if (s.find(stem) != std::string::npos && t.find(stem) != std::string::npos) {
                return true;
            }
        }
        return false;
    }

    DoctorNode* findBestDoctorNode(const std::string& targetSpecialty, bool& specialtyMatched) const {
        specialtyMatched = false;
        if (!current) return nullptr;

        // Pick the matching specialist with the lowest treatedCount (tie-broken by rotation order)
        DoctorNode* bestSpec = nullptr;
        DoctorNode* node = current;
        do {
            if (specialtyMatches(node->data.specialty, targetSpecialty)) {
                if (!bestSpec || node->data.treatedCount < bestSpec->data.treatedCount) {
                    bestSpec = node;
                }
            }
            node = node->next;
        } while (node != current);

        if (bestSpec) {
            specialtyMatched = true;
            return bestSpec;
        }

        // Fallback to Emergency Medicine generalist if available
        if (toLowerText(targetSpecialty) != "emergency medicine") {
            node = current;
            do {
                if (toLowerText(node->data.specialty).find("emergency") != std::string::npos) {
                    return node;
                }
                node = node->next;
            } while (node != current);
        }
        return current;
    }

public:

    std::vector<Doctor> getAll() const {
        std::vector<Doctor> list;
        if (!tail) return list;
        DoctorNode* start = current ? current : tail->next;
        DoctorNode* curr = start;
        do {
            list.push_back(curr->data);
            curr = curr->next;
        } while (curr != start);
        return list;
    }

    void display() const {
        if (!tail) {
            std::cout << "  No doctors currently on duty.\n";
            return;
        }
        std::cout << std::left << std::setw(8) << "ID" << std::setw(22) << "Doctor Name"
                  << std::setw(22) << "Specialty" << std::setw(10) << "Treated" << "Status\n";
        std::cout << std::string(72, '-') << "\n";

        auto docs = getAll();
        for (size_t i = 0; i < docs.size(); ++i) {
            std::cout << std::left << std::setw(8) << docs[i].id
                      << std::setw(22) << docs[i].name
                      << std::setw(22) << docs[i].specialty
                      << std::setw(10) << docs[i].treatedCount
                      << (i == 0 ? "[ON DUTY NOW]" : "Up Next") << "\n";
        }
    }

    void clear() {
        if (!tail) return;
        DoctorNode* head = tail->next;
        tail->next = nullptr;
        while (head) {
            DoctorNode* temp = head;
            head = head->next;
            delete temp;
        }
        tail = nullptr;
        current = nullptr;
        count = 0;
    }
};

// Binary Search Tree (BST) indexed by Patient ID for O(log n) lookup & traversals
struct BSTNode {
    Patient data;
    BSTNode* left;
    BSTNode* right;
    BSTNode(const Patient& p) : data(p), left(nullptr), right(nullptr) {}
};

class PatientBST {
private:
    BSTNode* root;
    int count;

    BSTNode* insertNode(BSTNode* node, const Patient& p, bool& inserted) {
        if (!node) {
            inserted = true;
            return new BSTNode(p);
        }
        if (p.id < node->data.id) {
            node->left = insertNode(node->left, p, inserted);
        } else if (p.id > node->data.id) {
            node->right = insertNode(node->right, p, inserted);
        } else {
            node->data = p; // Update existing record
        }
        return node;
    }

    BSTNode* minNode(BSTNode* node) const {
        while (node && node->left) node = node->left;
        return node;
    }

    BSTNode* removeNode(BSTNode* node, int id, bool& removed) {
        if (!node) return nullptr;
        if (id < node->data.id) {
            node->left = removeNode(node->left, id, removed);
        } else if (id > node->data.id) {
            node->right = removeNode(node->right, id, removed);
        } else {
            removed = true;
            if (!node->left && !node->right) {
                delete node;
                return nullptr;
            }
            if (!node->left) {
                BSTNode* r = node->right;
                delete node;
                return r;
            }
            if (!node->right) {
                BSTNode* l = node->left;
                delete node;
                return l;
            }
            BSTNode* succ = minNode(node->right);
            node->data = succ->data;
            bool dummy = false;
            node->right = removeNode(node->right, succ->data.id, dummy);
        }
        return node;
    }

    void inorderWalk(BSTNode* node, std::vector<Patient>& out) const {
        if (!node) return;
        inorderWalk(node->left, out);
        out.push_back(node->data);
        inorderWalk(node->right, out);
    }

    void preorderWalk(BSTNode* node, std::vector<Patient>& out) const {
        if (!node) return;
        out.push_back(node->data);
        preorderWalk(node->left, out);
        preorderWalk(node->right, out);
    }

    void postorderWalk(BSTNode* node, std::vector<Patient>& out) const {
        if (!node) return;
        postorderWalk(node->left, out);
        postorderWalk(node->right, out);
        out.push_back(node->data);
    }

    int treeHeight(BSTNode* node) const {
        if (!node) return 0;
        int lh = treeHeight(node->left);
        int rh = treeHeight(node->right);
        return 1 + (lh > rh ? lh : rh);
    }

    void destroyPostorder(BSTNode* node) {
        if (!node) return;
        destroyPostorder(node->left);
        destroyPostorder(node->right);
        delete node;
    }

public:
    PatientBST() : root(nullptr), count(0) {}
    PatientBST(const PatientBST&) = delete;
    PatientBST& operator=(const PatientBST&) = delete;
    ~PatientBST() { clear(); }

    int size() const { return count; }
    int height() const { return treeHeight(root); }

    void insert(const Patient& p) {
        bool inserted = false;
        root = insertNode(root, p, inserted);
        if (inserted) count++;
    }

    bool search(int id, Patient& found) const {
        BSTNode* curr = root;
        while (curr) {
            if (id < curr->data.id) curr = curr->left;
            else if (id > curr->data.id) curr = curr->right;
            else {
                found = curr->data;
                return true;
            }
        }
        return false;
    }

    bool contains(int id) const {
        Patient dummy;
        return search(id, dummy);
    }

    bool remove(int id) {
        bool removed = false;
        root = removeNode(root, id, removed);
        if (removed) count--;
        return removed;
    }

    std::vector<Patient> inorder() const {
        std::vector<Patient> out;
        inorderWalk(root, out);
        return out;
    }

    std::vector<Patient> preorder() const {
        std::vector<Patient> out;
        preorderWalk(root, out);
        return out;
    }

    std::vector<Patient> postorder() const {
        std::vector<Patient> out;
        postorderWalk(root, out);
        return out;
    }

    void clear() {
        destroyPostorder(root);
        root = nullptr;
        count = 0;
    }
};

#endif
