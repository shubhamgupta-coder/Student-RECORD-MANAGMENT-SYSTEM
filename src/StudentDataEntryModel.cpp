/**
 * ============================================================================
 * Project: Student Record Management System (SRMS)
 * Component: Student Data Entry Working Model (C++ Program)
 * 
 * Authors:
 *   - Shubham Gupta (Roll No: 45)
 *   - Swapnil Yadav (Roll No: 46)
 * 
 * Description:
 *   A dedicated interactive C++ working model demonstrating student data
 *   entry, live field-level validation (TC-04 duplicate ID rejection, email
 *   pattern check, phone digits check), relational text file persistence,
 *   tabular roster display, student identity card generation, and automated
 *   evaluation presets for academic viva.
 * 
 * Standards: C++17, OOP 3-Tier Layered Architecture
 * ============================================================================
 */

#include <iostream>
#include <iomanip>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <regex>
#include <algorithm>
#include <cctype>
#include <limits>

#include "../include/Student.h"
#include "../include/StudentRepository.h"
#include "../include/Course.h"
#include "../include/Utils.h"

#ifdef _WIN32
#include <windows.h>
#endif

// ============================================================================
// CONSOLE FORMATTING & UTILITIES
// ============================================================================
class ConsoleUI {
public:
    static void initConsole() {
#ifdef _WIN32
        // Enable ANSI escape sequences on Windows terminals if supported
        HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
        if (hOut != INVALID_HANDLE_VALUE) {
            DWORD dwMode = 0;
            if (GetConsoleMode(hOut, &dwMode)) {
                SetConsoleMode(hOut, dwMode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
            }
        }
#endif
    }

    static void printHeader() {
        std::cout << "\n";
        std::cout << "===============================================================================\n";
        std::cout << "       STUDENT RECORD MANAGEMENT SYSTEM (SRMS) - DATA ENTRY MODEL (C++)        \n";
        std::cout << "             Authors: Shubham Gupta (45) & Swapnil Yadav (46)                  \n";
        std::cout << "               Academic Year 2024-2025 | Standard C++17 Core                   \n";
        std::cout << "===============================================================================\n";
    }

    static void pause() {
        std::cout << "\nPress Enter to continue...";
        std::string dummy;
        std::getline(std::cin, dummy);
    }

    static std::string readLine(const std::string& prompt) {
        std::cout << prompt;
        std::string input;
        std::getline(std::cin, input);
        return Utils::trim(input);
    }

    static int readInt(const std::string& prompt) {
        while (true) {
            std::cout << prompt;
            std::string input;
            std::getline(std::cin, input);
            input = Utils::trim(input);
            if (input.empty()) continue;
            try {
                size_t idx;
                int val = std::stoi(input, &idx);
                if (idx == input.length()) {
                    return val;
                }
            } catch (...) {}
            std::cout << "  [!] Invalid selection. Please enter a valid number.\n";
        }
    }

    static void printSuccess(const std::string& msg) {
        std::cout << "  [SUCCESS] " << msg << "\n";
    }

    static void printError(const std::string& msg) {
        std::cout << "  [ERROR] " << msg << "\n";
    }

    static void printWarning(const std::string& msg) {
        std::cout << "  [WARNING] " << msg << "\n";
    }

    static void printInfo(const std::string& msg) {
        std::cout << "  [INFO] " << msg << "\n";
    }
};

// ============================================================================
// DATA VALIDATION ENGINE
// ============================================================================
class DataEntryValidator {
public:
    static bool validateId(const std::string& sId, StudentRepository& repo, std::string& error) {
        std::string trimmed = Utils::trim(sId);
        if (trimmed.empty()) {
            error = "Student ID cannot be empty.";
            return false;
        }
        if (trimmed.length() < 2 || trimmed.length() > 10) {
            error = "Student ID must be between 2 and 10 characters (e.g. S105).";
            return false;
        }
        // TC-04 Check Duplicate Primary Key
        if (repo.findById(trimmed) != nullptr) {
            error = "[TC-04 REJECTED] Duplicate Key Error: Student ID '" + trimmed + "' already exists in database!";
            return false;
        }
        return true;
    }

