#include "backend.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_FACULTY 100

/* ================= LOGIN ================= */

int loginAdmin(const char* username, const char* password) {
    return (strcmp(username, "admin") == 0 &&
            strcmp(password, "admin123") == 0);
}

int loginFaculty(const char* username, const char* password, int* outFacultyID) {
    FILE *fp = fopen("faculty.dat", "rb");
    if (!fp) return 0;

    struct Faculty f;
    while (fread(&f, sizeof(f), 1, fp)) {
        if (strcmp(f.username, username) == 0 &&
            strcmp(f.password, password) == 0) {
            *outFacultyID = f.id;
            fclose(fp);
            return 1;
        }
    }

    fclose(fp);
    return 0;
}

/* ================= FACULTY ================= */

int addFaculty(int id, const char* name,
               const char* username,
               const char* password,
               int max_hours) {

    FILE *fp = fopen("faculty.dat", "ab");
    if (!fp) return 0;

    struct Faculty f;
    f.id = id;
    strcpy(f.name, name);
    strcpy(f.username, username);
    strcpy(f.password, password);
    f.max_hours_per_week = max_hours;
    f.current_hours = 0;

    fwrite(&f, sizeof(f), 1, fp);
    fclose(fp);
    return 1;
}

/* ================= REQUIREMENTS ================= */

int addRequirement(int division_id,
                   const char* subject,
                   int faculty_id,
                   int required_hours) {

    FILE *fp = fopen("requirements.dat", "ab");
    if (!fp) return 0;

    struct SubjectRequirement r;
    r.division_id = division_id;
    strcpy(r.subject, subject);
    r.faculty_id = faculty_id;
    r.required_hours = required_hours;
    r.assigned_hours = 0;

    fwrite(&r, sizeof(r), 1, fp);
    fclose(fp);
    return 1;
}

/* ================= RESET LOAD ================= */

static void resetFacultyLoads() {
    FILE *fp = fopen("faculty.dat", "rb+");
    if (!fp) return;

    struct Faculty f;
    while (fread(&f, sizeof(f), 1, fp)) {
        f.current_hours = 0;
        fseek(fp, -sizeof(f), SEEK_CUR);
        fwrite(&f, sizeof(f), 1, fp);
    }

    fclose(fp);
}

/* ================= GENERATE TIMETABLE ================= */
int generateTimetable() {

    remove("timetable.dat");
    resetFacultyLoads();

    FILE *req_fp = fopen("requirements.dat", "rb");
    if (!req_fp) return 0;

    struct SubjectRequirement r;

    while (fread(&r, sizeof(r), 1, req_fp)) {

        for (int attempt = 0; attempt < r.required_hours; attempt++) {

            int placed = 0;

            for (int day = 1; day <= MAX_DAYS && !placed; day++) {

                for (int slot = 1; slot <= MAX_SLOTS && !placed; slot++) {

                    int conflict = 0;

                    FILE *check_fp = fopen("timetable.dat", "rb");
                    struct Lecture temp;

                    while (check_fp && fread(&temp, sizeof(temp), 1, check_fp)) {

                        // 1️⃣ Division slot conflict
                        if (temp.day == day &&
                            temp.slot == slot &&
                            atoi(temp.division) == r.division_id) {
                            conflict = 1;
                            break;
                        }

                        // 2️⃣ Faculty slot conflict
                        if (temp.day == day &&
                            temp.slot == slot &&
                            temp.faculty_id == r.faculty_id) {
                            conflict = 1;
                            break;
                        }

                        // 3️⃣ Same subject for same division twice in one day
                        if (temp.day == day &&
                            temp.faculty_id == r.faculty_id &&
                            strcmp(temp.subject, r.subject) == 0 &&
                            atoi(temp.division) == r.division_id) {
                            conflict = 1;
                            break;
                        }
                    }

                    if (check_fp) fclose(check_fp);
                    if (conflict) continue;

                    // Check faculty workload
                    FILE *fac_fp = fopen("faculty.dat", "rb+");
                    struct Faculty f;
                    int can_assign = 0;

                    while (fread(&f, sizeof(f), 1, fac_fp)) {
                        if (f.id == r.faculty_id) {

                            if (f.current_hours < f.max_hours_per_week) {
                                can_assign = 1;

                                f.current_hours++;
                                fseek(fac_fp, -sizeof(f), SEEK_CUR);
                                fwrite(&f, sizeof(f), 1, fac_fp);
                            }

                            break;
                        }
                    }

                    fclose(fac_fp);
                    if (!can_assign) continue;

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

                    placed = 1;
                }
            }

            if (!placed) {
                break;
            }
        }
    }

    fclose(req_fp);
    return 1;
}

/* ================= GET SCHEDULE ================= */

int getFacultySchedule(int faculty_id,
                       struct Lecture** outLectures,
                       int* count) {

    FILE *fp = fopen("timetable.dat", "rb");
    if (!fp) return 0;

    struct Lecture temp;
    int total = 0;

    while (fread(&temp, sizeof(temp), 1, fp))
        if (temp.faculty_id == faculty_id)
            total++;

    rewind(fp);

    struct Lecture* result =
        malloc(total * sizeof(struct Lecture));

    int idx = 0;
    while (fread(&temp, sizeof(temp), 1, fp)) {
        if (temp.faculty_id == faculty_id)
            result[idx++] = temp;
    }

    fclose(fp);

    *outLectures = result;
    *count = total;
    return 1;
}

