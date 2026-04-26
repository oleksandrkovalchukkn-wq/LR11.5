#include <iostream>
#include <fstream>
#include <cstring>
#include <limits>
#include <cstdio>

using namespace std;

// --- Data Structures ---

enum PersonType { STUDENT = 1, TEACHER = 2 };

struct Person {
    char faculty[50];
    char surname[50];
    PersonType type;

    // Using union to save space, as a person is EITHER a student OR a teacher
    union {
        struct {
            double scholarship;
            double averageGrade;
        } studentData;

        struct {
            char position[50];
            double salary;
        } teacherData;
    };
};

// --- Input Validation Helpers ---

void clearInputBuffer() {
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

int getValidInt(int minVal, int maxVal) {
    int value;
    while (!(cin >> value) || value < minVal || value > maxVal) {
        cout << "Invalid input. Please enter a number between " << minVal << " and " << maxVal << ": ";
        clearInputBuffer();
    }
    clearInputBuffer();
    return value;
}

double getValidDouble(double minVal) {
    double value;
    while (!(cin >> value) || value < minVal) {
        cout << "Invalid input. Please enter a positive number: ";
        clearInputBuffer();
    }
    clearInputBuffer();
    return value;
}

void getStringInput(char* buffer, int maxSize) {
    cin.getline(buffer, maxSize);
}

// --- File Utility Functions ---

int getRecordCount(const char* filename) {
    ifstream file(filename, ios::binary | ios::ate);
    if (!file) return 0;
    return file.tellg() / sizeof(Person);
}

Person createPersonInput() {
    Person p;
    cout << "Enter Faculty: ";
    getStringInput(p.faculty, 50);

    cout << "Enter Surname: ";
    getStringInput(p.surname, 50);

    cout << "Select Role (1 - Student, 2 - Teacher): ";
    int typeChoice = getValidInt(1, 2);
    p.type = (typeChoice == 1) ? STUDENT : TEACHER;

    if (p.type == STUDENT) {
        cout << "Enter Scholarship: ";
        p.studentData.scholarship = getValidDouble(0.0);
        cout << "Enter Average Grade: ";
        p.studentData.averageGrade = getValidDouble(0.0);
    }
    else {
        cout << "Enter Position (e.g., Docent, Professor): ";
        getStringInput(p.teacherData.position, 50);
        cout << "Enter Salary: ";
        p.teacherData.salary = getValidDouble(0.0);
    }
    return p;
}

void printPerson(const Person& p) {
    cout << "Faculty: " << p.faculty << " | Surname: " << p.surname;
    if (p.type == STUDENT) {
        cout << " | Role: Student | Avg Grade: " << p.studentData.averageGrade
            << " | Scholarship: " << p.studentData.scholarship << endl;
    }
    else {
        cout << " | Role: Teacher | Position: " << p.teacherData.position
            << " | Salary: " << p.teacherData.salary << endl;
    }
}

// --- Core Required Functions ---

// 1. Write an initial array to file
void writeInitialArrayToFile(const char* filename) {
    cout << "How many records do you want to add initially? ";
    int count = getValidInt(1, 100);

    ofstream file(filename, ios::binary | ios::trunc);
    if (!file) {
        cout << "Error opening file for writing!\n";
        return;
    }

    for (int i = 0; i < count; ++i) {
        cout << "\n--- Entering Record " << i + 1 << " ---\n";
        Person p = createPersonInput();
        file.write(reinterpret_cast<const char*>(&p), sizeof(Person));
    }
    file.close();
    cout << "Data successfully written to file.\n";
}

// 2. Read array from file and display
void displayFileContents(const char* filename) {
    ifstream file(filename, ios::binary);
    if (!file) {
        cout << "Error or file does not exist.\n";
        return;
    }

    Person p;
    int index = 0;
    cout << "\n--- File Contents ---\n";
    while (file.read(reinterpret_cast<char*>(&p), sizeof(Person))) {
        cout << "[" << index++ << "] ";
        printPerson(p);
    }
    file.close();
}

// 3. Append to file
void appendRecordToFile(const char* filename) {
    ofstream file(filename, ios::binary | ios::app);
    if (!file) {
        cout << "Error opening file!\n";
        return;
    }
    cout << "\n--- Appending New Record ---\n";
    Person p = createPersonInput();
    file.write(reinterpret_cast<const char*>(&p), sizeof(Person));
    file.close();
    cout << "Record appended successfully.\n";
}

// 4. Modify data in file directly (without loading all to array)
bool modifyRecordInFile(const char* filename, int index, const Person& newP) {
    fstream file(filename, ios::in | ios::out | ios::binary);
    if (!file) return false;

    file.seekp(index * sizeof(Person), ios::beg);
    file.write(reinterpret_cast<const char*>(&newP), sizeof(Person));
    file.close();
    return true;
}

// 5. Delete data from file (using temp file to avoid array copying)
bool deleteRecordFromFile(const char* filename, int indexToDelete) {
    ifstream inFile(filename, ios::binary);
    if (!inFile) return false;

    ofstream outFile("temp.dat", ios::binary);
    if (!outFile) {
        inFile.close();
        return false;
    }

    Person p;
    int currentIndex = 0;
    bool found = false;

    while (inFile.read(reinterpret_cast<char*>(&p), sizeof(Person))) {
        if (currentIndex != indexToDelete) {
            outFile.write(reinterpret_cast<const char*>(&p), sizeof(Person));
        }
        else {
            found = true;
        }
        currentIndex++;
    }

    inFile.close();
    outFile.close();

    if (found) {
        remove(filename);
        rename("temp.dat", filename);
    }
    else {
        remove("temp.dat");
    }
    return found;
}

// --- Query Functions ---

// Query 1: Display students by faculties with the lowest average grade
void displayStudentsWithLowestGrade(const char* filename) {
    ifstream file(filename, ios::binary);
    if (!file) {
        cout << "Error opening file!\n";
        return;
    }

    // First pass: Find the minimum grade
    double minGrade = numeric_limits<double>::max();
    Person p;
    bool hasStudents = false;

    while (file.read(reinterpret_cast<char*>(&p), sizeof(Person))) {
        if (p.type == STUDENT) {
            hasStudents = true;
            if (p.studentData.averageGrade < minGrade) {
                minGrade = p.studentData.averageGrade;
            }
        }
    }
    file.clear(); // Clear EOF flag
    file.seekg(0, ios::beg); // Rewind to start

    if (!hasStudents) {
        cout << "No students found in the file.\n";
        return;
    }

    // Second pass: Print all students matching the minimum grade
    cout << "\n--- Students with the lowest average grade (" << minGrade << ") ---\n";
    while (file.read(reinterpret_cast<char*>(&p), sizeof(Person))) {
        if (p.type == STUDENT && p.studentData.averageGrade == minGrade) {
            cout << "Faculty: " << p.faculty << " | Surname: " << p.surname
                << " | Scholarship: " << p.studentData.scholarship << endl;
        }
    }
    file.close();
}

// Query 2: Calculate number of "Docent" teachers in a given faculty. Returns value!
int countDocentsInFaculty(const char* filename, const char* targetFaculty) {
    ifstream file(filename, ios::binary);
    if (!file) return -1;

    Person p;
    int count = 0;
    while (file.read(reinterpret_cast<char*>(&p), sizeof(Person))) {
        if (p.type == TEACHER && strcmp(p.faculty, targetFaculty) == 0) {
            // Check for position (case sensitive in this basic version)
            if (strcmp(p.teacherData.position, "Docent") == 0 || strcmp(p.teacherData.position, "docent") == 0) {
                count++;
            }
        }
    }
    file.close();
    return count;
}

// Query 3: Calculate total fund (scholarships + salaries) in a given faculty. Returns value!
double calculateTotalFundInFaculty(const char* filename, const char* targetFaculty) {
    ifstream file(filename, ios::binary);
    if (!file) return -1.0;

    Person p;
    double totalFund = 0.0;
    while (file.read(reinterpret_cast<char*>(&p), sizeof(Person))) {
        if (strcmp(p.faculty, targetFaculty) == 0) {
            if (p.type == STUDENT) {
                totalFund += p.studentData.scholarship;
            }
            else if (p.type == TEACHER) {
                totalFund += p.teacherData.salary;
            }
        }
    }
    file.close();
    return totalFund;
}

// --- Main Menu ---

void displayMenu() {
    cout << "\n============= MENU =============\n";
    cout << "1. Create new file and write array\n";
    cout << "2. Display file contents\n";
    cout << "3. Append record to file\n";
    cout << "4. Modify a record\n";
    cout << "5. Delete a record\n";
    cout << "--------------------------------\n";
    cout << "6. Query: Students with lowest avg grade\n";
    cout << "7. Query: Count 'Docent' teachers in faculty\n";
    cout << "8. Query: Total fund (scholarship+salary) in faculty\n";
    cout << "0. Exit\n";
    cout << "================================\n";
    cout << "Choose an option: ";
}

int main() {
    char filename[100];
    cout << "Enter the name of the binary file (e.g., data.bin): ";
    getStringInput(filename, 100);

    int choice;
    do {
        displayMenu();
        choice = getValidInt(0, 8);

        switch (choice) {
        case 1:
            writeInitialArrayToFile(filename);
            break;
        case 2:
            displayFileContents(filename);
            break;
        case 3:
            appendRecordToFile(filename);
            break;
        case 4: {
            int totalRecords = getRecordCount(filename);
            if (totalRecords == 0) {
                cout << "File is empty or does not exist.\n";
                break;
            }
            displayFileContents(filename);
            cout << "Enter the index of the record to modify (0 to " << totalRecords - 1 << "): ";
            int index = getValidInt(0, totalRecords - 1);
            cout << "Enter new data for this record:\n";
            Person newP = createPersonInput();
            if (modifyRecordInFile(filename, index, newP)) {
                cout << "Record updated successfully.\n";
            }
            else {
                cout << "Failed to update record.\n";
            }
            break;
        }
        case 5: {
            int totalRecords = getRecordCount(filename);
            if (totalRecords == 0) {
                cout << "File is empty or does not exist.\n";
                break;
            }
            displayFileContents(filename);
            cout << "Enter the index of the record to delete (0 to " << totalRecords - 1 << "): ";
            int index = getValidInt(0, totalRecords - 1);
            if (deleteRecordFromFile(filename, index)) {
                cout << "Record deleted successfully.\n";
            }
            else {
                cout << "Failed to delete record.\n";
            }
            break;
        }
        case 6:
            displayStudentsWithLowestGrade(filename);
            break;
        case 7: {
            char targetFaculty[50];
            cout << "Enter faculty name to count Docents: ";
            getStringInput(targetFaculty, 50);
            int docentCount = countDocentsInFaculty(filename, targetFaculty);
            if (docentCount >= 0) {
                cout << "Number of Docents in " << targetFaculty << " is: " << docentCount << endl;
            }
            else {
                cout << "Error reading file.\n";
            }
            break;
        }
        case 8: {
            char targetFaculty[50];
            cout << "Enter faculty name to calculate total fund: ";
            getStringInput(targetFaculty, 50);
            double fund = calculateTotalFundInFaculty(filename, targetFaculty);
            if (fund >= 0) {
                cout << "Total fund for " << targetFaculty << " is: " << fund << endl;
            }
            else {
                cout << "Error reading file.\n";
            }
            break;
        }
        case 0:
            cout << "Exiting program...\n";
            break;
        }
    } while (choice != 0);

    return 0;
}