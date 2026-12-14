# Smart Hospital Emergency Queue System

A C++ Data Structures and Algorithms (DSA) project to manage hospital emergency department patients based on medical urgency, featuring both a **Modern Web Dashboard UI** (served by a pure C++ HTTP server with zero external dependencies) and a **Console Menu Interface**.

## Group Members
- **Shazeena Zahid** (251201009) — [@shazeenazahID](https://github.com/shazeenazahID)
- **M. Taha** (251201021) — [@taha007ma-stack](https://github.com/taha007ma-stack)
- **Ayesha Tayyab** (251201050) — [@aaishatyb](https://github.com/aaishatyb)

## Features
- **Emergency Triage Queue:** Automatically prioritizes `Critical`, `High`, `Medium`, and `Low` patients while preserving arrival order within each level.
- **Routine Registration Desk:** Check-in desk for non-urgent intake before moving patients into the emergency queue.
- **Re-Triage (Priority Update):** Update a waiting patient's condition or escalate their emergency level anytime.
- **Treatment History & Sorting:** Archive treated patients, sort by severity or arrival order, and view oldest-first or latest-first.
- **Cancel & Restore:** Cancel waiting visits and restore recently cancelled patients back into the queue.
- **Web Dashboard Extras:** Live clock, arrival timestamps, severity filter & breakdown bar, quick condition presets, Dark/Light theme, and CSV report export.
- **Persistent Storage:** Automatically saves and loads active queue and treated records from `data/`.

## Folder Structure
```text
Hospital-Management-System/
├── include/      # Header files (.h): Patient, DataStructures, HospitalSystem
├── src/          # Source files (.cpp): HospitalSystem, main (CLI), server (Web)
├── web/          # Multi-page Web UI (index, queue, admit, registration, history, cancelled, doctors)
│   ├── css/      # Clinical UI stylesheet (style.css)
│   └── js/       # Modular API & UI scripts (api.js, app.js)
├── data/         # Saved patient records and treatment history
├── docs/         # Project proposal document
├── Makefile      # Build & run targets
└── README.md     # Project documentation
```

## DSA Concepts Implemented (From Scratch in C++)
- **Singly Linked List (Priority Queue):** `EmergencyPriorityQueue` — Emergency patient triage (`Critical`, `High`, `Medium`, `Low`)
- **Doubly Linked List:** `PatientHistoryList` — Treated patient records with forward/reverse traversal and Bubble Sort
- **Circular Linked List:** `DoctorRotationList` — Round-robin on-duty doctor shift rotation (`tail->next == head`)
- **Queue (FIFO Singly Linked List):** `RegistrationQueue` — Routine check-in desk
- **Stack (LIFO Singly Linked List):** `CancelledStack` — Recently cancelled visits with instant restore
- **Searching, Sorting, File Handling & OOP**

## How to Build & Run

### 1. Web Dashboard UI (Recommended)
```bash
make web
```
Then open **http://localhost:8080** in your browser.

### 2. Console Menu Interface
```bash
make run
```

## Note
Developed as an educational prototype for the Data Structures and Algorithms (DSA) course.
