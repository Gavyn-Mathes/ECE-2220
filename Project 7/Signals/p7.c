/*
    Gavyn Mathes
    Date: 4/25/2023

    The purpose of this program is to understand forking, timing, and signaling.

    High-level behavior:
      - Parent process spawns 3 "submarine" child processes.
      - Each child writes status updates to its own terminal (/dev/pts/N).
      - Parent sends signals to children to:
          SIGUSR1 -> tell a sub to launch a missile
          SIGUSR2 -> refuel a sub
          SIGKILL -> scuttle (kill) a sub
      - Children send SIGUSR2 back to parent when they finish (success/fail).
      - Parent tracks sub status and prints mission summary.

    Bugs / Known Issues (as noted in original code):
      - If two child processes finish at exactly the same time, sometimes the
        parent terminal output gets "buggy" (race / timing print weirdness).
      - Warning about wait(&status) without including <sys/wait.h> (fixed here).
      - After all subs either crash or return, you must still enter another
        option to trigger final summary printout.
      - If you send a signal before a sub has started and set up its handlers,
        it can stall.
      - Occasionally, after sending signals, the child’s “every 3 seconds”
        prints get out of phase briefly (due to timing and alarm logic).

    Assumptions:
      - Fuel tank "refuel" behavior uses the original full tank value, not a
        random refill. The assignment text seemed ambiguous.
*/

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/time.h>
#include <time.h>
#include <signal.h>
#include <sys/wait.h>   // <-- needed for wait(&status)

typedef void (*fptr)(int);

/* -------------------------------------------------------------------------- */
/*  DATA STRUCTURES                                                           */
/* -------------------------------------------------------------------------- */

/*
    submarine:
      fuel     - gallons of fuel remaining
      missiles - number of missiles remaining
      distance - distance from base (miles)
      number   - logical sub identifier (1, 2, 3)
*/
struct submarine {
    int fuel;
    int missiles;
    int distance;
    int number;
};

/* -------------------------------------------------------------------------- */
/*  SIGNAL HANDLER UTILITIES (CHILD-SIDE STATE)                               */
/* -------------------------------------------------------------------------- */

/*
    updateSubData()

    Purpose:
        Acts like a mini "static state holder" for a submarine and FILE*.
        It is called:

          - with non-null arguments initially, to store pointers in static
            variables (like globals but scoped to this function).

          - with (subPtr == NULL, fp == NULL, flag == 0 or 1) from the signal
            handlers to mutate the stored submarine / file.

    Arguments:
        subPtr  - pointer to current submarine (non-NULL first time only)
        fp      - pointer to open FILE* for the sub terminal (non-NULL first time)
        flag    - 0 -> SIGUSR1 logic (launch missile)
                  1 -> SIGUSR2 logic (refuel to original tank size)
                  2 -> initialization phase (just store pointers)

    Returns:
        None (operates on static storage).
*/
void updateSubData(struct submarine *subPtr, FILE *fp, int flag) {
    static struct submarine *staticSubPtr = NULL;
    static int fuelTankSize = 0;
    static FILE *staticFP = NULL;

    /* Store pointers the first time(s) we get non-NULL arguments */
    if (subPtr != NULL) {
        staticSubPtr = subPtr;
        fuelTankSize = staticSubPtr->fuel;  // original tank size
    }
    if (fp != NULL) {
        staticFP = fp;
    }

    // flag == 0 -> SIGUSR1: launch a missile
    if (flag == 0 && staticSubPtr && staticFP) {
        if (staticSubPtr->missiles > 0) {
            staticSubPtr->missiles -= 1;
            fprintf(staticFP, "Sub %i just launched a missile!\n", staticSubPtr->number);
            if (staticSubPtr->missiles == 0) {
                fprintf(staticFP, "Launched all missiles. Returning to base!\n");
            }
        } else {
            fprintf(staticFP, "Sub %i is out of missiles to launch!\n", staticSubPtr->number);
        }
    }

    // flag == 1 -> SIGUSR2: refuel the sub
    if (flag == 1 && staticSubPtr && staticFP) {
        staticSubPtr->fuel = fuelTankSize;
        fprintf(staticFP, "Sub %i just refueled!\n", staticSubPtr->number);
    }

    // flag == 2 is just used to store the initial pointers, no direct effect
}