    static bool validateName(const std::string& name, std::string& error) {
        std::string trimmed = Utils::trim(name);
        if (trimmed.empty()) {
            error = "Student Full Name cannot be empty.";
            return false;
        }
        if (trimmed.length() < 2) {
            error = "Full Name must contain at least 2 characters.";
            return false;
        }
        return true;
    }

    static bool validateDob(const std::string& dob, std::string& error) {
        std::string trimmed = Utils::trim(dob);
        if (trimmed.empty()) {
            error = "Date of Birth cannot be empty.";
            return false;
        }
        // Match YYYY-MM-DD
        std::regex dobRegex(R"(^(\d{4})-(\d{2})-(\d{2})$)");
        std::smatch match;
        if (!std::regex_match(trimmed, match, dobRegex)) {
            error = "Invalid Date of Birth format. Please use YYYY-MM-DD (e.g., 2003-05-14).";
            return false;
        }
        int year = std::stoi(match[1]);
        int month = std::stoi(match[2]);
        int day = std::stoi(match[3]);

        if (year < 1950 || year > 2020) {
            error = "Year must be between 1950 and 2020.";
            return false;
        }
        if (month < 1 || month > 12) {
            error = "Month must be between 01 and 12.";
            return false;
        }
        if (day < 1 || day > 31) {
            error = "Day must be between 01 and 31.";
            return false;
        }
        return true;
    }

    static bool validateEmail(const std::string& email, std::string& error) {
        std::string trimmed = Utils::trim(email);
        if (trimmed.empty()) {
            error = "Institutional Email cannot be empty.";
            return false;
        }
        // Standard email regex
        std::regex emailRegex(R"(^[A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\.[A-Za-z]{2,}$)");
        if (!std::regex_match(trimmed, emailRegex)) {
            error = "Invalid institutional email format (must contain '@' and domain, e.g. student@univ.edu).";
            return false;
        }
        return true;
    }

    static bool validatePhone(const std::string& phone, std::string& error) {
        std::string trimmed = Utils::trim(phone);
        if (trimmed.empty()) {
            error = "Phone number cannot be empty.";
            return false;
        }
        int digitCount = 0;
        for (char c : trimmed) {
            if (std::isdigit(static_cast<unsigned char>(c))) {
                digitCount++;
            } else if (c != '+' && c != '-' && c != ' ') {
                error = "Phone number contains invalid characters (digits, +, - allowed).";
                return false;
            }
        }
        if (digitCount < 7 || digitCount > 15) {
            error = "Phone number must contain between 7 and 15 digits.";
            return false;
        }
        return true;
    }

    static bool validateCourse(const std::string& courseId, StudentRepository& repo, std::string& error) {
        std::string trimmed = Utils::toUpper(Utils::trim(courseId));
        if (trimmed.empty()) {
            error = "Course ID cannot be empty.";
            return false;
        }
        // Verify course exists in catalog
        if (repo.findCourseById(trimmed) == nullptr) {
            error = "Course ID '" + trimmed + "' does not exist in academic catalog.";
            return false;
        }
        return true;
    }
};

// ============================================================================
// STUDENT DATA ENTRY WORKING MODEL
// ============================================================================
class StudentDataEntryModel {
private:
    StudentRepository repo;

    void printStudentCard(const Student& s) {
        std::string cName = "Course: " + s.getCourseId();
        Course* c = repo.findCourseById(s.getCourseId());
        if (c) cName = c->getCourseName() + " (" + c->getCourseId() + ")";

        std::cout << "\n  +--------------------------------------------------------------------------+\n";
        std::cout << "  |                     UNIVERSITY STUDENT RECORD CARD                       |\n";
        std::cout << "  +--------------------------------------------------------------------------+\n";
        std::cout << "  |  Student ID      : " << std::left << std::setw(50) << s.getStudentId() << "|\n";
        std::cout << "  |  Full Name       : " << std::left << std::setw(50) << s.getFullName() << "|\n";
        std::cout << "  |  Course Program  : " << std::left << std::setw(50) << cName << "|\n";
        std::cout << "  |  Date of Birth   : " << std::left << std::setw(50) << s.getDateOfBirth() << "|\n";
        std::cout << "  |  Email Address   : " << std::left << std::setw(50) << s.getEmail() << "|\n";
        std::cout << "  |  Phone Number    : " << std::left << std::setw(50) << s.getPhone() << "|\n";
        std::cout << "  |  Home Address    : " << std::left << std::setw(50) << s.getAddress() << "|\n";
        std::cout << "  |  Profile Status  : " << std::left << std::setw(50) << (s.isActive() ? "[ACTIVE]" : "[INACTIVE]") << "|\n";
        std::cout << "  +--------------------------------------------------------------------------+\n";
    }

public:
    StudentDataEntryModel() : repo("data") {}

