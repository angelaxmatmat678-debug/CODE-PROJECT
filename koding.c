#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include "header.h"


typedef enum {
    MENU_ENROLL = 1,
    MENU_SEARCH,
    MENU_UPDATE,
    MENU_WITHDRAW,
    MENU_FORGOT,
    MENU_ADMIN,
    MENU_EXIT
} MainChoice;

typedef enum {
    UPDATE_AGE = 1,
    UPDATE_YEAR,
    UPDATE_SUBJECTS,
    UPDATE_CANCEL
} UpdateChoice;

typedef enum {
    ADMIN_VIEW = 1,
    ADMIN_STATS,
    ADMIN_BACK
} AdminChoice;

// [TOPIC 5 - STRUCT] Student has 8 fields 
typedef struct {
    int id;
    char name[NAME_SIZE];
    int age;
    char course[COURSE_SIZE];
    int year;
    float gwa;
    int subjects;
    int total;
} Student;


static Student *students = NULL;  
static int capacity = 0;


static int studentsTruncated = 0;


void enrollStudent(void);
void searchMyInformation(void);
void updateMyInformation(void);
void withdrawEnrollment(void);
void forgotStudentID(void);
void adminMenu(void);
void viewAllStudents(void);
void showStatistics(void);
int  studentExists(const char name[]);

static int  ensureCapacity(int needed);
static int  loadStudents(void);
static int  saveStudents(int count);
static void writeRecord(FILE *fp, const Student *s);
static void printStudent(const Student *s);
static int  findById(int count, int id);
static int  generateStudentID(void);
static int  idExists(int id);

static void readLine(char *buf, size_t size);
static int readInt(const char *prompt, int min, int max);
static float readFloat(const char *prompt, float min, float max);
static void readName(const char *prompt, char *name, size_t size);
static int sameName(const char *a, const char *b);



int main(void) {
    int choice;

    srand((unsigned int)time(NULL));   /* [TOPIC 6 - LIBRARY] srand + time: seed the random generator once */

    /* [TOPIC 7 - DMA] the array size is decided by user input */
    capacity = readInt("Enter the number of student records to prepare memory for [1-1000]: ",
    1, 1000);
    students = (Student *)calloc((size_t)capacity, sizeof(Student));   /* [TOPIC 7 - DMA] calloc() */
    if (students == NULL) {
        printf("Not enough memory to start the system.\n");
        return 1;
    }

    do {
        printf("\n====================================\n");
        printf("       STUDENT ENROLLMENT SYSTEM\n");
        printf("====================================\n");

        printf("[1] Enroll Student\n");
        printf("[2] Search My Information\n");
        printf("[3] Update My Information\n");
        printf("[4] Withdraw Enrollment\n");
        printf("[5] Forgot My Student ID\n");
        printf("[6] Admin Menu\n");
        printf("[7] Exit\n");

        choice = readInt("\nEnter your choice: ", 1, 7);

        /* [SWITCH] main menu */
        switch (choice) {
            case MENU_ENROLL:
                enrollStudent();
                break;
            case MENU_SEARCH:
                searchMyInformation();
                break;
            case MENU_UPDATE:
                updateMyInformation();
                break;
            case MENU_WITHDRAW:
                withdrawEnrollment();
                break;
            case MENU_FORGOT:
                forgotStudentID();
                break;
            case MENU_ADMIN:
                adminMenu();
                break;
            case MENU_EXIT:
                printf("\nThank you for using the system!\n");
                break;
            default:
                printf("\nInvalid choice.\n");
                break;
        }

    } while (choice != MENU_EXIT);

    free(students);   /* [TOPIC 7 - DMA] free() releases the array before the program ends */
    students = NULL;
    capacity = 0;

    return 0;
}

