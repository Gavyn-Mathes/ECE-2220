/*
    Gavyn Mathes
    Date: 4/25/2023
    The purpose of this program was to understand forking, timing, and signaling.
    Bugs:   If two child processes finish at the same time. Sometimes it bugs out the parent terminal
            Also, The implicit warning of wait(&status). I don't know why that is happening. If wait does not have a parameter it does not say that.
            Also, have to input another option once all subs either crashed or made it back to base to generate ending data.
            Also, if you do not wait for the process to start and you send a signal it stalls the process
            Also, when you send a signal sometimes it does not continue to print in increments of three and prints one a or two second earlier then starts printing in threes again.
    Assumptions:    Clueless on whether the tank was supposed to be randomly filled or to its original value. I did original value. The word document said both.
*/

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/time.h>
#include <time.h>
#include <signal.h>
typedef void (*fptr)(int);

/*
    Submarine:  int fuel - is the amount of fuel left
                int missiles - the amount of missiles left
                int distance - distance left to or from base
                int number - number associated with the sub
*/
struct submarine {
    int fuel;
    int missiles;
    int distance;
    int number;
};

//  Arguments:  struct submarine* subPtr - the address to the sub
//              FILE * fp - pointer to the file
//              int flag - what type of if statement to do
//  Return:     None
//  Purpose:    Statics save the value so that we can pass values like global variables. Handles SIGUSR1 and SIGUSR2 functions.
void updateSubData(struct submarine* subPtr, FILE * fp, int flag) {
    static struct submarine* staticSubPtr;
    static int fuelTankSize;
    static FILE *staticFP;
    // stores the value
    if (subPtr != 0) {
        staticSubPtr = subPtr;
        fuelTankSize = staticSubPtr->fuel;
    }
    if (fp != 0) {
        staticFP = fp;
    }
    // flag == 0 means sigusr1
    if (flag == 0) {
        if (staticSubPtr->missiles > 0) {
            staticSubPtr->missiles = staticSubPtr->missiles - 1;
            fprintf(staticFP, "Sub %i just launched a missile!\n", staticSubPtr->number);
            if (staticSubPtr->missiles == 0) {
                fprintf(staticFP, "Launched all missiles. Returning to base!\n");
            }
        } else if (staticSubPtr->missiles == 0) {
            fprintf(staticFP, "Sub %i is out of missiles to launch!\n", staticSubPtr->number);
        }
    }
    // flag == 1 means sigusr2
    if (flag == 1) {
        staticSubPtr->fuel = fuelTankSize;
        fprintf(staticFP, "Sub %i just refueled!\n", staticSubPtr->number);
    }
}

//  Arguments:  int signum
//  Return:     None
//  Purpose:    calls updateSubData so that you can do stuff communicate with data. Has flag to 0 so that it knows its sigusr1
void signalSub1(int signum) {
    updateSubData(0, 0, 0);
}

//  Arguments:  int signum
//  Return:     None
//  Purpose:    calls updateSubData so that you can do stuff communicate with data. Has flag to 1 so that it knows its sigusr2
void signalSub2(int signum) {
    updateSubData(0, 0, 1);
}