/*
    signalSub1()

    Purpose:
        Signal handler for SIGUSR1 in the child:
        Tells updateSubData() to perform "launch missile" action.
*/
void signalSub1(int signum) {
    (void)signum;
    updateSubData(NULL, NULL, 0);
}

/*
    signalSub2()

    Purpose:
        Signal handler for SIGUSR2 in the child:
        Tells updateSubData() to perform "refuel" action.
*/
void signalSub2(int signum) {
    (void)signum;
    updateSubData(NULL, NULL, 1);
}

/* -------------------------------------------------------------------------- */
/*  SIGNAL HANDLER UTILITIES (PARENT-SIDE STATUS)                             */
/* -------------------------------------------------------------------------- */

/*
    checkSubStatus()

    Purpose:
        Similar to updateSubData but for parent tracking of sub status.

        - First, the parent calls checkSubStatus() with arrays of PIDs, sub
          numbers, and pointers to subStatus[] so those are stored in statics.

        - Later, when a SIGUSR2 is delivered and parentWait() calls
          checkSubStatus() again (with PID != 0), the function uses the stored
          arrays to determine which sub finished, and whether it crashed or
          returned successfully based on the child's exit status.

    Arguments:
        PIDs         - array of 3 child PIDs (non-zero on parent init)
        subs         - array of 3 submarine numbers (1,2,3) (non-zero on init)
        subStatusPtr - array of 3 int* to subStatus[] in main (non-NULL on init)
        PID          - child PID that just exited (0 when called by parent init)
        status       - raw status from wait(&status) (used to derive exit code)

    subStatus[i] encoding:
        0 -> still on mission
        1 -> crashed / failed
        2 -> successfully returned

    Returns:
        None; prints messages and updates *subStatusPtr[i].
*/
void checkSubStatus(int PIDs[3],
                    int subs[3],
                    int *subStatusPtr[3],
                    int PID,
                    int status)
{
    static int staticPIDs[3] = {0, 0, 0};
    static int staticSubs[3] = {0, 0, 0};
    static int *staticSubStatusPtr[3] = {NULL, NULL, NULL};
    static int staticSubStatusInitialized = 0;

    int exit_byte = status >> 8;

    /* Store parent data on first parent call(s) */
    if (PIDs[0] && PIDs[1] && PIDs[2]) {
        staticPIDs[0] = PIDs[0];
        staticPIDs[1] = PIDs[1];
        staticPIDs[2] = PIDs[2];
    }
    if (subs[0] && subs[1] && subs[2]) {
        staticSubs[0] = subs[0];
        staticSubs[1] = subs[1];
        staticSubs[2] = subs[2];
    }
    if (!staticSubStatusInitialized && subStatusPtr[0] && subStatusPtr[1] && subStatusPtr[2]) {
        staticSubStatusPtr[0] = subStatusPtr[0];
        staticSubStatusPtr[1] = subStatusPtr[1];
        staticSubStatusPtr[2] = subStatusPtr[2];
        staticSubStatusInitialized = 1;
    }

    /* If PID != 0, we're being called from parentWait() after a child exit */
    if (PID != 0 && staticSubStatusInitialized) {
        for (int i = 0; i < 3; i++) {
            if (PID == staticPIDs[i]) {
                if (exit_byte == 1 && *staticSubStatusPtr[i] == 0) {
                    printf("Sir! Submarine %i just crashed!\n", staticSubs[i]);
                    printf("Respond with \"Rescue is on the way Sub %i.\"\n", staticSubs[i]);
                    *staticSubStatusPtr[i] = 1;
                } else if (exit_byte == 0 && *staticSubStatusPtr[i] == 0) {
                    printf("Sir! Submarine %i just made it back to base!\n", staticSubs[i]);
                    *staticSubStatusPtr[i] = 2;
                }
            }
        }
    }
}