    // ========================================================================
    // FEATURE 1: Interactive Step-by-Step Student Registration
    // ========================================================================
    void interactiveDataEntry() {
        std::cout << "\n===============================================================================\n";
        std::cout << "               INTERACTIVE STUDENT DATA ENTRY & VALIDATION                     \n";
        std::cout << "===============================================================================\n";
        std::cout << "  Please provide the student profile fields. Each field is validated in real time.\n\n";

        std::string sId, name, dob, email, phone, address, courseId, status = "Active";
        std::string error;

        // 1. Student ID (Primary Key)
        while (true) {
            sId = ConsoleUI::readLine("  [1/7] Enter Student ID (e.g. S105) or 'C' to cancel: ");
            if (Utils::toUpper(sId) == "C") {
                ConsoleUI::printInfo("Data entry cancelled.");
                return;
            }
            if (DataEntryValidator::validateId(sId, repo, error)) {
                sId = Utils::toUpper(sId);
                std::cout << "        -> Accepted: Unique Student ID '" << sId << "'\n";
                break;
            } else {
                ConsoleUI::printError(error);
            }
        }

        // 2. Full Name
        while (true) {
            name = ConsoleUI::readLine("  [2/7] Enter Student Full Name: ");
            if (DataEntryValidator::validateName(name, error)) {
                break;
            } else {
                ConsoleUI::printError(error);
            }
        }

        // 3. Date of Birth
        while (true) {
            dob = ConsoleUI::readLine("  [3/7] Enter Date of Birth (YYYY-MM-DD): ");
            if (DataEntryValidator::validateDob(dob, error)) {
                break;
            } else {
                ConsoleUI::printError(error);
            }
        }

        // 4. Institutional Email
        while (true) {
            email = ConsoleUI::readLine("  [4/7] Enter Institutional Email (e.g. name@univ.edu): ");
            if (DataEntryValidator::validateEmail(email, error)) {
                break;
            } else {
                ConsoleUI::printError(error);
            }
        }

        // 5. Phone Number
        while (true) {
            phone = ConsoleUI::readLine("  [5/7] Enter Phone Number (7-15 digits): ");
            if (DataEntryValidator::validatePhone(phone, error)) {
                break;
            } else {
                ConsoleUI::printError(error);
            }
        }

        // 6. Address
        address = ConsoleUI::readLine("  [6/7] Enter Residential Address [Campus Hostel]: ");
        if (address.empty()) {
            address = "Campus Hostel";
        }

        // 7. Course Program
        std::vector<Course> courses = repo.getAllCourses();
        std::cout << "  [7/7] Select Academic Course Program:\n";
        for (size_t i = 0; i < courses.size(); ++i) {
            std::cout << "        " << (i + 1) << ". " << courses[i].getCourseId()
                      << " - " << courses[i].getCourseName() << "\n";
        }
        std::cout << "        0. Enter custom Course Code\n";

        while (true) {
            int cChoice = ConsoleUI::readInt("        Select option (1-" + std::to_string(courses.size()) + "): ");
            if (cChoice >= 1 && cChoice <= static_cast<int>(courses.size())) {
                courseId = courses[cChoice - 1].getCourseId();
                break;
            } else if (cChoice == 0) {
                courseId = ConsoleUI::readLine("        Enter Course ID: ");
                if (DataEntryValidator::validateCourse(courseId, repo, error)) {
                    courseId = Utils::toUpper(courseId);
                    break;
                } else {
                    ConsoleUI::printError(error);
                }
            } else {
                ConsoleUI::printError("Invalid selection.");
            }
        }

        // Create student instance
        Student newStudent(sId, name, dob, email, phone, address, courseId, status);

        // Preview before commit
        std::cout << "\n  --- PROFILE PREVIEW BEFORE PERSISTENCE ---";
        printStudentCard(newStudent);

        std::string confirm = ConsoleUI::readLine("  Confirm saving this record to database? (Y/N): ");
        if (Utils::toUpper(confirm) == "Y" || Utils::toUpper(confirm) == "YES") {
            std::string addErr;
            if (repo.add(newStudent, addErr)) {
                ConsoleUI::printSuccess("Student '" + name + "' (" + sId + ") successfully registered and written to data/students.txt!");
                std::cout << "  Total Registered Students in System: " << repo.getAllStudents().size() << "\n";
            } else {
                ConsoleUI::printError("Failed to save student: " + addErr);
            }
        } else {
            ConsoleUI::printInfo("Registration discarded by user.");
        }
    }

