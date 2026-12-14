#include <iostream>
#include <vector>
#include <string>
#include <limits>
#include <iomanip>

using namespace std;

// --------------------------- Patient Record ---------------------------

struct Patient {
    int id;
    string name;
    int age;
    string diagnosis;
    int severity;       // Used for emergency patients (1 = minor, 10 = critical)
    int bedNumber;      // Used for admitted ward patients
    string medicalNote;
};

// ---------------------- Priority Queue: Max Heap ----------------------

class EmergencyHeap {
private:
    vector<Patient> heap;

    void heapifyUp(int index) {
        while (index > 0) {
            int parent = (index - 1) / 2;

            if (heap[parent].severity >= heap[index].severity)
                break;

            swap(heap[parent], heap[index]);
            index = parent;
        }
    }

    void heapifyDown(int index) {
        int size = static_cast<int>(heap.size());

        while (true) {
            int largest = index;
            int left = 2 * index + 1;
            int right = 2 * index + 2;

            if (left < size && heap[left].severity > heap[largest].severity)
                largest = left;

            if (right < size && heap[right].severity > heap[largest].severity)
                largest = right;

            if (largest == index)
                break;

            swap(heap[index], heap[largest]);
            index = largest;
        }
    }

public:
    bool empty() const {
        return heap.empty();
    }

    void insert(const Patient& patient) {
        heap.push_back(patient);
        heapifyUp(static_cast<int>(heap.size()) - 1);
    }

    Patient extractMax() {
        Patient highestPriority = heap.front();

        if (heap.size() == 1) {
            heap.pop_back();
            return highestPriority;
        }

        heap[0] = heap.back();
        heap.pop_back();
        heapifyDown(0);

        return highestPriority;
    }

    void display() const {
        if (heap.empty()) {
            cout << "\nNo emergency patients are waiting.\n";
            return;
        }

        cout << "\n--- Emergency Waiting List (Highest Severity First) ---\n";
        cout << left << setw(8) << "ID" << setw(22) << "Name"
             << setw(8) << "Age" << setw(12) << "Severity" << "Diagnosis\n";

        for (const Patient& p : heap) {
            cout << left << setw(8) << p.id << setw(22) << p.name
                 << setw(8) << p.age << setw(12) << p.severity
                 << p.diagnosis << '\n';
        }
        cout << "(The heap is internally arranged by priority; this display shows its storage order.)\n";
    }
};

// --------------------------- Queue: OPD FIFO ---------------------------

class OPDQueue {
private:
    struct Node {
        Patient data;
        Node* next;

        Node(const Patient& patient) : data(patient), next(nullptr) {}
    };

    Node* frontNode;
    Node* rearNode;

public:
    OPDQueue() : frontNode(nullptr), rearNode(nullptr) {}

    ~OPDQueue() {
        while (frontNode != nullptr) {
            Node* temp = frontNode;
            frontNode = frontNode->next;
            delete temp;
        }
    }

    bool empty() const {
        return frontNode == nullptr;
    }

    void enqueue(const Patient& patient) {
        Node* newNode = new Node(patient);

        if (empty()) {
            frontNode = rearNode = newNode;
        } else {
            rearNode->next = newNode;
            rearNode = newNode;
        }
    }

    Patient dequeue() {
        Patient served = frontNode->data;
        Node* temp = frontNode;
        frontNode = frontNode->next;

        if (frontNode == nullptr)
            rearNode = nullptr;

        delete temp;
        return served;
    }

    void display() const {
        if (empty()) {
            cout << "\nNo OPD patients are waiting.\n";
            return;
        }

        cout << "\n--- OPD Waiting List (First Come, First Served) ---\n";
        cout << left << setw(8) << "ID" << setw(22) << "Name"
             << setw(8) << "Age" << "Diagnosis\n";

        Node* current = frontNode;
        while (current != nullptr) {
            const Patient& p = current->data;
            cout << left << setw(8) << p.id << setw(22) << p.name
                 << setw(8) << p.age << p.diagnosis << '\n';
            current = current->next;
        }
    }
};

// -------------------- Doubly Linked List: Ward Records --------------------

class WardList {
private:
    struct Node {
        Patient data;
        Node* previous;
        Node* next;

        Node(const Patient& patient)
            : data(patient), previous(nullptr), next(nullptr) {}
    };

    Node* head;
    Node* tail;

public:
    WardList() : head(nullptr), tail(nullptr) {}

    ~WardList() {
        Node* current = head;
        while (current != nullptr) {
            Node* nextNode = current->next;
            delete current;
            current = nextNode;
        }
    }

    bool empty() const {
        return head == nullptr;
    }

    bool bedIsOccupied(int bedNumber) const {
        Node* current = head;
        while (current != nullptr) {
            if (current->data.bedNumber == bedNumber)
                return true;
            current = current->next;
        }
        return false;
    }

