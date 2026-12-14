/*
 * Bus Reservation System
 * Programming for Problem Solving using C
 *
 * Features:
 *   1. Seats of the bus are shown in a 2D array (rows x columns)
 *   2. Book a seat
 *   3. Cancel a booking
 *   4. Check availability
 *   5. Print the passenger list of a trip
 *   6. Level up: bookings are saved in a binary file (bookings.dat)
 *      so they stay after the program closes
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define ROWS       10          /* rows in the bus                 */
#define COLS       4           /* seats per row (A, B, C, D)      */
#define MAX_TRIPS  3           /* number of trips                 */
#define NAME_LEN   30
#define FILE_NAME  "bookings.dat"

/* One passenger / one seat */
struct Seat {
    int  booked;               /* 0 = free, 1 = booked            */
    char name[NAME_LEN];
    int  age;
};

/* One trip with its own 2D array of seats */
struct Trip {
    int         id;
    char        route[40];
    char        time[10];
    struct Seat seats[ROWS][COLS];
};

struct Trip trips[MAX_TRIPS];

/* ---------- helper functions for safe input ---------- */

int readInt(const char *prompt)
{
    char line[64];
    int value;
    while (1) {
        printf("%s", prompt);
        if (fgets(line, sizeof line, stdin) == NULL)
            exit(0);                                  /* end of input */
        if (sscanf(line, "%d", &value) == 1)
            return value;
        printf("  Please enter a number.\n");
    }
}

void readString(const char *prompt, char *buf, int size)
{
    while (1) {
        printf("%s", prompt);
        if (fgets(buf, size, stdin) == NULL)
            exit(0);
        buf[strcspn(buf, "\n")] = '\0';
        if (buf[0] != '\0')
            return;
        printf("  Input cannot be empty.\n");
    }
}

/* Read a seat like "3B" -> row index 2, column index 1. Returns 1 if valid */
int readSeat(int *r, int *c)
{
    char line[32];
    int row;
    char col;
    printf("Enter seat number (row 1-%d and column A-%c, e.g. 3B): ",
           ROWS, 'A' + COLS - 1);
    if (fgets(line, sizeof line, stdin) == NULL)
        exit(0);
    if (sscanf(line, "%d%c", &row, &col) != 2) {
        printf("  Invalid seat format.\n");
        return 0;
    }
    col = (char)toupper((unsigned char)col);
    if (row < 1 || row > ROWS || col < 'A' || col >= 'A' + COLS) {
        printf("  That seat does not exist.\n");
        return 0;
    }
    *r = row - 1;
    *c = col - 'A';
    return 1;
}

/* ---------- binary file handling ---------- */

void initTrips(void)
{
    const char *routes[MAX_TRIPS] = {
        "Hyderabad - Vijayawada",
        "Hyderabad - Warangal",
        "Hyderabad - Bengaluru"
    };
    const char *times[MAX_TRIPS] = { "06:00", "09:30", "21:00" };
    int i;

    memset(trips, 0, sizeof trips);
    for (i = 0; i < MAX_TRIPS; i++) {
        trips[i].id = i + 1;
        strcpy(trips[i].route, routes[i]);
        strcpy(trips[i].time, times[i]);
    }
}

void saveBookings(void)
{
    FILE *fp = fopen(FILE_NAME, "wb");
    if (fp == NULL) {
        printf("  Warning: could not save bookings to %s\n", FILE_NAME);
        return;
    }
    fwrite(trips, sizeof(struct Trip), MAX_TRIPS, fp);
    fclose(fp);
}

void loadBookings(void)
{
    FILE *fp = fopen(FILE_NAME, "rb");
    initTrips();                       /* start with empty buses        */
    if (fp == NULL) {
        printf("No saved bookings found. Starting with empty buses.\n");
        return;
    }
    if (fread(trips, sizeof(struct Trip), MAX_TRIPS, fp) != MAX_TRIPS) {
        printf("Saved file is incomplete. Starting with empty buses.\n");
        initTrips();
    } else {
        printf("Saved bookings loaded from %s.\n", FILE_NAME);
    }
    fclose(fp);
}

/* ---------- operations ---------- */

int freeSeats(const struct Trip *t)
{
    int r, c, count = 0;
    for (r = 0; r < ROWS; r++)
        for (c = 0; c < COLS; c++)
            if (!t->seats[r][c].booked)
                count++;
    return count;
}

