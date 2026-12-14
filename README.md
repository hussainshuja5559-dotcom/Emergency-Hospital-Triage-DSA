# Emergency Hospital Triage & Patient Management System

**Course:** Data Structures and Algorithms (DS-02)  
**Language:** C++ (C++17)  
**Project Type:** Console-based semester project

## Project Overview

This program manages emergency patients, routine OPD visitors, admitted ward records, and undoable medical-note updates. It demonstrates four data structures implemented manually in C++.

## Data Structures

| Module | Data Structure | Main Operations |
|---|---|---|
| Emergency triage | Binary Max-Heap (Priority Queue) | Insert, extract maximum |
| OPD waiting line | Linked Queue (FIFO) | Enqueue, dequeue |
| Admitted ward records | Doubly Linked List | Insert, forward/backward traversal, search, delete |
| Note history | Linked Stack (LIFO) | Push, pop (Undo) |

## Features

1. Register emergency patients with severity from 1 to 10.
2. Register OPD patients in arrival order.
3. Call the next patient, prioritizing emergency cases over OPD.
4. Display both waiting lists.
5. Admit the most recently called patient to an available bed.
6. Browse admitted patients in forward and backward directions.
7. Update an admitted patient's medical note.
8. Undo the most recent note update.
9. Discharge a patient and free the bed.
10. Validate numeric input and prevent assigning an occupied bed.

## Requirements

- A C++ compiler that supports C++17 (for example, GCC or MinGW).
- Windows, Linux, or macOS terminal.

## How to Compile and Run

### Windows (MinGW)

```bash
g++ -std=c++17 -Wall -Wextra -pedantic main.cpp -o hospital.exe
hospital.exe
```

### Linux / macOS

```bash
g++ -std=c++17 -Wall -Wextra -pedantic main.cpp -o hospital
./hospital
```

## Suggested Demonstration

1. Register two emergency patients with different severity scores, such as 4 and 9.
2. Register two OPD patients.
3. Call the next patient and observe that the severity-9 emergency patient is selected first.
4. Call again to observe the next emergency patient being selected before OPD.
5. Admit a served patient to a free bed.
6. Add a medical note, update it again, and use Undo.
7. Display ward records in both directions.
8. Discharge a patient and verify that the bed becomes available.

## Complexity Notes

- Max-Heap insertion and extract-maximum: **O(log n)**.
- Queue enqueue and dequeue: **O(1)**.
- Doubly linked list insertion at tail: **O(1)**; searching for a patient or bed: **O(n)**; deletion after locating a node: **O(1)** pointer updates.
- Stack push and pop: **O(1)**.

## Important Notes

- Patient IDs are generated automatically when patients are registered.
- The program is an educational console demonstration, not a real hospital clinical system.
- The Undo feature restores the previous medical note for the most recently updated patient record.