/*
    parentWait()

    Purpose:
        Signal handler for SIGUSR2 in the parent. When a child finishes and
        sends SIGUSR2, the parent:

          - calls wait(&status) to reap it
          - passes the PID and status into checkSubStatus() to update state

        The arrays passed here are dummy zeros to avoid overwriting statics.
*/
void parentWait(int signum) {
    (void)signum;

    int status;
    int PID = wait(&status);  // Requires <sys/wait.h>

    int dummyPIDs[3]       = {0, 0, 0};
    int dummySubs[3]       = {0, 0, 0};
    int *dummyStatusPtr[3] = {0, 0, 0};

    checkSubStatus(dummyPIDs, dummySubs, dummyStatusPtr, PID, status);
}

/*
    childExit()

    Purpose:
        Signal handler for SIGKILL in child (though SIGKILL usually can't be
        caught; this is more illustrative and used with kill(..., SIGKILL) in
        this assignment environment).

        Sleeps briefly then exits with code 0.
*/
void childExit(int signum) {
    (void)signum;
    sleep(1);
    exit(0);
}

/* -------------------------------------------------------------------------- */
/*  CHILD PROCESS: SUBMARINE SIMULATION                                       */
/* -------------------------------------------------------------------------- */

/*
    childSub()

    Purpose:
        Main behavior of a child "submarine" process:
          - Opens its assigned /dev/pts/<terminal> for output.
          - Initializes struct submarine with random fuel/missiles.
          - Sets up signal handlers for SIGUSR1, SIGUSR2, SIGKILL.
          - Periodically:
              * consumes fuel
              * changes distance
              * prints status every 3 seconds
          - Exits with:
              * exit(1) on crash (fuel <= 0)
              * exit(0) on mission success (returns to base after firing missiles)

        Also notifies parent via SIGUSR2 when mission ends.

    Arguments:
        terminal  - numeric pts index (e.g., 1,2,3) to print to /dev/pts/<terminal>
        subNumber - logical sub number (1,2,3) used in messages
*/
void childSub(int terminal, int subNumber) {
    /* Set up a long-running alarm to track time progression */
    int totalAlarmTime = 0xFFFFFF;
    alarm(totalAlarmTime);

    time_t subTime = time(NULL);
    struct tm tmSubTime = *localtime(&subTime);

    /* Open the specified terminal device for writing */
    char terminalPath[256];
    snprintf(terminalPath, sizeof(terminalPath), "/dev/pts/%d", terminal);
    FILE *fileTerminal = fopen(terminalPath, "w");
    if (!fileTerminal) {
        // if opening fails, just exit
        exit(1);
    }
    fprintf(fileTerminal, "\n");

    /* Initialize submarine with random parameters */
    struct submarine sub;
    struct submarine *subPtr = &sub;

    sub.fuel     = rand() % 4000 + 1000;
    sub.missiles = rand() % 5 + 6;
    sub.distance = 0;
    sub.number   = subNumber;

    /* Store pointers for static signal handler state, using flag 2 (init only) */
    updateSubData(subPtr, fileTerminal, 2);

    /* Main loop: run while we have fuel and still on mission */
    while (sub.fuel > 0 && (sub.missiles > 0 || sub.distance > 0)) {
        /* Install signal handlers */
        signal(SIGUSR1, (fptr)signalSub1);
        signal(SIGUSR2, (fptr)signalSub2);
        signal(SIGKILL, (fptr)childExit);

        sleep(1);

        /* Use alarm to track elapsed time, in "seconds since start" */
        int tempAlarm = alarm(0);
        int measuredAlarm = totalAlarmTime - tempAlarm;
        alarm(tempAlarm);

        /* Fuel consumption every second */
        sub.fuel -= (rand() % 100 + 100);
        if (sub.fuel < 500) {
            fprintf(fileTerminal, "Sub %i is almost out of fuel!\n", sub.number);
        }

        /* Distance movement every 2 seconds */
        if (measuredAlarm % 2 == 0 && sub.missiles > 0) {
            // moving away from base while still armed
            sub.distance += (rand() % 5 + 5);
        } else if (measuredAlarm % 2 == 0 && sub.missiles == 0) {
            // returning to base when out of missiles
            sub.distance -= (rand() % 5 + 3);
        }

        /* Status print every 3 seconds */
        if (measuredAlarm % 3 == 0) {
            // clamp to non-negative for nicer output
            if (sub.fuel < 0) {
                sub.fuel = 0;
            }
            if (sub.distance < 0) {
                sub.distance = 0;
            }

            subTime = time(NULL);
            tmSubTime = *localtime(&subTime);

            fprintf(fileTerminal, "Time: %02d:%02d:%02d\n",
                    tmSubTime.tm_hour, tmSubTime.tm_min, tmSubTime.tm_sec);
            fprintf(fileTerminal,
                    "Sub %i to base, %i gallons left, %i missiles left, %i miles from base.\n",
                    sub.number, sub.fuel, sub.missiles, sub.distance);
        }
    }

    /* End-of-mission behavior */
    if (sub.fuel <= 0) {
        fprintf(fileTerminal, "Sub %i is dead in the water. Mission Failed!\n", sub.number);
        kill(getppid(), SIGUSR2);
        sleep(1);
        fclose(fileTerminal);
        exit(1);
    } else {
        fprintf(fileTerminal,
                "Sub %i made it back to base and fired the payload! Mission success!\n",
                sub.number);
        kill(getppid(), SIGUSR2);
        sleep(1);
        fclose(fileTerminal);
        exit(0);
    }
}

