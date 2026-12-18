
#include <iostream>
#include <iomanip>
#include <string>
#include <limits>
#include <algorithm>
#include <cctype>

using namespace std;

struct Course {
    string name;
    string grade;
    int creditHours;
    double gradePoints;
};

class CGPACalculator {
private:
    Course courses[50];
    int numberOfCourses;
    double totalCredits;
    double totalGradePoints;

    string grades[12] = {
        "A+", "A", "A-", "B+", "B", "B-",
        "C+", "C", "C-", "D+", "D", "F"
    };

    double points[12] = {
        4.00, 4.00, 3.67, 3.33, 3.00, 2.67,
        2.33, 2.00, 1.67, 1.33, 1.00, 0.00
    };

    double getNumber(string message, double minimum,
                     double maximum) {
        double value;

        while (true) {
            cout << message;

            if (cin >> value && value >= minimum &&
                value <= maximum) {
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                return value;
            }

            cout << "Invalid input. Please try again.\n";
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
        }
    }

    string getGrade() {
        string grade;

        while (true) {
            cout << "Enter Grade: ";
            getline(cin, grade);

            transform(grade.begin(), grade.end(),
                      grade.begin(), ::toupper);

            for (int i = 0; i < 12; i++) {
                if (grade == grades[i]) {
                    return grade;
                }
            }

            cout << "Invalid grade. Available grades: ";
            for (int i = 0; i < 12; i++) {
                cout << grades[i] << " ";
            }
            cout << "\n";
        }
    }

    double calculateGradePoints(string grade) {
        for (int i = 0; i < 12; i++) {
            if (grade == grades[i]) {
                return points[i];
            }
        }

        return 0;
    }

public:
    CGPACalculator() {
        numberOfCourses = 0;
        totalCredits = 0;
        totalGradePoints = 0;
    }

    void displayHeader() {
        cout << "\n";
        cout << "====================================================\n";
        cout << "              GRADETRACK\n";
        cout << "           CGPA CALCULATOR\n";
        cout << "====================================================\n";
        cout << "       STUDENT ACADEMIC PERFORMANCE SYSTEM\n";
        cout << "====================================================\n";
    }

    void inputCourses() {
        cout << "\n--------------- COURSE INPUT ----------------\n";

        numberOfCourses = (int)getNumber(
            "Enter number of courses (1-50): ", 1, 50);

        for (int i = 0; i < numberOfCourses; i++) {
            cout << "\nCourse " << i + 1 << "\n";
            cout << "----------------------------------------------\n";

            cout << "Course Name: ";
            getline(cin, courses[i].name);

            while (courses[i].name.empty()) {
                cout << "Course name cannot be empty. Enter again: ";
                getline(cin, courses[i].name);
            }

            courses[i].grade = getGrade();

            courses[i].creditHours = (int)getNumber(
                "Credit Hours (1-6): ", 1, 6);

            courses[i].gradePoints =
                calculateGradePoints(courses[i].grade);

            totalCredits += courses[i].creditHours;

            totalGradePoints +=
                courses[i].gradePoints * courses[i].creditHours;
        }

        cout << "\nAll courses recorded successfully!\n";
    }

    double calculateGPA() {
        if (totalCredits == 0) return 0;

        return totalGradePoints / totalCredits;
    }

    void displayResults() {
        cout << "\n";
        cout << "============================================================\n";
        cout << "                  ACADEMIC RESULT REPORT\n";
        cout << "============================================================\n";

        cout << left
             << setw(5) << "No."
             << setw(23) << "Course Name"
             << setw(10) << "Grade"
             << setw(12) << "Credits"
             << "Grade Points\n";

        cout << "------------------------------------------------------------\n";

        for (int i = 0; i < numberOfCourses; i++) {
            cout << left
                 << setw(5) << i + 1
                 << setw(23) << courses[i].name.substr(0, 21)
                 << setw(10) << courses[i].grade
                 << setw(12) << courses[i].creditHours
                 << fixed << setprecision(2)
                 << courses[i].gradePoints << "\n";
        }

        cout << "------------------------------------------------------------\n";

        cout << "Total Courses: " << numberOfCourses << "\n";

        cout << "Total Credit Hours: "
             << totalCredits << "\n";

        cout << "Total Grade Points: "
             << fixed << setprecision(2)
             << totalGradePoints << "\n";

        cout << "------------------------------------------------------------\n";

        cout << "SEMESTER GPA: "
             << fixed << setprecision(2)
             << calculateGPA() << "\n";

        cout << "OVERALL CGPA: "
             << fixed << setprecision(2)
             << calculateGPA() << "\n";

        cout << "============================================================\n";
        cout << "             END OF ACADEMIC REPORT\n";
        cout << "============================================================\n";
    }
};

int main() {
    CGPACalculator calculator;

    calculator.displayHeader();

    calculator.inputCourses();

    calculator.displayResults();

    cout << "\nThank you for using GradeTrack!\n";

    return 0;
}