    // ========================================================================
    // FEATURE 2: Evaluation & Viva Demonstration Presets
    // ========================================================================
    void evaluationPresetsMenu() {
        while (true) {
            std::cout << "\n===============================================================================\n";
            std::cout << "               EVALUATION & VIVA TEST DEMONSTRATION PRESETS                    \n";
            std::cout << "===============================================================================\n";
            std::cout << "  Demonstrates automated validation and test cases required by project report:\n";
            std::cout << "  1. Preset A: Successful Registration Demo (Auto-generate valid profile)\n";
            std::cout << "  2. Preset B: Duplicate Student ID Rejection Demo [TC-04 Test Case]\n";
            std::cout << "  3. Preset C: Malformed Email Address Rejection Demo\n";
            std::cout << "  4. Preset D: Invalid Phone Number Digits Rejection Demo\n";
            std::cout << "  5. Preset E: Missing / Empty Mandatory Fields Rejection Demo\n";
            std::cout << "  0. Return to Main Menu\n";
            std::cout << "===============================================================================\n";

            int choice = ConsoleUI::readInt("  Select Test Case (0-5): ");

            if (choice == 0) break;

            if (choice == 1) {
                // Preset A: Successful Registration
                std::cout << "\n>>> [PRESET A] Demonstrating Successful Registration & Persistence...\n";
                // Generate next available ID
                std::string testId = "S" + std::to_string(repo.getAllStudents().size() + 101);
                while (repo.findById(testId) != nullptr) {
                    testId = "S" + std::to_string(std::stoi(testId.substr(1)) + 1);
                }
                Student sampleStudent(testId, "Pooja Sharma", "2003-09-18", "pooja.sharma@univ.edu",
                                      "9823456710", "Block D, Green Hostel", "IT102", "Active");
                std::cout << "  Attempting registration of student:\n";
                std::cout << "    ID: " << sampleStudent.getStudentId() << " | Name: " << sampleStudent.getFullName()
                          << " | Course: " << sampleStudent.getCourseId() << "\n";

                std::string err;
                if (repo.add(sampleStudent, err)) {
                    ConsoleUI::printSuccess("Registration PASSED! Record written to 'data/students.txt'.");
                    Student* verified = repo.findById(testId);
                    if (verified) {
                        ConsoleUI::printSuccess("Database verification PASSED: Record read back cleanly from disk.");
                        printStudentCard(*verified);
                    }
                } else {
                    ConsoleUI::printError("Failed: " + err);
                }
                ConsoleUI::pause();

            } else if (choice == 2) {
                // Preset B: Duplicate Primary Key Rejection (TC-04)
                std::cout << "\n>>> [PRESET B] Demonstrating TC-04 Duplicate Primary Key Rejection...\n";
                std::vector<Student> existing = repo.getAllStudents();
                std::string duplicateId = existing.empty() ? "S101" : existing[0].getStudentId();
                std::cout << "  Selected existing ID from database: '" << duplicateId << "'\n";
                std::cout << "  Attempting to register a NEW student with identical ID '" << duplicateId << "'...\n";

                Student duplicateStudent(duplicateId, "Duplicate Candidate", "2003-01-01",
                                         "duplicate@univ.edu", "9999999999", "Test Campus Address", "CS101", "Active");

                std::string err;
                bool result = repo.add(duplicateStudent, err);
                if (!result) {
                    ConsoleUI::printSuccess("TC-04 VERIFIED: System successfully BLOCKED duplicate registration!");
                    std::cout << "  Returned Exception Message: " << err << "\n";
                } else {
                    ConsoleUI::printError("TC-04 FAILED: System erroneously allowed duplicate Primary Key!");
                }
                ConsoleUI::pause();

            } else if (choice == 3) {
                // Preset C: Malformed Email
                std::cout << "\n>>> [PRESET C] Demonstrating Email Format Validation...\n";
                std::string badEmail = "invalid_email_without_at_or_domain";
                std::cout << "  Testing input email: '" << badEmail << "'\n";
                std::string error;
                if (!DataEntryValidator::validateEmail(badEmail, error)) {
                    ConsoleUI::printSuccess("Validation PASSED: Malformed email was caught and blocked!");
                    std::cout << "  Error feedback: " << error << "\n";
                } else {
                    ConsoleUI::printError("Validation FAILED: Malformed email was accepted!");
                }
                ConsoleUI::pause();

            } else if (choice == 4) {
                // Preset D: Invalid Phone Number
                std::cout << "\n>>> [PRESET D] Demonstrating Phone Number Validation...\n";
                std::string shortPhone = "12345";
                std::string lettersPhone = "98765-ABCDE";
                std::string error;

                std::cout << "  Testing short phone (< 7 digits): '" << shortPhone << "'\n";
                if (!DataEntryValidator::validatePhone(shortPhone, error)) {
                    ConsoleUI::printSuccess("Length check PASSED: Blocked with message: " + error);
                }

                std::cout << "  Testing alphanumeric phone: '" << lettersPhone << "'\n";
                if (!DataEntryValidator::validatePhone(lettersPhone, error)) {
                    ConsoleUI::printSuccess("Character check PASSED: Blocked with message: " + error);
                }
                ConsoleUI::pause();

            } else if (choice == 5) {
                // Preset E: Missing / Empty Mandatory Fields
                std::cout << "\n>>> [PRESET E] Demonstrating Mandatory Field Enforcement...\n";
                std::string error;
                if (!DataEntryValidator::validateId("", repo, error)) {
                    ConsoleUI::printSuccess("Empty ID check PASSED: " + error);
                }
                if (!DataEntryValidator::validateName("   ", error)) {
                    ConsoleUI::printSuccess("Empty Name check PASSED: " + error);
                }
                ConsoleUI::pause();
            }
        }
    }