//  Arguments:  int PIDs[3] - PIDs of child processes
//              int subs[3] - sub number of child process
//              int subStatusPtr[3] - allows you to update the status of the subs
//              int PID - PID of the process calling it
//              int status - status of the sub (1 crashed 0 not crashed)
//  Return:     None
//  Purpose:    Similar to updateSubData except first it is called by the parent process to initialize everything.
//              Then called by the child processes to do data. Statics save the data as if global and allows for communication.
void checkSubStatus(int PIDs[3], int subs[3], int *subStatusPtr[3], int PID, int status) {
    static int staticPIDs[3];
    static int staticSubs[3];
    static int *staticSubStatusPtr[3];
    static int staticSubStatusPtrFlag = 0;
    int exit_byte = status >> 8;
    // save data if parent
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
    if (staticSubStatusPtrFlag == 0) {
        staticSubStatusPtr[0] = subStatusPtr[0];
        staticSubStatusPtr[1] = subStatusPtr[1];
        staticSubStatusPtr[2] = subStatusPtr[2];
        staticSubStatusPtrFlag = 1;
    }
    // run if child process
    if (PID != 0) {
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

//  Arguments:  int signum
//  Return:     None
//  Purpose:    calls checkSubStatus. also makes sure first three arguments are 0 to not overwrite the statics
void parentWait(int signum) {
    int status, PID;
    PID = wait(&status);
    int randomPIDs[3] = {0, 0, 0};
    int subs[3] = {0, 0, 0};
    int* subStatusPtr[3] = {0, 0, 0};
    checkSubStatus(randomPIDs, subs, subStatusPtr, PID, status);
}

//  Arguments:  int signum
//  Return:     None
//  Purpose:    Forces child exit
void childExit(int signum) {
    sleep(1);
    exit(0);
}

//  Arguments:  int terminal - terminal you are printing to
//              int subNumber - the sub number (1-3)
//  Return:     None
//  Purpose:    the child processes. Does all data management in this function
void childSub(int terminal, int subNumber) {
    // Set up alarm and time
    int totalAlarmTime = 0xFFFFFF;
    alarm(totalAlarmTime);
    time_t subTime = time(NULL);
    struct tm tmSubTime = *localtime(&subTime);

    // create path to terminal
    char terminalPath[256];
    FILE * fileTerminal;
    sprintf(terminalPath, "/dev/pts/%i", terminal);
    fileTerminal = fopen(terminalPath, "w");
    fprintf(fileTerminal, "\n");

    // initalize variables needed
    struct submarine sub;
    struct submarine* subPtr;
    subPtr = &sub;
    sub.fuel = rand()%4000 + 1000;
    sub.missiles = rand()%5+6;
    sub.distance = 0;
    sub.number = subNumber;

    // make sure to set up and save data for static variables. 2 makes sure the signals do not trigger
    updateSubData(subPtr, fileTerminal, 2);
    while(sub.fuel > 0 && (sub.missiles > 0 || sub.distance > 0)) {
        // set up signals
        signal(SIGUSR1, (fptr)signalSub1);
        signal(SIGUSR2, (fptr)signalSub2);
        signal(SIGKILL, (fptr)childExit);
        sleep(1);
        int tempAlarm = alarm(0);
        int measuredAlarm = totalAlarmTime - tempAlarm;
        alarm(tempAlarm);
        // subtract fuel every second
        sub.fuel = sub.fuel - (rand()%100+100);
        if (sub.fuel < 500) {
            fprintf(fileTerminal, "Sub %i is almost out of fuel!\n", sub.number);
        }
        // change distance every two secodns
        if (measuredAlarm%2 == 0 && sub.missiles > 0) {
            sub.distance = sub.distance + (rand()%5 + 5);
        } else if (measuredAlarm%2 == 0 && sub.missiles == 0) {
            sub.distance = sub.distance - (rand()%5 + 3);
        }
        // print values every three seconds
        if (measuredAlarm%3 == 0) {
            // makes sure no negative numbers. Cause that is weird
            if (sub.fuel < 0) {
                sub.fuel = 0;
            }
            if (sub.distance < 0) {
                sub.distance = 0;
            }
            // print time and values
            subTime = time(NULL);
            tmSubTime = *localtime(&subTime);
            fprintf(fileTerminal, "Time: %02d:%02d:%02d\n", tmSubTime.tm_hour, tmSubTime.tm_min, tmSubTime.tm_sec);
            fprintf(fileTerminal, "Sub %i to base, %i gallons left, %i missiles left, %i miles from base.\n", sub.number, sub.fuel, sub.missiles, sub.distance);
        }
    }
    // sub crashes if fuel is less than or equal 0
    if (sub.fuel <= 0) {
        fprintf(fileTerminal, "Sub %i is dead in the water. Mission Failed!\n", sub.number);
        kill(getppid(), SIGUSR2);
        sleep(1);
        exit(1);
    } else {
        fprintf(fileTerminal, "Sub %i made it back to base and fired the payload! Mission success!\n", sub.number);
        kill(getppid(), SIGUSR2);
        sleep(1);
        exit(0);
    }
    fclose(fileTerminal);
}

int main() {
    char command[100];
    memset(&command, 0, 100);
    char buf[100];
    memset(&buf, 0, 100);
    int *arrayOfTerminals = (int *)calloc(1, sizeof(int));
    char temp[256];
    sprintf(command, "ls /dev/pts");
    
    // read in terminals besides ptmx
    FILE* fp = popen(command, "r");
    if (fp == NULL) {
        printf("Error with popen.\n");
        exit(1);
    } 

    if (!fread(buf, sizeof(char), 100, fp)) {
        printf("Error with fread.\n");
        exit(2);
    }

    int countOfArrayOfTerminals = 1; 
    int place = 0;
    for (int i = 0; i < strlen(buf); i++) {
        if (strspn(&buf[i], "0123456789")) {
            temp[place] = buf[i];
            place++;
        } else if (buf[i] == 'p') {
            i = 0xEFFFFFF;
        } else if (buf[i] == '\n') {
            if (countOfArrayOfTerminals > 1) {
                arrayOfTerminals = (int *)realloc(arrayOfTerminals, countOfArrayOfTerminals*sizeof(int));
                arrayOfTerminals[countOfArrayOfTerminals - 1] = atoi(temp);
                countOfArrayOfTerminals++;
                place = 0;
                memset(&temp, 0, 256);
            } else {
                arrayOfTerminals[countOfArrayOfTerminals - 1] = atoi(temp);
                countOfArrayOfTerminals++;
                place = 0;
                memset(&temp, 0, 256);
            }
        }
    }

    fclose(fp);

    // Find parent terminal
    int terminalsToBeUsed[4];
    memset(&command, 0, 100);
    memset(&buf, 0, 100);
    sprintf(command, "tty");
    fp = popen(command, "r");
    if (fp == NULL) {
        printf("Error with 2nd popen.\n");
        exit(1);
    } 

    if (!fread(buf, sizeof(char), 100, fp)) {
        printf("Error with 2nd fread.\n");
        exit(2);
    }
    char charParent[256];
    memset(&charParent, 0, 256);
    strncpy(charParent, &buf[9], strlen(buf) - 10);
    terminalsToBeUsed[0] = atoi(charParent);
    fclose(fp);

    // Find other 3 terminals
    // First find highest terminals to check.
    int max = arrayOfTerminals[0];
    for (int i = 0; i < countOfArrayOfTerminals - 1; i++) {
        if (max < arrayOfTerminals[i]) {
            max = arrayOfTerminals[i];
        }
    }
    char terminalToOpen[256];
    memset(terminalToOpen, 0, 256);
    int terminalPlace = 1;
    for (int i = 0; i < max + 1; i++) {
        if (arrayOfTerminals[i] != terminalsToBeUsed[0]) {
            sprintf(terminalToOpen, "/dev/pts/%i", arrayOfTerminals[i]);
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
        exit(3);
    }

    // Get time of day
    int PIDs[3];
    time_t t = time(NULL);
    struct tm tm = *localtime(&t);
    printf("Time and Date of Mission: %d-%02d-%02d %02d:%02d:%02d\n", tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday, tm.tm_hour, tm.tm_min, tm.tm_sec);

    // Begin forking and creating variables to pass data between processes
    int subStatus[3] = {0, 0, 0};
    int *subStatusPtr[3];
    subStatusPtr[0] = &subStatus[0];
    subStatusPtr[1] = &subStatus[1];
    subStatusPtr[2] = &subStatus[2];
    char input[256];
    int subNumber;
    int controlID = getpid();
    int tempI;
    for (int i = 0; i < 3; i++) {
        if (getpid() == controlID) {
            tempI = fork();
            if (tempI == 0) {
                PIDs[i] = getpid();
            } else {
                PIDs[i] = tempI;
            }
        }
    }
    int sub[3] = {1, 2, 3};
    // if parent
    if (getpid() == controlID) {
        checkSubStatus(PIDs, sub, subStatusPtr, 0, 0);
        signal(SIGUSR2, (fptr)parentWait);
        while ((subStatus[0] == 0 || subStatus[1] == 0 || subStatus[2] == 0) && input[0] != 'q') { // stay in loop if still on the mission
            memset(input, 0, 256*sizeof(char));
            subNumber = -1;
            printf("%i, %i, %i\n", subStatus[0], subStatus[1], subStatus[2]);
            printf("Input ln to launch a missle.\n");
            printf("Input rn to refuel the submarine.\n");
            printf("Input sn to scuttle a submarine.\n");
            printf("Where n is the submarine's number.\n");
            printf("Input q to quit.\n");
            printf("Lowercase will only be accepted.\n");
            scanf("%s", input);
            subNumber = atoi(&input[1]);
            // validation check
            while (((input[0] != 'l' && input[0] != 'r' && input[0] != 's') || (subNumber != sub[0] && subNumber != sub[1] && subNumber != sub[2])) && input[0] != 'q') {
                printf("Wrong input! Try again!\n");
                printf("Input ln to launch a missle.\n");
                printf("Input rn to refuel the submarine.\n");
                printf("Input sn to scuttle a submarine.\n");
                printf("Where n is the submarine's number.\n");
                printf("Input q to quit.\n");
                printf("Lowercase will only be accepted.\n");
                scanf("%s", input);
                subNumber = atoi(&input[1]);
            }
            // launch missile
            if (input[0] == 'l') {
                for (int i = 0; i < 3; i++) {
                    if (subNumber == sub[i]) {
                        kill(PIDs[i], SIGUSR1);
                    }
                }
            // refuel
            } else if (input[0] == 'r') {
                for (int i = 0; i < 3; i++) {
                    if (subNumber == sub[i]) {
                        kill(PIDs[i], SIGUSR2);
                    }
                }
            // scuttle sub
            } else if(input[0] == 's') {
                for (int i = 0; i < 3; i++) {
                    if (subNumber == sub[i]) {
                        kill(PIDs[i], SIGKILL);
                        wait();
                        printf("Scuttling sub %i.\n", sub[i]);
                        subStatus[i] = 1;
                    }
                }
            }
        }
        // print needed values if success or not
        t = time(NULL);
        tm = *localtime(&t);
        printf("The date and time of the end of the mission: %d-%02d-%02d %02d:%02d:%02d\n", tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday, tm.tm_hour, tm.tm_min, tm.tm_sec);
        if (subStatus[0] == 2 && subStatus[1] == 2 && subStatus[2] == 2) {
            printf("Mission success all submarines dropped there payload and made it back to base!\n");
        } else if(input[0] == 'q') {
            for (int i = 0; i < 3; i++) {
                kill(PIDs[i], SIGKILL);
            }
            printf("You quit. Mission failed!\n");
        } 
        else {
            printf("One or more subs failed to complete the mission. Mission failed!\n");
        }
    // child processes
    } else {    
        if (PIDs[0] == getpid()) {
            sleep(3);
            childSub(terminalsToBeUsed[1], sub[0]);
        }
        else if (PIDs[1] == getpid()) {
            sleep(6);
            childSub(terminalsToBeUsed[2], sub[1]);
        }
        else if (PIDs[2] == getpid()) {
            sleep(9);
            childSub(terminalsToBeUsed[3], sub[2]);
        }
    }
    return 0;
}