/* ---------- ENROLL STUDENT ---------- */
void enrollStudent(void) {
    Student s;
    int courseChoice, i;

    memset(&s, 0, sizeof(s));

    printf("\n===== STUDENT ENROLLMENT =====\n");

    readName("Enter your full name: ", s.name, sizeof(s.name));

    if (studentExists(s.name)) {
        printf("\n====================================\n");
        printf("          ALREADY ENROLLED!\n");
        printf("====================================\n");
        printf("Student Name: %s\n", s.name);
        printf("You are already enrolled in the system.\n");
        printf("You cannot enroll again using the same name.\n");
        printf("If you forgot your Student ID, use option [5] in the main menu.\n");
        return;
    }

    s.age = readInt("Enter your age: ", 16, 100);

    printf("\nAvailable Courses:\n");
    /* [TOPIC 1 - ARRAYS] traversal of the courses[] array */
    for (i = 0; i < NUM_COURSES; i++) {
        printf("[%d] %s\n", i + 1, courses[i]);
    }
    courseChoice = readInt("Enter your choice: ", 1, NUM_COURSES);
    snprintf(s.course, sizeof(s.course), "%s", courses[courseChoice - 1]);

    s.year = readInt("Enter year level [1-4]: ", 1, 4);

    s.gwa = readFloat("Enter GWA (General Weighted Average): ", 0.0f, 100.0f);

    if (s.gwa < MIN_GWA) {
        printf("\nSorry! You are not qualified to enroll.\n");
        printf("Your GWA must be %.0f or above.\n", MIN_GWA);
        return;
    }

    s.subjects = readInt("Enter number of subjects [1-12]: ", 1, 12);
    s.total = s.subjects * FEE_PER_SUBJECT;
    s.id = generateStudentID();

    {
        FILE *fp = fopen(FILE_PATH, "a");   /* [TOPIC 8 - FILE HANDLING] open file in append mode */
        if (fp == NULL) {
            printf("Error opening the file!\n");
            return;
        }
        writeRecord(fp, &s);
        fclose(fp);
    }

    printf("\n===== ENROLLMENT INFORMATION =====\n");
    printStudent(&s);

    printf("\nStudent information saved successfully!\n");
    printf("IMPORTANT: Keep your Student ID (%07d).\n", s.id);
    printf("You need it to view, update, or withdraw your enrollment.\n");
}

/* ---------- SEARCH MY INFORMATION (by Student ID) ---------- */
void searchMyInformation(void) {
    int count, id, idx;

    printf("\n===== SEARCH MY INFORMATION =====\n");

    id = readInt("Enter your 7-digit Student ID: ", 1000000, 9999999);

    count = loadStudents();
    idx = findById(count, id);

    if (idx < 0) {
        printf("\nStudent information not found!\n");
        printf("Please check your Student ID and try again.\n");
        return;
    }

    printf("\n===== STUDENT INFORMATION FOUND =====\n");
    printStudent(&students[idx]);
}

/* ---------- UPDATE MY INFORMATION ---------- */
void updateMyInformation(void) {
    int count, id, idx, choice;

    printf("\n===== UPDATE MY INFORMATION =====\n");

    id = readInt("Enter your 7-digit Student ID: ", 1000000, 9999999);

    count = loadStudents();

    if (studentsTruncated) {
        printf("\nThe record file is larger than this program can safely edit.\n");
        printf("Update cancelled to avoid losing records. Contact the administrator.\n");
        return;
    }

    idx = findById(count, id);

    if (idx < 0) {
        printf("\nStudent information not found!\n");
        printf("Please check your Student ID and try again.\n");
        return;
    }

    printf("\n===== CURRENT INFORMATION =====\n");
    printStudent(&students[idx]);

    printf("\nWhat do you want to update?\n");
    printf("[1] Age\n");
    printf("[2] Year Level\n");
    printf("[3] Number of Subjects (tuition will be recalculated)\n");
    printf("[4] Cancel\n");

    choice = readInt("Enter your choice: ", 1, 4);

    /* [SWITCH] update menu */
    switch (choice) {
        case UPDATE_AGE:
            students[idx].age = readInt("Enter new age: ", 16, 100);
            break;
        case UPDATE_YEAR:
            students[idx].year = readInt("Enter new year level [1-4]: ", 1, 4);
            break;
        case UPDATE_SUBJECTS:
            students[idx].subjects = readInt("Enter new number of subjects [1-12]: ", 1, 12);
            students[idx].total = students[idx].subjects * FEE_PER_SUBJECT;
            break;
        case UPDATE_CANCEL:
        default:
            printf("\nUpdate cancelled.\n");
            return;
    }

    if (!saveStudents(count)) {
        printf("Error saving the file!\n");
        return;
    }

    printf("\n===== UPDATED INFORMATION =====\n");
    printStudent(&students[idx]);
    printf("\nInformation updated successfully!\n");
}