    // ========================================================================
    // FEATURE 3: Display All Students Table
    // ========================================================================
    void displayAllStudents() {
        std::vector<Student> list = repo.getAllStudents();
        std::cout << "\n===============================================================================\n";
        std::cout << "                       ACADEMIC STUDENT ROSTER DIRECTORY                       \n";
        std::cout << "===============================================================================\n";

        if (list.empty()) {
            ConsoleUI::printWarning("No student records found in database.");
            return;
        }

        std::cout << "+-------+----------------------+--------+--------------+---------------------------+----------+\n";
        std::cout << "| ID    | Full Name            | Course | Phone        | Email                     | Status   |\n";
        std::cout << "+-------+----------------------+--------+--------------+---------------------------+----------+\n";

        int activeCount = 0;
        int inactiveCount = 0;

        for (const auto& s : list) {
            if (s.isActive()) activeCount++; else inactiveCount++;

            std::string name = s.getFullName();
            if (name.length() > 20) name = name.substr(0, 17) + "...";

            std::string email = s.getEmail();
            if (email.length() > 25) email = email.substr(0, 22) + "...";

            std::cout << "| " << std::left << std::setw(6) << s.getStudentId()
                      << "| " << std::left << std::setw(21) << name
                      << "| " << std::left << std::setw(7) << s.getCourseId()
                      << "| " << std::left << std::setw(13) << s.getPhone()
                      << "| " << std::left << std::setw(26) << email
                      << "| " << std::left << std::setw(9) << (s.isActive() ? "Active" : "Inactive")
                      << "|\n";
        }
        std::cout << "+-------+----------------------+--------+--------------+---------------------------+----------+\n";
        std::cout << "  Summary: " << list.size() << " Total Students ("
                  << activeCount << " Active, " << inactiveCount << " Inactive)\n";
    }