    bool addPatient(const Patient& patient) {
        if (bedIsOccupied(patient.bedNumber))
            return false;

        Node* newNode = new Node(patient);

        if (empty()) {
            head = tail = newNode;
        } else {
            tail->next = newNode;
            newNode->previous = tail;
            tail = newNode;
        }
        return true;
    }

    Patient* findPatient(int id) {
        Node* current = head;
        while (current != nullptr) {
            if (current->data.id == id)
                return &(current->data);
            current = current->next;
        }
        return nullptr;
    }

    bool dischargePatient(int id) {
        Node* current = head;

        while (current != nullptr && current->data.id != id)
            current = current->next;

        if (current == nullptr)
            return false;

        if (current->previous != nullptr)
            current->previous->next = current->next;
        else
            head = current->next;

        if (current->next != nullptr)
            current->next->previous = current->previous;
        else
            tail = current->previous;

        delete current;
        return true;
    }

    void displayForward() const {
        if (empty()) {
            cout << "\nNo patients are currently admitted.\n";
            return;
        }

        cout << "\n--- Ward Records (Forward: Head to Tail) ---\n";
        Node* current = head;

        while (current != nullptr) {
            printPatient(current->data);
            current = current->next;
        }
    }

    void displayBackward() const {
        if (empty()) {
            cout << "\nNo patients are currently admitted.\n";
            return;
        }

        cout << "\n--- Ward Records (Backward: Tail to Head) ---\n";
        Node* current = tail;

        while (current != nullptr) {
            printPatient(current->data);
            current = current->previous;
        }
    }

    static void printPatient(const Patient& p) {
        cout << "\nPatient ID : " << p.id
             << "\nName       : " << p.name
             << "\nAge        : " << p.age
             << "\nDiagnosis  : " << p.diagnosis
             << "\nBed Number : " << p.bedNumber
             << "\nMedical Note: " << p.medicalNote << "\n";
        cout << "----------------------------------------\n";
    }
};

// ------------------------- Stack: Undo History -------------------------

struct HistoryEntry {
    int patientId;
    string previousNote;
};

class UndoStack {
private:
    struct Node {
        HistoryEntry data;
        Node* next;

        Node(const HistoryEntry& entry) : data(entry), next(nullptr) {}
    };

    Node* topNode;

public:
    UndoStack() : topNode(nullptr) {}

    ~UndoStack() {
        while (topNode != nullptr) {
            Node* temp = topNode;
            topNode = topNode->next;
            delete temp;
        }
    }

    bool empty() const {
        return topNode == nullptr;
    }

    void push(const HistoryEntry& entry) {
        Node* newNode = new Node(entry);
        newNode->next = topNode;
        topNode = newNode;
    }

    HistoryEntry pop() {
        HistoryEntry entry = topNode->data;
        Node* temp = topNode;
        topNode = topNode->next;
        delete temp;
        return entry;
    }
};

// ----------------------------- Input Helpers -----------------------------

int readInt(const string& prompt, int minimum, int maximum) {
    int value;

    while (true) {
        cout << prompt;
        if (cin >> value && value >= minimum && value <= maximum) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return value;
        }

        cout << "Invalid input. Enter a number from "
             << minimum << " to " << maximum << ".\n";
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
}

string readText(const string& prompt) {
    string value;

    while (true) {
        cout << prompt;
        getline(cin, value);

        if (!value.empty())
            return value;

        cout << "This field cannot be empty. Please try again.\n";
    }
}

// ---------------------------- Main Application ----------------------------

