/*
 * File: main.c
 * Author:
 * Date:
 * Description:
 */

#include "status.h"

static void Usage(const char* prog) {
    fprintf(stderr, "Usage:\n");
    fprintf(stderr, "  %s <CODE>\n", prog);
    fprintf(stderr, "  %s <LOW>-<HIGH>\n", prog);
    fprintf(stderr, "Examples:\n");
    fprintf(stderr, "  %s 404\n", prog);
    fprintf(stderr, "  %s 200-204\n", prog);
}

// Takes a string and parses it for an integer value. Ignore surrounding whitespace.
static bool ParseInt(const char* s, int* out) {

    return false;
}

int main(int argc, char* argv[]) {
    // int firstNum; 
    printf("what");
    if (argc != 2) {
        Usage(argv[0]); // Calls usage with program name (first argument from CLI)
        return 1;
    }

    char* arg = argv[1]; // argument passed in from CLI

    char* argRec = strchr(arg, '-');
    if (argRec != NULL) { // hyphen detected in the string 
        char* numOnePtr = strtok(arg, "-"); // tokenizes the string, makes a pointer to the first number 
        char* numTwoPtr = strtok(NULL, "-"); // tokenizes the string, makes a pointer to the second number 

        if (numOnePtr != NULL && numTwoPtr != NULL) {
            int firstNum, scndNum;
            bool validNumOne = ParseInt(numOnePtr, &firstNum);
            bool validNumTwo = ParseInt(numTwoPtr, &scndNum);
            if (validNumOne && validNumTwo == true) {
                if (firstNum < scndNum) {
                    PrintRange(stdout, firstNum, scndNum);
                }
                else {
                    // error because num 1 > num 2 
                }
            }
            else {
                //              error because the parsing failed 
            }
        }
        else {
            //error because the ptr returned null values 
        }
    }
    // Detect range "A-B": need to do this with strtok to divide the string based off of the '-' delimiter 
// parse first integer
// parse second integer
// if first < second, then print range
// otherwise print error msg and exit


    else if (argRec == NULL) {
        int snglNum;
        bool validSnglNum = ParseInt(arg, &snglNum);
        if (validSnglNum == false) {
            //error 
        }
        else {
            const StatusEntry* snglNumPtr = LookupStatus(snglNum);
            if (snglNumPtr != NULL) {
                PrintStatus(stdout, snglNumPtr);
            }
        }
    }
    // Single code
// Parse integer
// if invalid int, print error msg and exit
// lookup value in table
// print to stdout

    return 0;
}