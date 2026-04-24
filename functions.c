#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_DAYS 5
#define MAX_SLOTS 5
#define MAX_FACULTY 100
#define MAX_DIVISIONS 14
#define MAX_DAYS 5
#define MAX_SLOTS 5

struct SubjectRequirement {
    int division_id;
    char subject[50];
    int faculty_id;
    int required_hours;
    int assigned_hours;
};

struct Faculty {
    int id;
    char name[50];
    char username[30];
    char password[30];
    int max_hours_per_week;
    int current_hours;
};
struct Lecture {
    int faculty_id;
    char subject[50];
    char division[10];
    int day;
    int slot;
};



int logged_in_faculty_id = -1;

void mainMenu();
void login();
void facultyDashboard();
void viewSchedule();
void reportAbsence();
void allocateSubstitute(int day, int slot, int absent_faculty, char subject[]);
void adminDashboard();
void addFaculty();
void addRequirement();
void generateTimetable();
void resetFacultyLoads();
void importFacultyCSV();
void importRequirementCSV();


int main() {
    mainMenu();
    return 0;
}

void mainMenu() {
    int choice;
    printf("\n1. Login\n2. Exit\n");
    scanf("%d", &choice);

    if(choice == 1) login();
    else exit(0);
}
void login() {
    char username[30], password[30];

    printf("\nUsername: ");
    scanf("%s", username);

    printf("Password: ");
    scanf("%s", password);

    // Admin Login
    if(strcmp(username, "admin") == 0 && strcmp(password, "admin123") == 0) {
        adminDashboard();
        return;
    }

    // Faculty Login
    FILE *fp = fopen("faculty.dat", "rb");
    if(fp == NULL) {
        printf("No faculty data found.\n");
        mainMenu();
        return;
    }

    struct Faculty f;
    while(fread(&f, sizeof(f), 1, fp)) {
        if(strcmp(f.username, username) == 0 &&
           strcmp(f.password, password) == 0) {

            logged_in_faculty_id = f.id;
            fclose(fp);
            facultyDashboard();
            return;
        }
    }

    fclose(fp);
    printf("Invalid credentials.\n");
    mainMenu();
}


void adminDashboard() {
    int choice;

    printf("\n--- ADMIN DASHBOARD ---\n");
    printf("1. Add Faculty\n");
    printf("2. Add Subject Requirement\n");
    printf("3. Generate Timetable\n");
    printf("4. Import Faculty from CSV\n");
    printf("5. Import Requirements from CSV\n");
    printf("6. Logout\n");

    scanf("%d", &choice);

    if(choice == 1)
    addFaculty();
else if(choice == 2)
    addRequirement();
else if(choice == 3)
    generateTimetable();
else if(choice == 4)
    importFacultyCSV();
else if(choice == 5)
    importRequirementCSV();
else
    mainMenu();

}

void addFaculty() {
    FILE *fp = fopen("faculty.dat", "rb");
    struct Faculty f, temp;

    printf("Enter ID: ");
    scanf("%d", &f.id);

    // Check duplicate ID
    while(fp && fread(&temp, sizeof(temp), 1, fp)) {
        if(temp.id == f.id) {
            printf("Error: Faculty ID already exists.\n");
            fclose(fp);
            adminDashboard();
            return;
        }
    }

    if(fp) fclose(fp);

    printf("Enter Name: ");
    scanf("%s", f.name);

    printf("Enter Username: ");
    scanf("%s", f.username);

    // Check duplicate username
    fp = fopen("faculty.dat", "rb");
    while(fp && fread(&temp, sizeof(temp), 1, fp)) {
        if(strcmp(temp.username, f.username) == 0) {
            printf("Error: Username already exists.\n");
            fclose(fp);
            adminDashboard();
            return;
        }
    }

    if(fp) fclose(fp);

    printf("Enter Password: ");
    scanf("%s", f.password);

    printf("Enter Max Weekly Hours: ");
    scanf("%d", &f.max_hours_per_week);

    f.current_hours = 0;

    fp = fopen("faculty.dat", "ab");
    fwrite(&f, sizeof(f), 1, fp);
    fclose(fp);

    printf("Faculty Added Successfully.\n");
    adminDashboard();
}