    // ========================================================================
    // FEATURE 4: Search & Digital ID Card
    // ========================================================================
    void searchAndShowCard() {
        std::string sId = ConsoleUI::readLine("\nEnter Student ID to inspect (e.g. S101): ");
        Student* s = repo.findById(sId);
        if (s) {
            ConsoleUI::printSuccess("Student record located in database!");
            printStudentCard(*s);
        } else {
            ConsoleUI::printError("Student with ID '" + sId + "' not found.");
            // Try fuzzy search
            std::vector<Student> matches = repo.search(sId);
            if (!matches.empty()) {
                std::cout << "\n  Found " << matches.size() << " partial match(es):\n";
                for (const auto& m : matches) {
                    std::cout << "   - " << m.getStudentId() << " | " << m.getFullName()
                              << " (" << m.getCourseId() << ")\n";
                }
            }
        }
    }

    // ========================================================================
    // FEATURE 5: Update Student Record
    // ========================================================================
    void updateStudentRecord() {
        std::string sId = ConsoleUI::readLine("\nEnter Student ID to update (e.g. S101): ");
        Student* s = repo.findById(sId);
        if (!s) {
            ConsoleUI::printError("Student with ID '" + sId + "' does not exist.");
            return;
        }

        std::cout << "\n  Current Record for " << sId << ":\n";
        printStudentCard(*s);

        std::cout << "  Leave field blank to keep current value.\n";
        std::string name = ConsoleUI::readLine("  New Full Name [" + s->getFullName() + "]: ");
        std::string dob = ConsoleUI::readLine("  New DOB [" + s->getDateOfBirth() + "]: ");
        std::string email = ConsoleUI::readLine("  New Email [" + s->getEmail() + "]: ");
        std::string phone = ConsoleUI::readLine("  New Phone [" + s->getPhone() + "]: ");
        std::string addr = ConsoleUI::readLine("  New Address [" + s->getAddress() + "]: ");
        std::string course = ConsoleUI::readLine("  New Course ID [" + s->getCourseId() + "]: ");

        std::string error;
        if (!email.empty() && !DataEntryValidator::validateEmail(email, error)) {
            ConsoleUI::printError(error);
            return;
        }
        if (!phone.empty() && !DataEntryValidator::validatePhone(phone, error)) {
            ConsoleUI::printError(error);
            return;
        }
        if (!course.empty() && !DataEntryValidator::validateCourse(course, repo, error)) {
            ConsoleUI::printError(error);
            return;
        }

        s->updateProfile(name, dob, email, phone, addr, Utils::toUpper(course));

        std::string updErr;
        if (repo.update(*s, updErr)) {
            ConsoleUI::printSuccess("Student profile for '" + sId + "' updated and persisted to data/students.txt!");
            printStudentCard(*s);
        } else {
            ConsoleUI::printError("Update failed: " + updErr);
        }
    }

    // ========================================================================
    // FEATURE 6: Soft Deactivate / Reactivate
    // ========================================================================
    void toggleStudentStatus() {
        std::string sId = ConsoleUI::readLine("\nEnter Student ID to toggle status: ");
        Student* s = repo.findById(sId);
        if (!s) {
            ConsoleUI::printError("Student '" + sId + "' not found.");
            return;
        }

        std::string err;
        if (s->isActive()) {
            if (repo.deactivate(sId, err)) {
                ConsoleUI::printSuccess("Student '" + sId + "' soft-deactivated (Status: Inactive). Academic history preserved.");
            } else {
                ConsoleUI::printError(err);
            }
        } else {
            if (repo.activate(sId, err)) {
                ConsoleUI::printSuccess("Student '" + sId + "' reactivated (Status: Active).");
            } else {
                ConsoleUI::printError(err);
            }
        }
    }