/* ---------- WITHDRAW ENROLLMENT ---------- */
void withdrawEnrollment(void) {
    int count, id, idx, choice, i;

    printf("\n===== WITHDRAW ENROLLMENT =====\n");

    id = readInt("Enter your 7-digit Student ID: ", 1000000, 9999999);

    count = loadStudents();

    if (studentsTruncated) {
        printf("\nThe record file is larger than this program can safely edit.\n");
        printf("Withdrawal cancelled to avoid losing records. Contact the administrator.\n");
        return;
    }

    idx = findById(count, id);

    if (idx < 0) {
        printf("\nStudent information not found!\n");
        printf("Please check your Student ID and try again.\n");
        return;
    }

    printf("\n===== RECORD TO BE REMOVED =====\n");
    printStudent(&students[idx]);

    printf("\nAre you sure you want to withdraw?\n");
    printf("[1] Yes, withdraw my enrollment\n");
    printf("[2] No, go back\n");
    choice = readInt("Enter your choice: ", 1, 2);

    /* [SWITCH] withdraw confirmation */
    switch (choice) {
        case 1:
            break;              /* continue with the withdrawal below */
        case 2:
        default:
            printf("\nWithdrawal cancelled.\n");
            return;
    }

    /* [TOPIC 1 - ARRAYS] shift elements left to delete one record from the array */
    for (i = idx; i < count - 1; i++) {
        students[i] = students[i + 1];
    }
    count--;

    if (!saveStudents(count)) {
        printf("Error saving the file!\n");
        return;
    }

    printf("\nYour enrollment has been withdrawn successfully.\n");
}

/* ---------- FORGOT MY STUDENT ID ---------- */
void forgotStudentID(void) {
    char name[NAME_SIZE];
    int age, count, i;

    printf("\n===== FORGOT MY STUDENT ID =====\n");

    readName("Enter your full name: ", name, sizeof(name));
    age = readInt("Enter your age: ", 16, 100);

    count = loadStudents();

    /* [TOPIC 1 - ARRAYS] traversal/search of students[] */
    for (i = 0; i < count; i++) {
        if (sameName(name, students[i].name) && students[i].age == age) {
            printf("\nIdentity verified.\n");
            printf("Your Student ID is: %07d\n", students[i].id);
            printf("Please keep it safe.\n");
            return;
        }
    }

    printf("\nNo matching record found.\n");
    printf("Check that your name and age are correct.\n");
}

/* ---------- ADMIN MENU ---------- */
void adminMenu(void) {
    char password[64];
    int attempts = 0, granted = 0, choice;

    printf("\n===== ADMIN LOGIN =====\n");

    while (attempts < 3) {
        printf("Enter admin password: ");
        readLine(password, sizeof(password));

        if (strcmp(password, ADMIN_PASSWORD) == 0) {   /* [TOPIC 2 - STRINGS] strcmp from string.h */
            granted = 1;
            break;
        }
        attempts++;
        printf("Wrong password. Attempts left: %d\n", 3 - attempts);
    }

    if (!granted) {
        printf("\nAccess denied.\n");
        return;
    }

    do {
        printf("\n====================================\n");
        printf("             ADMIN MENU\n");
        printf("====================================\n");
        printf("[1] View All Students\n");
        printf("[2] Statistics\n");
        printf("[3] Back to Main Menu\n");

        choice = readInt("\nEnter your choice: ", 1, 3);

        /* [SWITCH] admin menu */
        switch (choice) {
            case ADMIN_VIEW:
                viewAllStudents();
                break;
            case ADMIN_STATS:
                showStatistics();
                break;
            case ADMIN_BACK:
                break;
            default:
                printf("\nInvalid choice.\n");
                break;
        }
    } while (choice != ADMIN_BACK);
}