void freeSchedule(struct Lecture* ptr) {
    free(ptr);
}

/* ================= REPORT ABSENCE ================= */
int reportAbsence(int faculty_id, int day, int slot, int* substitute_id) {

    FILE *tt_fp = fopen("timetable.dat", "rb+");
    FILE *fac_fp = fopen("faculty.dat", "rb+");

    if (!tt_fp || !fac_fp) return 0;

    struct Lecture lec;
    int found = 0;

    while (fread(&lec, sizeof(lec), 1, tt_fp)) {
        if (lec.faculty_id == faculty_id &&
            lec.day == day &&
            lec.slot == slot) {
            found = 1;
            break;
        }
    }

    if (!found) {
        fclose(tt_fp);
        fclose(fac_fp);
        return 0;
    }

    rewind(fac_fp);
    struct Faculty best;
    struct Faculty f;
    int min_load = 9999;
    int substitute_found = 0;

    while (fread(&f, sizeof(f), 1, fac_fp)) {

        if (f.id == faculty_id) continue;
        if (f.current_hours >= f.max_hours_per_week) continue;

        int busy = 0;
        rewind(tt_fp);
        struct Lecture check;

        while (fread(&check, sizeof(check), 1, tt_fp)) {
            if (check.faculty_id == f.id &&
                check.day == day &&
                check.slot == slot) {
                busy = 1;
                break;
            }
        }

        if (!busy && f.current_hours < min_load) {
            best = f;
            min_load = f.current_hours;
            substitute_found = 1;
        }
    }

    if (!substitute_found) {
        fclose(tt_fp);
        fclose(fac_fp);
        return 0;
    }

    *substitute_id = best.id;

    rewind(tt_fp);
    while (fread(&lec, sizeof(lec), 1, tt_fp)) {
        if (lec.faculty_id == faculty_id &&
            lec.day == day &&
            lec.slot == slot) {

            lec.faculty_id = best.id;
            fseek(tt_fp, -sizeof(lec), SEEK_CUR);
            fwrite(&lec, sizeof(lec), 1, tt_fp);
            break;
        }
    }

    rewind(fac_fp);
    while (fread(&f, sizeof(f), 1, fac_fp)) {
        if (f.id == best.id) {
            f.current_hours++;
            fseek(fac_fp, -sizeof(f), SEEK_CUR);
            fwrite(&f, sizeof(f), 1, fac_fp);
            break;
        }
    }

    fclose(tt_fp);
    fclose(fac_fp);
    return 1;
}

int importRequirementCSV() {

    FILE *csv = fopen("requirements.csv", "r");
    if (csv == NULL)
        return 0;

    FILE *dat = fopen("requirements.dat", "wb");  // overwrite old file
    if (dat == NULL) {
        fclose(csv);
        return 0;
    }

    char line[200];

    // Skip header
    fgets(line, sizeof(line), csv);

    while (fgets(line, sizeof(line), csv)) {

        struct SubjectRequirement r;
        char *token;

        token = strtok(line, ",");
        if (!token) continue;
        r.division_id = atoi(token);

        token = strtok(NULL, ",");
        if (!token) continue;
        token[strcspn(token, "\n")] = 0;
        strcpy(r.subject, token);

        token = strtok(NULL, ",");
        if (!token) continue;
        r.faculty_id = atoi(token);

        token = strtok(NULL, ",");
        if (!token) continue;
        r.required_hours = atoi(token);

        r.assigned_hours = 0;

        fwrite(&r, sizeof(r), 1, dat);
    }

    fclose(csv);
    fclose(dat);

    return 1;
}
int importFacultyCSV() {

    FILE *csv = fopen("faculty.csv", "r");
    if (csv == NULL)
        return 0;

    FILE *dat = fopen("faculty.dat", "wb");  // overwrite old file
    if (dat == NULL) {
        fclose(csv);
        return 0;
    }

    char line[200];

    // Skip header
    fgets(line, sizeof(line), csv);

    while (fgets(line, sizeof(line), csv)) {

        struct Faculty f;
        char *token;

        token = strtok(line, ",");
        if (!token) continue;
        f.id = atoi(token);

        token = strtok(NULL, ",");
        if (!token) continue;
        token[strcspn(token, "\n")] = 0;
        strcpy(f.name, token);

        token = strtok(NULL, ",");
        if (!token) continue;
        token[strcspn(token, "\n")] = 0;
        strcpy(f.username, token);

        token = strtok(NULL, ",");
        if (!token) continue;
        token[strcspn(token, "\n")] = 0;
        strcpy(f.password, token);

        token = strtok(NULL, ",");
        if (!token) continue;
        f.max_hours_per_week = atoi(token);

        f.current_hours = 0;

        fwrite(&f, sizeof(f), 1, dat);
    }

    fclose(csv);
    fclose(dat);

    return 1;
}
int getFacultyName(int faculty_id, char* name_buffer) {

    FILE *fp = fopen("faculty.dat", "rb");
    if (!fp) return 0;

    struct Faculty f;

    while (fread(&f, sizeof(f), 1, fp)) {
        if (f.id == faculty_id) {
            strcpy(name_buffer, f.name);
            fclose(fp);
            return 1;
        }
    }

    fclose(fp);
    return 0;
}