void addRequirement()  {

    struct SubjectRequirement r;

    printf("Enter Division ID (1-14): ");
    scanf("%d", &r.division_id);

    if(r.division_id < 1 || r.division_id > MAX_DIVISIONS) {
        printf("Invalid Division ID.\n");
        adminDashboard();
        return;
    }

    printf("Enter Subject Name: ");
    scanf("%s", r.subject);

    printf("Enter Faculty ID: ");
    scanf("%d", &r.faculty_id);

    // Check if faculty exists
    FILE *fac_fp = fopen("faculty.dat", "rb");
    struct Faculty f;
    int faculty_found = 0;

    while(fread(&f, sizeof(f), 1, fac_fp)) {
        if(f.id == r.faculty_id) {
            faculty_found = 1;
            break;
        }
    }

    fclose(fac_fp);

    if(!faculty_found) {
        printf("Faculty ID does not exist.\n");
        adminDashboard();
        return;
    }

    printf("Enter Required Weekly Hours: ");
    scanf("%d", &r.required_hours);

    if(r.required_hours <= 0 || r.required_hours > MAX_DAYS * MAX_SLOTS) {
        printf("Invalid Required Hours.\n");
        adminDashboard();
        return;
    }

    r.assigned_hours = 0;

    FILE *fp = fopen("requirements.dat", "ab");
    fwrite(&r, sizeof(r), 1, fp);
    fclose(fp);

    printf("Requirement Added Successfully.\n");
    adminDashboard();
}

void resetFacultyLoads() 
{

    FILE *fp = fopen("faculty.dat", "rb+");

    if(fp == NULL) {
        printf("No faculty data found.\n");
        return;
    }

    struct Faculty f;

    while(fread(&f, sizeof(f), 1, fp)) {

        f.current_hours = 0;

        fseek(fp, -sizeof(f), SEEK_CUR);
        fwrite(&f, sizeof(f), 1, fp);
    }

    fclose(fp);

    printf("Faculty workloads reset successfully.\n");
}

void generateTimetable() {
   // Clear old timetable
    remove("timetable.dat");

    // Reset faculty workloads
    resetFacultyLoads();

    FILE *req_fp = fopen("requirements.dat", "rb");
    if(req_fp == NULL) {
        printf("No requirements found.\n");
        adminDashboard();
        return;
    }

    struct SubjectRequirement r;

    while(fread(&r, sizeof(r), 1, req_fp)) {

        int hours_assigned = 0;

        // Try to assign required_hours times
        for(int attempt = 0; attempt < r.required_hours; attempt++) {

            int placed = 0;

            for(int day = 1; day <= MAX_DAYS && !placed; day++) {

                for(int slot = 1; slot <= MAX_SLOTS && !placed; slot++) {

                    int conflict = 0;

                    // Check timetable conflicts
                    FILE *check_fp = fopen("timetable.dat", "rb");
                    struct Lecture temp;

                    while(check_fp && fread(&temp, sizeof(temp), 1, check_fp)) {

                        // Division slot conflict
                        if(temp.day == day &&
                           temp.slot == slot &&
                           atoi(temp.division) == r.division_id) {
                            conflict = 1;
                            break;
                        }

                        // Faculty slot conflict
                        if(temp.day == day &&
                           temp.slot == slot &&
                           temp.faculty_id == r.faculty_id) {
                            conflict = 1;
                            break;
                        }

                        // Same faculty + same subject + same division twice in one day
                        if(temp.day == day &&
                           temp.faculty_id == r.faculty_id &&
                           strcmp(temp.subject, r.subject) == 0 &&
                           atoi(temp.division) == r.division_id) {
                            conflict = 1;
                            break;
                        }
                    }

                    if(check_fp) fclose(check_fp);

                    if(conflict)
                        continue;

                    // Check faculty workload
                    FILE *fac_fp = fopen("faculty.dat", "rb+");
                    struct Faculty f;
                    int can_assign = 0;

                    while(fread(&f, sizeof(f), 1, fac_fp)) {
                        if(f.id == r.faculty_id) {

                            if(f.current_hours < f.max_hours_per_week) {
                                can_assign = 1;

                                // Update workload
                                f.current_hours++;
                                fseek(fac_fp, -sizeof(f), SEEK_CUR);
                                fwrite(&f, sizeof(f), 1, fac_fp);
                            }

                            break;
                        }
                    }

                    fclose(fac_fp);

                    if(!can_assign)
                        continue;

                    // Place lecture
                    struct Lecture lec;
                    lec.faculty_id = r.faculty_id;
                    lec.day = day;
                    lec.slot = slot;
                    sprintf(lec.division, "%d", r.division_id);
                    strcpy(lec.subject, r.subject);

                    FILE *tt_fp = fopen("timetable.dat", "ab");
                    fwrite(&lec, sizeof(lec), 1, tt_fp);
                    fclose(tt_fp);

                    hours_assigned++;
                    placed = 1;
                }
            }

            if(!placed) {
                printf("Could not fully schedule %s for division %d\n",
                       r.subject, r.division_id);
                break;
            }
        }
    }

    fclose(req_fp);

    printf("Timetable Generated Successfully.\n");
    adminDashboard();

}