/* -------------------------------------------------------------------------- */
/*  MAIN                                                                      */
/* -------------------------------------------------------------------------- */

int main(void) {
    char command[100];
    char buf[100];

    memset(command, 0, sizeof(command));
    memset(buf, 0, sizeof(buf));

    /* ---------------------------------------------------------------------- */
    /*  Discover available pseudoterminals (/dev/pts/*)                       */
    /* ---------------------------------------------------------------------- */

    int *arrayOfTerminals = (int *)calloc(1, sizeof(int));
    if (!arrayOfTerminals) {
        perror("calloc");
        exit(1);
    }

    char temp[256];
    memset(temp, 0, sizeof(temp));

    snprintf(command, sizeof(command), "ls /dev/pts");

    FILE *fp = popen(command, "r");
    if (fp == NULL) {
        printf("Error with popen.\n");
        exit(1);
    }

    if (!fread(buf, sizeof(char), sizeof(buf), fp)) {
        printf("Error with fread.\n");
        exit(2);
    }

    int countOfArrayOfTerminals = 1;
    int place = 0;

    for (int i = 0; i < (int)strlen(buf); i++) {
        if (strspn(&buf[i], "0123456789")) {
            temp[place] = buf[i];
            place++;
        } else if (buf[i] == 'p') {  // hit "pts" or something else
            i = 0xEFFFFFF;          // break out in original style
        } else if (buf[i] == '\n') {
            if (countOfArrayOfTerminals > 1) {
                arrayOfTerminals = (int *)realloc(arrayOfTerminals,
                                                  countOfArrayOfTerminals * sizeof(int));
                arrayOfTerminals[countOfArrayOfTerminals - 1] = atoi(temp);
                countOfArrayOfTerminals++;
                place = 0;
                memset(temp, 0, sizeof(temp));
            } else {
                arrayOfTerminals[countOfArrayOfTerminals - 1] = atoi(temp);
                countOfArrayOfTerminals++;
                place = 0;
                memset(temp, 0, sizeof(temp));
            }
        }
    }

    fclose(fp);

    /* ---------------------------------------------------------------------- */
    /*  Identify parent terminal (/dev/pts/X)                                 */
    /* ---------------------------------------------------------------------- */

    int terminalsToBeUsed[4] = {0};
    memset(command, 0, sizeof(command));
    memset(buf, 0, sizeof(buf));

    snprintf(command, sizeof(command), "tty");
    fp = popen(command, "r");
    if (fp == NULL) {
        printf("Error with 2nd popen.\n");
        exit(1);
    }

    if (!fread(buf, sizeof(char), sizeof(buf), fp)) {
        printf("Error with 2nd fread.\n");
        exit(2);
    }

    char charParent[256];
    memset(charParent, 0, sizeof(charParent));

    // "/dev/pts/X\n" => start at index 9, exclude trailing newline
    strncpy(charParent, &buf[9], strlen(buf) - 10);
    terminalsToBeUsed[0] = atoi(charParent);

    fclose(fp);

    /* ---------------------------------------------------------------------- */
    /*  Pick 3 other valid terminals for submarines                           */
    /* ---------------------------------------------------------------------- */

    int max = arrayOfTerminals[0];
    for (int i = 0; i < countOfArrayOfTerminals - 1; i++) {
        if (max < arrayOfTerminals[i]) {
            max = arrayOfTerminals[i];
        }
    }

    char terminalToOpen[256];
    memset(terminalToOpen, 0, sizeof(terminalToOpen));

    int terminalPlace = 1;
    for (int i = 0; i < max + 1; i++) {
        if (arrayOfTerminals[i] != terminalsToBeUsed[0]) {
            snprintf(terminalToOpen, sizeof(terminalToOpen), "/dev/pts/%d",
                     arrayOfTerminals[i]);
            fp = fopen(terminalToOpen, "r");
            if (fp != NULL) {
                terminalsToBeUsed[terminalPlace] = arrayOfTerminals[i];
                terminalPlace++;
                fclose(fp);
            }
        }
    }

    if (terminalPlace != 4) {
        printf("Incorrect amount of terminals open. Try again.\n");
        free(arrayOfTerminals);
        exit(3);
    }

    free(arrayOfTerminals);

    /* ---------------------------------------------------------------------- */
    /*  Mission Start Time                                                    */
    /* ---------------------------------------------------------------------- */

    time_t t = time(NULL);
    struct tm tm = *localtime(&t);
    printf("Time and Date of Mission: %d-%02d-%02d %02d:%02d:%02d\n",
           tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday,
           tm.tm_hour, tm.tm_min, tm.tm_sec);

    /* ---------------------------------------------------------------------- */
    /*  Fork 3 Child Processes for Submarines                                 */
    /* ---------------------------------------------------------------------- */

    int PIDs[3];
    int subStatus[3] = {0, 0, 0};
    int *subStatusPtr[3];

    subStatusPtr[0] = &subStatus[0];
    subStatusPtr[1] = &subStatus[1];
    subStatusPtr[2] = &subStatus[2];

    char input[256];
    int subNumber;
    int controlID = getpid();
    int tempPID;

    for (int i = 0; i < 3; i++) {
        if (getpid() == controlID) {
            tempPID = fork();
            if (tempPID == 0) {
                /* Child sees its own pid */
                PIDs[i] = getpid();
            } else {
                /* Parent stores child's pid */
                PIDs[i] = tempPID;
            }
        }
    }

    int sub[3] = {1, 2, 3};

    /* ---------------------------------------------------------------------- */
    /*  Parent Process Logic                                                  */
    /* ---------------------------------------------------------------------- */

    if (getpid() == controlID) {
        /* Store mapping from PIDs -> sub numbers and status array */
        checkSubStatus(PIDs, sub, subStatusPtr, 0, 0);

        /* Handle SIGUSR2 from children with parentWait() */
        signal(SIGUSR2, (fptr)parentWait);

        input[0] = '\0';

        /* Stay in command loop while any sub is still on mission */
        while ((subStatus[0] == 0 || subStatus[1] == 0 || subStatus[2] == 0) &&
               input[0] != 'q') {

            memset(input, 0, sizeof(input));
            subNumber = -1;

            printf("%i, %i, %i\n", subStatus[0], subStatus[1], subStatus[2]);
            printf("Input ln to launch a missile.\n");
            printf("Input rn to refuel the submarine.\n");
            printf("Input sn to scuttle a submarine.\n");
            printf("Where n is the submarine's number.\n");
            printf("Input q to quit.\n");
            printf("Lowercase will only be accepted.\n");

            scanf("%255s", input);
            subNumber = atoi(&input[1]);

            /* Basic validation */
            while (((input[0] != 'l' && input[0] != 'r' && input[0] != 's') ||
                    (subNumber != sub[0] && subNumber != sub[1] && subNumber != sub[2])) &&
                   input[0] != 'q') {
                printf("Wrong input! Try again!\n");
                printf("Input ln to launch a missile.\n");
                printf("Input rn to refuel the submarine.\n");
                printf("Input sn to scuttle a submarine.\n");
                printf("Where n is the submarine's number.\n");
                printf("Input q to quit.\n");
                printf("Lowercase will only be accepted.\n");

                scanf("%255s", input);
                subNumber = atoi(&input[1]);
            }

            /* Commands */
            if (input[0] == 'l') {
                /* launch missile */
                for (int i = 0; i < 3; i++) {
                    if (subNumber == sub[i]) {
                        kill(PIDs[i], SIGUSR1);
                    }
                }
            } else if (input[0] == 'r') {
                /* refuel */
                for (int i = 0; i < 3; i++) {
                    if (subNumber == sub[i]) {
                        kill(PIDs[i], SIGUSR2);
                    }
                }
            } else if (input[0] == 's') {
                /* scuttle submarine */
                for (int i = 0; i < 3; i++) {
                    if (subNumber == sub[i]) {
                        kill(PIDs[i], SIGKILL);
                        wait(NULL);
                        printf("Scuttling sub %i.\n", sub[i]);
                        subStatus[i] = 1;
                    }
                }
            }
        }

        /* ------------------------------------------------------------------ */
        /*  Mission Summary                                                   */
        /* ------------------------------------------------------------------ */

        t = time(NULL);
        tm = *localtime(&t);
        printf("The date and time of the end of the mission: %d-%02d-%02d %02d:%02d:%02d\n",
               tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday,
               tm.tm_hour, tm.tm_min, tm.tm_sec);

        if (subStatus[0] == 2 && subStatus[1] == 2 && subStatus[2] == 2) {
            printf("Mission success! All submarines dropped their payload and made it back to base!\n");
        } else if (input[0] == 'q') {
            for (int i = 0; i < 3; i++) {
                kill(PIDs[i], SIGKILL);
            }
            printf("You quit. Mission failed!\n");
        } else {
            printf("One or more subs failed to complete the mission. Mission failed!\n");
        }

    /* ---------------------------------------------------------------------- */
    /*  Child Process Logic                                                   */
    /* ---------------------------------------------------------------------- */

    } else {
        /* Each child uses its index in PIDs[] to decide which terminal/sub it is */
        if (PIDs[0] == getpid()) {
            sleep(3);
            childSub(terminalsToBeUsed[1], sub[0]);
        } else if (PIDs[1] == getpid()) {
            sleep(6);
            childSub(terminalsToBeUsed[2], sub[1]);
        } else if (PIDs[2] == getpid()) {
            sleep(9);
            childSub(terminalsToBeUsed[3], sub[2]);
        }
    }

    return 0;
}