void showSeatMap(const struct Trip *t)
{
    int r, c;
    printf("\nTrip %d: %s at %s\n", t->id, t->route, t->time);
    printf("[ ] = free   [X] = booked\n\n");
    printf("      ");
    for (c = 0; c < COLS; c++) {
        if (c == COLS / 2) printf("   ");     /* aisle */
        printf(" %c  ", 'A' + c);
    }
    printf("\n");
    for (r = 0; r < ROWS; r++) {
        printf("  %2d  ", r + 1);
        for (c = 0; c < COLS; c++) {
            if (c == COLS / 2) printf("   ");
            printf("[%c] ", t->seats[r][c].booked ? 'X' : ' ');
        }
        printf("\n");
    }
    printf("\nFree seats: %d of %d\n", freeSeats(t), ROWS * COLS);
}

void bookSeat(struct Trip *t)
{
    int r, c;
    showSeatMap(t);
    printf("\n");
    if (!readSeat(&r, &c))
        return;
    if (t->seats[r][c].booked) {
        printf("  Sorry, seat %d%c is already booked by %s.\n",
               r + 1, 'A' + c, t->seats[r][c].name);
        return;
    }
    readString("Passenger name: ", t->seats[r][c].name, NAME_LEN);
    t->seats[r][c].age = readInt("Passenger age: ");
    t->seats[r][c].booked = 1;
    saveBookings();
    printf("  Seat %d%c booked for %s.\n", r + 1, 'A' + c, t->seats[r][c].name);
}

void cancelBooking(struct Trip *t)
{
    int r, c;
    if (!readSeat(&r, &c))
        return;
    if (!t->seats[r][c].booked) {
        printf("  Seat %d%c is not booked, nothing to cancel.\n", r + 1, 'A' + c);
        return;
    }
    printf("  Cancelled booking of %s on seat %d%c.\n",
           t->seats[r][c].name, r + 1, 'A' + c);
    memset(&t->seats[r][c], 0, sizeof(struct Seat));
    saveBookings();
}

void checkAvailability(const struct Trip *t)
{
    int r, c;
    printf("\nTrip %d has %d free seat(s) out of %d.\n",
           t->id, freeSeats(t), ROWS * COLS);
    printf("Check a particular seat?\n");
    if (!readSeat(&r, &c))
        return;
    if (t->seats[r][c].booked)
        printf("  Seat %d%c is BOOKED.\n", r + 1, 'A' + c);
    else
        printf("  Seat %d%c is AVAILABLE.\n", r + 1, 'A' + c);
}

void printPassengerList(const struct Trip *t)
{
    int r, c, count = 0;
    printf("\nPassenger list - Trip %d: %s at %s\n", t->id, t->route, t->time);
    printf("--------------------------------------------\n");
    printf("%-6s %-20s %s\n", "Seat", "Name", "Age");
    printf("--------------------------------------------\n");
    for (r = 0; r < ROWS; r++) {
        for (c = 0; c < COLS; c++) {
            if (t->seats[r][c].booked) {
                printf("%d%-5c %-20s %d\n", r + 1, 'A' + c,
                       t->seats[r][c].name, t->seats[r][c].age);
                count++;
            }
        }
    }
    if (count == 0)
        printf("No passengers booked yet.\n");
    printf("--------------------------------------------\n");
    printf("Total passengers: %d\n", count);
}

int chooseTrip(void)
{
    int i, choice;
    printf("\nAvailable trips:\n");
    for (i = 0; i < MAX_TRIPS; i++)
        printf("  %d. %s at %s (%d free)\n", trips[i].id, trips[i].route,
               trips[i].time, freeSeats(&trips[i]));
    do {
        choice = readInt("Select trip number: ");
        if (choice < 1 || choice > MAX_TRIPS)
            printf("  Invalid trip number.\n");
    } while (choice < 1 || choice > MAX_TRIPS);
    return choice - 1;
}

/* ---------- main ---------- */

int main(void)
{
    int current, choice;

    printf("=== Bus Reservation System ===\n");
    loadBookings();
    current = chooseTrip();

    do {
        printf("\n---------- MENU (Trip %d: %s) ----------\n",
               trips[current].id, trips[current].route);
        printf("1. View seat map\n");
        printf("2. Book a seat\n");
        printf("3. Cancel a booking\n");
        printf("4. Check availability\n");
        printf("5. Print passenger list\n");
        printf("6. Change trip\n");
        printf("0. Save and exit\n");
        choice = readInt("Enter your choice: ");

        switch (choice) {
            case 1: showSeatMap(&trips[current]);          break;
            case 2: bookSeat(&trips[current]);             break;
            case 3: cancelBooking(&trips[current]);        break;
            case 4: checkAvailability(&trips[current]);    break;
            case 5: printPassengerList(&trips[current]);   break;
            case 6: current = chooseTrip();                break;
            case 0: saveBookings();
                    printf("Bookings saved to %s. Goodbye!\n", FILE_NAME);
                    break;
            default: printf("  Invalid choice, try again.\n");
        }
    } while (choice != 0);

    return 0;
}