/* ---------- VIEW ALL STUDENTS (admin) ---------- */
void viewAllStudents(void) {
    FILE *fp;
    char line[LINE_SIZE];
    int hasRecords = 0;

    fp = fopen(FILE_PATH, "r");
    if (fp == NULL) {
        printf("\nNo student records found.\n");
        return;
    }

    while (fgets(line, sizeof(line), fp) != NULL) {
        if (!hasRecords) {
            printf("\n===== ALL ENROLLED STUDENTS =====\n");
            hasRecords = 1;
        }
        printf("%s", line);
    }

    if (!hasRecords) {
        printf("\nNo student records found.\n");
    }

    fclose(fp);
}

/* ---------- STATISTICS (admin) ---------- */
void showStatistics(void) {
    int count, i, c, perCourse;
    float totalGwa = 0.0f;

    count = loadStudents();

    if (count == 0) {
        printf("\nNo student records found.\n");
        return;
    }

    for (i = 0; i < count; i++) {
        totalGwa += students[i].gwa;
    }

    printf("\n===== STATISTICS =====\n");
    printf("Total Students Enrolled: %d\n", count);
    printf("Average GWA: %.2f\n", totalGwa / count);

    if (studentsTruncated) {
        printf("(Note: the file has more records than the program could load; "
               "these figures cover the first %d only.)\n", count);
    }

    printf("\nStudents per Course:\n");
    for (c = 0; c < NUM_COURSES; c++) {
        perCourse = 0;
        for (i = 0; i < count; i++) {
            if (strcmp(students[i].course, courses[c]) == 0) {
                perCourse++;
            }
        }
        printf("%s: %d\n", courses[c], perCourse);
    }
}

/* ---------- CHECK IF STUDENT ALREADY EXISTS ---------- */
int studentExists(const char name[]) {
    FILE *fp;
    char line[LINE_SIZE];
    char storedName[NAME_SIZE];

    fp = fopen(FILE_PATH, "r");
    if (fp == NULL) {
        return 0;
    }

    while (fgets(line, sizeof(line), fp) != NULL) {

        if (strncmp(line, "Student Name: ", 14) == 0) {

            snprintf(storedName, sizeof(storedName), "%s", line + 14);
            storedName[strcspn(storedName, "\n")] = '\0';

            if (sameName(name, storedName)) {
                fclose(fp);
                return 1;
            }
        }
    }

    fclose(fp);
    return 0;
}

/* ---------- MEMORY HELPER ---------- */

/* Makes sure the students array can hold at least `needed` records.
   Doubles the size with realloc() when it is full. Returns 1 on success,
   0 if the system is out of memory (the old array stays valid). */
static int ensureCapacity(int needed) {
    Student *bigger;
    int newCap;

    if (needed <= capacity) {
        return 1;
    }

    newCap = capacity * 2;
    if (newCap < needed) {
        newCap = needed;
    }

    bigger = (Student *)realloc(students, (size_t)newCap * sizeof(Student));   /* [TOPIC 7 - DMA] realloc() grows the array */
    if (bigger == NULL) {
        return 0;
    }

    students = bigger;
    capacity = newCap;
    return 1;
}

/* ---------- FILE HELPERS ---------- */

/* Reads every record from the file into the students array. Returns the count.
   Grows the array when needed. Sets studentsTruncated if memory ran out
   before every record in the file could be loaded. */
