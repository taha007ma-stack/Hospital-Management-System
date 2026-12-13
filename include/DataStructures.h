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

#endif
