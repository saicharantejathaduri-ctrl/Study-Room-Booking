/*
 * Study Room Booking System (terminal)
 *  1) Show rooms and free slots   2) Book a slot for a group (refuses clashes)
 *  3) Cancel a booking            4) List all bookings of a student
 *  Level up: each student is limited to 2 hours per day.
 *
 * Compile:  gcc room_booking.c -o room_booking
 * Run:      ./room_booking
 */
#include <stdio.h>
#include <string.h>
#include <ctype.h>

#define NUM_ROOMS     4
#define MAX_BOOKINGS  200
#define MAX_MEMBERS   6
#define NAME_LEN      30
#define OPEN_HOUR     9      /* rooms open 09:00  */
#define CLOSE_HOUR    18     /* rooms close 18:00 */
#define DAYS          7      /* days 1..7         */
#define DAILY_LIMIT   2      /* hours per student per day */

typedef struct {
    int  id, room, day, start, end;      /* [start, end) in hours */
    char group[NAME_LEN];
    char members[MAX_MEMBERS][NAME_LEN];
    int  nMembers;
    int  active;
} Booking;

static const char *roomNames[NUM_ROOMS] = {
    "Room A (4 seats)", "Room B (6 seats)", "Room C (8 seats)", "Room D (10 seats)"
};

static Booking bookings[MAX_BOOKINGS];
static int bookingCount = 0;
static int nextId = 1;

/* ---------- helpers ---------- */
static int sameName(const char *a, const char *b) {
    while (*a && *b) {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
        a++; b++;
    }
    return *a == *b;
}

static void readLine(const char *prompt, char *buf, int size) {
    printf("%s", prompt);
    if (!fgets(buf, size, stdin)) { buf[0] = '\0'; return; }
    buf[strcspn(buf, "\n")] = '\0';
}

static int readInt(const char *prompt) {
    char line[64]; int v;
    for (;;) {
        readLine(prompt, line, sizeof line);
        if (sscanf(line, "%d", &v) == 1) return v;
        printf("  Please enter a number.\n");
    }
}

static int hasMember(const Booking *b, const char *name) {
    for (int i = 0; i < b->nMembers; i++)
        if (sameName(b->members[i], name)) return 1;
    return 0;
}

static int hoursBookedByStudent(const char *name, int day) {
    int total = 0;
    for (int i = 0; i < bookingCount; i++)
        if (bookings[i].active && bookings[i].day == day && hasMember(&bookings[i], name))
            total += bookings[i].end - bookings[i].start;
    return total;
}

static int isRoomFree(int room, int day, int start, int end) {
    for (int i = 0; i < bookingCount; i++) {
        Booking *b = &bookings[i];
        if (b->active && b->room == room && b->day == day &&
            start < b->end && b->start < end)          /* overlap test */
            return 0;
    }
    return 1;
}

static void line(void) {
    printf("+----------------------------------------------------------------+\n");
}

/* ---------- 1) show rooms and free slots ---------- */
static void showRooms(void) {
    int day = readInt("Day (1-7): ");
    if (day < 1 || day > DAYS) { printf("  Invalid day.\n"); return; }

    printf("\n"); line();
    printf("| FREE SLOTS FOR DAY %d  (open %02d:00 - %02d:00)%*s|\n",
           day, OPEN_HOUR, CLOSE_HOUR, 22, "");
    line();
    for (int r = 0; r < NUM_ROOMS; r++) {
        printf("| %d. %-18s ", r + 1, roomNames[r]);
        int any = 0, h = OPEN_HOUR;
        while (h < CLOSE_HOUR) {
            if (isRoomFree(r, day, h, h + 1)) {
                int s = h;
                while (h < CLOSE_HOUR && isRoomFree(r, day, h, h + 1)) h++;
                printf("%s%02d:00-%02d:00", any ? ", " : "", s, h);
                any = 1;
            } else h++;
        }
        if (!any) printf("FULLY BOOKED");
        printf("\n");
    }
    line();
}