/* [TOPIC 8 - FILE HANDLING] fopen/fgets/fclose read the file back into the array of structs */
static int loadStudents(void) {
    FILE *fp;
    char line[LINE_SIZE];
    Student cur;
    int count = 0, started = 0;

    studentsTruncated = 0;

    fp = fopen(FILE_PATH, "r");
    if (fp == NULL) {
        return 0;
    }

    memset(&cur, 0, sizeof(cur));

    while (fgets(line, sizeof(line), fp) != NULL) {
        line[strcspn(line, "\n")] = '\0';

        if (strncmp(line, "Student ID: ", 12) == 0) {
            memset(&cur, 0, sizeof(cur));
            sscanf(line + 12, "%d", &cur.id);   /* [TOPIC 4 - POINTER] pointer arithmetic: line + 12 skips the label text */
            started = 1;
        }
        else if (!started) {
            continue;
        }
        else if (strncmp(line, "Student Name: ", 14) == 0) {
            snprintf(cur.name, sizeof(cur.name), "%s", line + 14);
        }
        else if (strncmp(line, "Age: ", 5) == 0) {
            sscanf(line + 5, "%d", &cur.age);
        }
        else if (strncmp(line, "Course: ", 8) == 0) {
            snprintf(cur.course, sizeof(cur.course), "%s", line + 8);
        }
        else if (strncmp(line, "Year Level: ", 12) == 0) {
            sscanf(line + 12, "%d", &cur.year);
        }
        else if (strncmp(line, "GWA: ", 5) == 0) {
            sscanf(line + 5, "%f", &cur.gwa);
        }
        else if (strncmp(line, "Number of Subjects: ", 20) == 0) {
            sscanf(line + 20, "%d", &cur.subjects);
        }
        else if (strncmp(line, "Total Tuition Fee: PHP ", 23) == 0) {
            sscanf(line + 23, "%d", &cur.total);
        }
        else if (strncmp(line, "Enrollment Status:", 18) == 0) {
            if (ensureCapacity(count + 1)) {
                students[count++] = cur;
            }
            else {
                studentsTruncated = 1;
            }
            started = 0;
        }
    }

    fclose(fp);
    return count;
}

/* Rewrites the whole file from the students array. Returns 1 on success.
   Writes to a temporary file first, so a failure or crash while writing
   never destroys the existing records. */
/* [TOPIC 8 - FILE HANDLING] fopen/fprintf/fclose: writes all records to a temp file, then renames it */
static int saveStudents(int count) {
    FILE *fp;
    int i, ok;
    const char *tmpPath = FILE_PATH ".tmp";

    fp = fopen(tmpPath, "w");
    if (fp == NULL) {
        return 0;
    }

    for (i = 0; i < count; i++) {
        writeRecord(fp, &students[i]);
    }

    ok = (ferror(fp) == 0);
    if (fclose(fp) != 0) {
        ok = 0;
    }

    if (!ok) {
        remove(tmpPath);
        return 0;
    }

    /* rename() replaces the target on Linux/macOS but fails on Windows if
       it already exists, so fall back to remove-then-rename. */
    if (rename(tmpPath, FILE_PATH) != 0) {
        remove(FILE_PATH);
        if (rename(tmpPath, FILE_PATH) != 0) {
            return 0;   /* the complete data is still in the .tmp file */
        }
    }

    return 1;
}

/* Writes one student record in the file format. */
/* [TOPIC 8 - FILE HANDLING] fprintf; [TOPIC 4 - POINTER] fields read with -> */
static void writeRecord(FILE *fp, const Student *s) {
    fprintf(fp, "====================================\n");
    fprintf(fp, "Student ID: %07d\n", s->id);
    fprintf(fp, "Student Name: %s\n", s->name);
    fprintf(fp, "Age: %d\n", s->age);
    fprintf(fp, "Course: %s\n", s->course);
    fprintf(fp, "Year Level: %d\n", s->year);
    fprintf(fp, "GWA: %.2f\n", s->gwa);
    fprintf(fp, "Number of Subjects: %d\n", s->subjects);
    fprintf(fp, "Total Tuition Fee: PHP %d\n", s->total);
    fprintf(fp, "Enrollment Status: Enrolled\n");
}

/* Prints one student record on screen. */
static void printStudent(const Student *s) {
    printf("Student ID: %07d\n", s->id);
    printf("Student Name: %s\n", s->name);
    printf("Age: %d years old\n", s->age);
    printf("Course: %s\n", s->course);
    printf("Year Level: %d\n", s->year);
    printf("GWA: %.2f\n", s->gwa);
    printf("Number of Subjects: %d\n", s->subjects);
    printf("Total Tuition Fee: PHP %d\n", s->total);
    printf("Enrollment Status: Enrolled\n");
}