int main() {
    EmergencyHeap emergencyPatients;
    OPDQueue opdPatients;
    WardList wardPatients;
    UndoStack undoHistory;

    int nextPatientId = 1001;
    Patient lastServed{};
    bool hasLastServedPatient = false;

    cout << "===============================================\n";
    cout << "   EMERGENCY HOSPITAL TRIAGE & PATIENT SYSTEM\n";
    cout << "===============================================\n";

    while (true) {
        cout << "\n--------------- MAIN MENU ----------------\n";
        cout << "1. Register Emergency Patient\n";
        cout << "2. Register OPD Patient\n";
        cout << "3. Call Next Patient\n";
        cout << "4. Display Emergency Waiting List\n";
        cout << "5. Display OPD Waiting List\n";
        cout << "6. Admit Last Served Patient to Ward\n";
        cout << "7. Display Ward Records (Forward)\n";
        cout << "8. Display Ward Records (Backward)\n";
        cout << "9. Update Patient Medical Note\n";
        cout << "10. Undo Last Note Update\n";
        cout << "11. Discharge Patient\n";
        cout << "12. Exit\n";
        cout << "------------------------------------------\n";

        int choice = readInt("Enter your choice: ", 1, 12);

        switch (choice) {
            case 1: {
                Patient p{};
                p.id = nextPatientId++;
                p.name = readText("Enter patient name: ");
                p.age = readInt("Enter patient age (1-120): ", 1, 120);
                p.diagnosis = readText("Enter initial diagnosis: ");
                p.severity = readInt("Enter emergency severity (1-10): ", 1, 10);
                p.bedNumber = 0;
                p.medicalNote = "No medical note added yet.";

                emergencyPatients.insert(p);

                cout << "\nEmergency patient registered successfully.\n";
                cout << "Assigned Patient ID: " << p.id << '\n';
                break;
            }

            case 2: {
                Patient p{};
                p.id = nextPatientId++;
                p.name = readText("Enter patient name: ");
                p.age = readInt("Enter patient age (1-120): ", 1, 120);
                p.diagnosis = readText("Enter reason for OPD visit: ");
                p.severity = 0;
                p.bedNumber = 0;
                p.medicalNote = "No medical note added yet.";

                opdPatients.enqueue(p);

                cout << "\nOPD patient registered successfully.\n";
                cout << "Assigned Patient ID: " << p.id << '\n';
                break;
            }

            case 3: {
                if (!emergencyPatients.empty()) {
                    lastServed = emergencyPatients.extractMax();
                    hasLastServedPatient = true;

                    cout << "\n*** EMERGENCY PATIENT CALLED ***\n";
                    cout << "Patient ID : " << lastServed.id << '\n';
                    cout << "Name       : " << lastServed.name << '\n';
                    cout << "Severity   : " << lastServed.severity << "/10\n";
                    cout << "Diagnosis  : " << lastServed.diagnosis << '\n';
                } else if (!opdPatients.empty()) {
                    lastServed = opdPatients.dequeue();
                    hasLastServedPatient = true;

                    cout << "\n*** OPD PATIENT CALLED ***\n";
                    cout << "Patient ID : " << lastServed.id << '\n';
                    cout << "Name       : " << lastServed.name << '\n';
                    cout << "Diagnosis  : " << lastServed.diagnosis << '\n';
                } else {
                    cout << "\nThere are no patients waiting in either queue.\n";
                    hasLastServedPatient = false;
                }
                break;
            }

            case 4:
                emergencyPatients.display();
                break;

            case 5:
                opdPatients.display();
                break;

            case 6: {
                if (!hasLastServedPatient) {
                    cout << "\nNo recently served patient is available for admission.\n";
                    cout << "Please call a patient first.\n";
                    break;
                }

                int bed = readInt("Enter bed number (1-500): ", 1, 500);

                if (wardPatients.bedIsOccupied(bed)) {
                    cout << "\nThat bed is already occupied. Choose another bed.\n";
                    break;
                }

                lastServed.bedNumber = bed;
                if (wardPatients.addPatient(lastServed)) {
                    cout << "\nPatient " << lastServed.name
                         << " has been admitted to bed " << bed << ".\n";
                    hasLastServedPatient = false;
                }
                break;
            }

            case 7:
                wardPatients.displayForward();
                break;

            case 8:
                wardPatients.displayBackward();
                break;

            case 9: {
                int id = readInt("Enter admitted patient's ID: ", 1, 1000000000);
                Patient* patient = wardPatients.findPatient(id);

                if (patient == nullptr) {
                    cout << "\nPatient not found in ward records.\n";
                    break;
                }

                cout << "Current note: " << patient->medicalNote << '\n';
                string newNote = readText("Enter new medical note: ");

                undoHistory.push({patient->id, patient->medicalNote});
                patient->medicalNote = newNote;

                cout << "\nMedical note updated. Previous note saved for Undo.\n";
                break;
            }

            case 10: {
                if (undoHistory.empty()) {
                    cout << "\nThere is no update available to undo.\n";
                    break;
                }

                HistoryEntry previous = undoHistory.pop();
                Patient* patient = wardPatients.findPatient(previous.patientId);

                if (patient == nullptr) {
                    cout << "\nUndo entry belongs to a patient who is no longer admitted.\n";
                    cout << "The history entry has been removed.\n";
                } else {
                    patient->medicalNote = previous.previousNote;
                    cout << "\nLast note update has been undone for Patient ID "
                         << previous.patientId << ".\n";
                }
                break;
            }

            case 11: {
                int id = readInt("Enter patient ID to discharge: ", 1, 1000000000);

                if (wardPatients.dischargePatient(id))
                    cout << "\nPatient discharged successfully. Bed is now available.\n";
                else
                    cout << "\nPatient ID not found in ward records.\n";
                break;
            }

            case 12:
                cout << "\nThank you for using the Hospital Patient Management System.\n";
                cout << "Program closed successfully.\n";
                return 0;
        }
    }

    return 0;
}