/* ---------- 2) book a slot ---------- */
static void bookSlot(void) {
    if (bookingCount >= MAX_BOOKINGS) { printf("  Booking table is full.\n"); return; }
    Booking b; memset(&b, 0, sizeof b);

    int room = readInt("Room number (1-4): ");
    if (room < 1 || room > NUM_ROOMS) { printf("  Invalid room.\n"); return; }
    b.room = room - 1;

    b.day = readInt("Day (1-7): ");
    if (b.day < 1 || b.day > DAYS) { printf("  Invalid day.\n"); return; }

    b.start = readInt("Start hour (24h, e.g. 14): ");
    b.end   = readInt("End hour   (24h, e.g. 16): ");
    if (b.start < OPEN_HOUR || b.end > CLOSE_HOUR || b.start >= b.end) {
        printf("  REFUSED: time must be within %02d:00-%02d:00 and start < end.\n",
               OPEN_HOUR, CLOSE_HOUR);
        return;
    }
    int duration = b.end - b.start;

    readLine("Group name: ", b.group, NAME_LEN);
    if (b.group[0] == '\0') { printf("  Group name required.\n"); return; }

    b.nMembers = readInt("Number of students in group: ");
    if (b.nMembers < 1 || b.nMembers > MAX_MEMBERS) {
        printf("  Group size must be 1-%d.\n", MAX_MEMBERS);
        return;
    }
    for (int i = 0; i < b.nMembers; i++) {
        char prompt[40];
        sprintf(prompt, "  Student %d name: ", i + 1);
        readLine(prompt, b.members[i], NAME_LEN);
        if (b.members[i][0] == '\0') { printf("  Name cannot be empty.\n"); return; }
        for (int j = 0; j < i; j++)
            if (sameName(b.members[i], b.members[j])) {
                printf("  Duplicate student '%s' in group.\n", b.members[i]);
                return;
            }
    }

    /* clash check */
    if (!isRoomFree(b.room, b.day, b.start, b.end)) {
        printf("\n  REFUSED: %s is already booked during part of %02d:00-%02d:00 on day %d.\n",
               roomNames[b.room], b.start, b.end, b.day);
        return;
    }

    /* level-up: 2 hours per student per day */
    for (int i = 0; i < b.nMembers; i++) {
        int used = hoursBookedByStudent(b.members[i], b.day);
        if (used + duration > DAILY_LIMIT) {
            printf("\n  REFUSED: %s already has %d h on day %d; adding %d h exceeds the %d h daily limit.\n",
                   b.members[i], used, b.day, duration, DAILY_LIMIT);
            return;
        }
    }

    b.id = nextId++;
    b.active = 1;
    bookings[bookingCount++] = b;
    printf("\n  BOOKED! Booking ID %d: %s, day %d, %02d:00-%02d:00, group '%s'.\n",
           b.id, roomNames[b.room], b.day, b.start, b.end, b.group);
}

/* ---------- 3) cancel ---------- */
static void cancelBooking(void) {
    int id = readInt("Booking ID to cancel: ");
    for (int i = 0; i < bookingCount; i++) {
        if (bookings[i].id == id && bookings[i].active) {
            bookings[i].active = 0;
            printf("  Booking %d cancelled (%s, day %d, %02d:00-%02d:00).\n",
                   id, roomNames[bookings[i].room], bookings[i].day,
                   bookings[i].start, bookings[i].end);
            return;
        }
    }
    printf("  No active booking with ID %d.\n", id);
}

/* ---------- 4) list bookings of a student ---------- */
static void listStudent(void) {
    char name[NAME_LEN];
    readLine("Student name: ", name, NAME_LEN);
    if (name[0] == '\0') return;

    int found = 0;
    printf("\n"); line();
    printf("| BOOKINGS FOR %-49s |\n", name);
    line();
    printf("| %-4s %-18s %-4s %-13s %-15s |\n", "ID", "Room", "Day", "Time", "Group");
    for (int i = 0; i < bookingCount; i++) {
        Booking *b = &bookings[i];
        if (b->active && hasMember(b, name)) {
            char t[16];
            sprintf(t, "%02d:00-%02d:00", b->start, b->end);
            printf("| %-4d %-18s %-4d %-13s %-15s |\n",
                   b->id, roomNames[b->room], b->day, t, b->group);
            found = 1;
        }
    }
    if (!found) printf("| No bookings found.%*s|\n", 44, "");
    line();
}

/* ---------- main menu ---------- */
int main(void) {
    for (;;) {
        printf("\n==============================================\n");
        printf("        STUDY ROOM BOOKING SYSTEM\n");
        printf("==============================================\n");
        printf("  1. Show rooms and free slots\n");
        printf("  2. Book a slot for a group\n");
        printf("  3. Cancel a booking\n");
        printf("  4. List all bookings of a student\n");
        printf("  0. Exit\n");
        printf("  (Limit: %d hours per student per day)\n", DAILY_LIMIT);
        printf("----------------------------------------------\n");
        switch (readInt("Choose: ")) {
            case 1: showRooms();     break;
            case 2: bookSlot();      break;
            case 3: cancelBooking(); break;
            case 4: listStudent();   break;
            case 0: printf("Goodbye!\n"); return 0;
            default: printf("  Invalid choice.\n");
        }
    }
}