void facultyDashboard() {
    int choice;
    printf("\n--- FACULTY DASHBOARD ---\n");
    printf("1. View Schedule\n");
    printf("2. Report Absence\n");
    printf("3. Logout\n");
    scanf("%d", &choice);

    if(choice == 1) viewSchedule();
    else if(choice == 2) reportAbsence();
    else mainMenu();
}

void viewSchedule() {
    FILE *fp = fopen("timetable.dat", "rb");

    if(fp == NULL) {
        printf("No timetable assigned yet.\n");
        facultyDashboard();
        return;
    }

    struct Lecture lec;
    int found = 0;

    printf("\n--- YOUR SCHEDULE ---\n");

    while(fread(&lec, sizeof(lec), 1, fp)) {
        if(lec.faculty_id == logged_in_faculty_id) {
            printf("Day %d | Slot %d | Subject: %s | Division: %s\n",
                   lec.day, lec.slot, lec.subject, lec.division);
            found = 1;
        }
    }

    if(!found)
        printf("No lectures assigned.\n");

    fclose(fp);
    facultyDashboard();
}

void reportAbsence() {
    int day, slot;

    printf("Enter Day (1-5): ");
    scanf("%d", &day);

    printf("Enter Slot (1-6): ");
    scanf("%d", &slot);

    FILE *fp = fopen("timetable.dat", "rb+");

    if(fp == NULL) {
        printf("No timetable data available.\n");
        facultyDashboard();
        return;
    }

    struct Lecture lec;
    int found = 0;

    while(fread(&lec, sizeof(lec), 1, fp)) {
        if(lec.faculty_id == logged_in_faculty_id &&
           lec.day == day &&
           lec.slot == slot) {

            found = 1;
            fclose(fp);
            FILE *fac_fp = fopen("faculty.dat", "rb+");
struct Faculty f;

while(fread(&f, sizeof(f), 1, fac_fp)) {
    if(f.id == logged_in_faculty_id) {
        if(f.current_hours > 0)
            f.current_hours--;

        fseek(fac_fp, -sizeof(f), SEEK_CUR);
        fwrite(&f, sizeof(f), 1, fac_fp);
        break;
    }
}
fclose(fac_fp);
            allocateSubstitute(day, slot, logged_in_faculty_id, lec.subject);
            facultyDashboard();
            return;
        }
    }

    fclose(fp);

    if(!found)
        printf("No lecture found in that slot.\n");

    facultyDashboard();
}
void allocateSubstitute(int day, int slot, int absent_faculty, char subject[]) 
{

    FILE *fac_fp = fopen("faculty.dat", "rb+");
    FILE *tt_fp = fopen("timetable.dat", "rb+");

    if(fac_fp == NULL || tt_fp == NULL) {
        printf("System error: Data file missing.\n");
        return;
    }

    struct Faculty f;
    struct Faculty best_candidate;
    int found_candidate = 0;
    int min_load = 9999;

    // SEARCH SUBSTITUTE
    while(fread(&f, sizeof(f), 1, fac_fp)) {

        if(f.id == absent_faculty)
            continue;

        if(f.current_hours >= f.max_hours_per_week)
            continue;

        // Check if faculty is free in that slot
        rewind(tt_fp);
        struct Lecture lec_check;
        int busy = 0;

        while(fread(&lec_check, sizeof(lec_check), 1, tt_fp)) {
            if(lec_check.faculty_id == f.id &&
               lec_check.day == day &&
               lec_check.slot == slot) {
                busy = 1;
                break;
            }
        }

        if(!busy && f.current_hours < min_load) {
            min_load = f.current_hours;
            best_candidate = f;
            found_candidate = 1;
        }
    }

    if(!found_candidate) {
        printf("No substitute available.\n");
        fclose(fac_fp);
        fclose(tt_fp);
        return;
    }

    // UPDATE TIMETABLE (replace faculty)
    rewind(tt_fp);
    struct Lecture lec_update;

    while(fread(&lec_update, sizeof(lec_update), 1, tt_fp)) {
        if(lec_update.faculty_id == absent_faculty &&
           lec_update.day == day &&
           lec_update.slot == slot) {

            lec_update.faculty_id = best_candidate.id;

            fseek(tt_fp, -sizeof(lec_update), SEEK_CUR);
            fwrite(&lec_update, sizeof(lec_update), 1, tt_fp);
            break;
        }
    }

    // UPDATE SUBSTITUTE LOAD
    rewind(fac_fp);
    while(fread(&f, sizeof(f), 1, fac_fp)) {
        if(f.id == best_candidate.id) {
            f.current_hours++;
            fseek(fac_fp, -sizeof(f), SEEK_CUR);
            fwrite(&f, sizeof(f), 1, fac_fp);
            break;
        }
    }

    printf("Substitute Assigned Successfully (Faculty ID: %d)\n", best_candidate.id);

    fclose(fac_fp);
    fclose(tt_fp);
    
}
void importFacultyCSV() {

    FILE *csv = fopen("faculty.csv", "r");
    if(csv == NULL) {
        printf("faculty.csv not found.\n");
        adminDashboard();
        return;
    }

    FILE *dat = fopen("faculty.dat", "ab");
    if(dat == NULL) {
        printf("Error opening faculty.dat\n");
        fclose(csv);
        adminDashboard();
        return;
    }

    char line[200];

    // Skip header row
    fgets(line, sizeof(line), csv);

    while(fgets(line, sizeof(line), csv)) {

    struct Faculty f;
    char *token;

    token = strtok(line, ",");
    if(token == NULL) continue;
    f.id = atoi(token);

    token = strtok(NULL, ",");
    if(token == NULL) continue;
    token[strcspn(token, "\n")] = 0;
    strcpy(f.name, token);

    token = strtok(NULL, ",");
    if(token == NULL) continue;
    token[strcspn(token, "\n")] = 0;
    strcpy(f.username, token);

    token = strtok(NULL, ",");
    if(token == NULL) continue;
    token[strcspn(token, "\n")] = 0;
    strcpy(f.password, token);

    token = strtok(NULL, ",");
    if(token == NULL) continue;
    f.max_hours_per_week = atoi(token);

    f.current_hours = 0;

    fwrite(&f, sizeof(f), 1, dat);
}


    fclose(csv);
    fclose(dat);

    printf("Faculty CSV Imported Successfully.\n");
    adminDashboard();
}
void importRequirementCSV() {

    FILE *csv = fopen("requirements.csv", "r");
    if(csv == NULL) {
        printf("requirements.csv not found.\n");
        adminDashboard();
        return;
    }

    FILE *dat = fopen("requirements.dat", "ab");
    if(dat == NULL) {
        printf("Error opening requirements.dat\n");
        fclose(csv);
        adminDashboard();
        return;
    }

    char line[200];

    // Skip header row
    fgets(line, sizeof(line), csv);

    while(fgets(line, sizeof(line), csv)) {

    struct SubjectRequirement r;
    char *token;

    token = strtok(line, ",");
    if(token == NULL) continue;
    r.division_id = atoi(token);

    token = strtok(NULL, ",");
    if(token == NULL) continue;
    token[strcspn(token, "\n")] = 0;
    strcpy(r.subject, token);

    token = strtok(NULL, ",");
    if(token == NULL) continue;
    r.faculty_id = atoi(token);

    token = strtok(NULL, ",");
    if(token == NULL) continue;
    r.required_hours = atoi(token);

    r.assigned_hours = 0;

    fwrite(&r, sizeof(r), 1, dat);
}

    fclose(csv);
    fclose(dat);

    printf("Requirement CSV Imported Successfully.\n");
    adminDashboard();
}