/* Returns the index of the student with this ID, or -1 if not found. */
/* [TOPIC 1 - ARRAYS] linear search through students[] (array of structs) */
static int findById(int count, int id) {
    int i;
    for (i = 0; i < count; i++) {
        if (students[i].id == id) {
            return i;
        }
    }
    return -1;
}

/* ---------- STUDENT ID HELPERS ---------- */

/* Returns a random 7-digit ID (1000000-9999999) that is not used yet. */
static int generateStudentID(void) {
    int id;
    do {
        /* rand() can be as small as 32767 on Windows, so combine two calls */
        id = 1000000 + (int)(((long)rand() * 32768L + rand()) % 9000000L);   /* [TOPIC 6 - LIBRARY] rand() from stdlib.h */
    } while (idExists(id));
    return id;
}

/* Checks the file to see if this ID is already taken. */
static int idExists(int id) {
    FILE *fp;
    char line[LINE_SIZE];
    int storedId;

    fp = fopen(FILE_PATH, "r");
    if (fp == NULL) {
        return 0;
    }

    while (fgets(line, sizeof(line), fp) != NULL) {
        if (strncmp(line, "Student ID: ", 12) == 0) {
            if (sscanf(line + 12, "%d", &storedId) == 1 && storedId == id) {
                fclose(fp);
                return 1;
            }
        }
    }

    fclose(fp);
    return 0;
}

/* ---------- Input helpers ---------- */

/* Reads one line and removes the newline. If the line was longer than the
   buffer, the rest of it is discarded so it can't leak into the next prompt.
   Exits cleanly if input ends. */
/* [TOPIC 3 - FUNC + ARRAY] buf is a char array passed in and modified */
static void readLine(char *buf, size_t size) {
    size_t len;
    int c;

    if (fgets(buf, (int)size, stdin) == NULL) {
        printf("\nInput closed. Exiting.\n");
        free(students);     /* [TOPIC 7 - DMA] free() before exit; safe even if still NULL */
        exit(0);
    }

    len = strlen(buf);   /* [TOPIC 2 - STRINGS] strlen */
    if (len > 0 && buf[len - 1] == '\n') {
        buf[len - 1] = '\0';
    }
    else {
        /* no newline found: the line was too long, drain the remainder */
        while ((c = getchar()) != '\n' && c != EOF) {
            /* discard */
        }
    }
}

/* Asks until the user types a whole number between min and max. */
static int readInt(const char *prompt, int min, int max) {
    char line[LINE_SIZE];
    int value;
    char extra;

    while (1) {
        printf("%s", prompt);
        readLine(line, sizeof(line));

        if (sscanf(line, "%d %c", &value, &extra) == 1 &&
            value >= min && value <= max) {
            return value;
        }
        printf("Invalid input. Enter a number from %d to %d.\n", min, max);
    }
}

/* Asks until the user types a number between min and max (decimals allowed). */
static float readFloat(const char *prompt, float min, float max) {
    char line[LINE_SIZE];
    float value;
    char extra;

    while (1) {
        printf("%s", prompt);
        readLine(line, sizeof(line));

        if (sscanf(line, "%f %c", &value, &extra) == 1 &&
            value >= min && value <= max) {
            return value;
        }
        printf("Invalid input. Enter a number from %.0f to %.0f.\n", min, max);
    }
}

/* Asks until the user types a non-empty name. */
/* [TOPIC 3 - FUNC + ARRAY] receives the name[] array and fills it; the caller sees the change */
static void readName(const char *prompt, char *name, size_t size) {
    while (1) {
        printf("%s", prompt);
        readLine(name, size);
        if (name[0] != '\0') {
            return;
        }
        printf("Name cannot be empty.\n");
    }
}

/* Case-insensitive comparison: "Juan Cruz" matches "juan cruz". */
/* [TOPIC 2 - STRINGS] manual string comparison; [TOPIC 4 - POINTER] a++ / b++ pointer arithmetic; [TOPIC 6] tolower */
static int sameName(const char *a, const char *b) {
    while (*a && *b) {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) {
            return 0;
        }
        a++;
        b++;
    }
    return *a == '\0' && *b == '\0';
}