    // ========================================================================
    // FEATURE 7: Delete Student Permanently
    // ========================================================================
    void deleteStudentRecord() {
        std::string sId = ConsoleUI::readLine("\nEnter Student ID to permanently delete: ");
        Student* s = repo.findById(sId);
        if (!s) {
            ConsoleUI::printError("Student '" + sId + "' not found.");
            return;
        }

        std::cout << "\n  Student to be deleted:\n";
        std::cout << "  " << s->getSummary() << "\n";
        std::string conf = ConsoleUI::readLine("  Are you SURE you want to permanently remove this student? (Y/N): ");
        if (Utils::toUpper(conf) == "Y" || Utils::toUpper(conf) == "YES") {
            std::string err;
            if (repo.remove(sId, err)) {
                ConsoleUI::printSuccess("Student '" + sId + "' successfully deleted from system and disk.");
            } else {
                ConsoleUI::printError("Deletion failed: " + err);
            }
        } else {
            ConsoleUI::printInfo("Deletion cancelled.");
        }
    }

    // ========================================================================
    // FEATURE 8: View Raw Physical Storage File
    // ========================================================================
    void viewRawStorageFile() {
        std::cout << "\n===============================================================================\n";
        std::cout << "                  PHYSICAL STORAGE DUMP: data/students.txt                     \n";
        std::cout << "===============================================================================\n";
        std::ifstream file("data/students.txt");
        if (!file.is_open()) {
            ConsoleUI::printError("Could not open 'data/students.txt'.");
            return;
        }

        std::string line;
        int lineNum = 1;
        while (std::getline(file, line)) {
            std::cout << "  [" << std::setw(2) << lineNum++ << "] " << line << "\n";
        }
        file.close();
        std::cout << "===============================================================================\n";
        std::cout << "  Direct on-disk pipe-delimited persistence verified.\n";
    }

    // ========================================================================
    // MAIN LOOP
    // ========================================================================
    void run() {
        ConsoleUI::initConsole();
        while (true) {
            ConsoleUI::printHeader();
            std::cout << "  [1] Interactive Student Registration (Live Step-by-Step Data Entry)\n";
            std::cout << "  [2] Academic Evaluation / Viva Test Presets (Automated TC-04 Demo)\n";
            std::cout << "  [3] Display All Registered Students (Formatted Tabular Roster)\n";
            std::cout << "  [4] Search & Generate Digital ID Card for Student\n";
            std::cout << "  [5] Update Existing Student Record (Contact / Course Info)\n";
            std::cout << "  [6] Soft Deactivate / Reactivate Student Profile\n";
            std::cout << "  [7] Delete Student Record (Permanent Removal)\n";
            std::cout << "  [8] Inspect Physical Storage File (data/students.txt Raw Dump)\n";
            std::cout << "  [9] Exit Working Model\n";
            std::cout << "-------------------------------------------------------------------------------\n";

            int choice = ConsoleUI::readInt("  Select Option (1-9): ");

            switch (choice) {
                case 1:
                    interactiveDataEntry();
                    ConsoleUI::pause();
                    break;
                case 2:
                    evaluationPresetsMenu();
                    break;
                case 3:
                    displayAllStudents();
                    ConsoleUI::pause();
                    break;
                case 4:
                    searchAndShowCard();
                    ConsoleUI::pause();
                    break;
                case 5:
                    updateStudentRecord();
                    ConsoleUI::pause();
                    break;
                case 6:
                    toggleStudentStatus();
                    ConsoleUI::pause();
                    break;
                case 7:
                    deleteStudentRecord();
                    ConsoleUI::pause();
                    break;
                case 8:
                    viewRawStorageFile();
                    ConsoleUI::pause();
                    break;
                case 9:
                    std::cout << "\n===============================================================================\n";
                    std::cout << "  Thank you for using the Student Record Management System Working Model!\n";
                    std::cout << "  Developed by: Shubham Gupta (45) & Swapnil Yadav (46)\n";
                    std::cout << "===============================================================================\n\n";
                    return;
                default:
                    ConsoleUI::printError("Invalid choice. Please select from 1 to 9.");
                    ConsoleUI::pause();
                    break;
            }
        }
    }
};

int main() {
    try {
        StudentDataEntryModel app;
        app.run();
    } catch (const std::exception& ex) {
        std::cerr << "\n[FATAL ERROR] " << ex.what() << "\n";
        return 1;
    }
    return 0;
}
