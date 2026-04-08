/*TODO (on just code).
-Integration of the time with potentiometers.
-Using the date calculations to multiply by the angle and then simulating
movement when button pressed since it just runs non-stop at the moment (probably
use a keyboard key to test this). -Cleanup this Graphics.c file up to a main.c
and make some more .c and .h files as well as removing more magic numbers that
were used for testing and fix comments to make them better since some are notes
or explanations to remind myself of the code when I would come back later and
for group members when they're reading through. -Update the makefile with
time_calc.c and after cleanup add the new .c files. (probably more I'm
forgetting about).
//Some scaling for different screen resolutions.
* -Maybe planet jpegs if possible?
*/

#include "render_text.h"
#include "time_calc.h"
#include <errno.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>
#include <wiringPi.h>
#include <wiringSerial.h>

#define PLANETS 8
#define PI 3.1415926535897932384626433832795
#define MY_FONT                                                                \
  "/usr/share/fonts/truetype/noto/NotoSansMono-Regular.ttf" // CHECK TO MAKE
                                                            // SURE THE DEFAULT
                                                            // PI HAS IT I
                                                            // DIDN'T INSTALL
                                                            // ANY FONTS AND IT
                                                            // WAS THERE.
#define WIDTH 1920
#define HEIGHT 1080
int drawHeight = 0; //(just for me) 1080 / 4 = 270 so from 265 to 275 draw lines
// i suppose from width to the right.

#define SPEED_MULTIPLIER 0.08
const int drawWidth =
    (WIDTH -
     (WIDTH /
      6)); // this should be 1/6 of the screen over for the white lines/layout
           // for text on the right side of the screen. (for me. It would be
           // 1680 (1675-1685)at the moment for the functions).
bool layout = false;
const int textWidth = drawWidth + 10; // the width on the monitor where the text
                                      // will be for the date parameters.
double angle[8];
int plusCalc, minusCalc;
bool button = false;
bool setup = false; // this will draw the constant things like text and the sun.
                    // (eventually) and then go true.

int center[2]; // int center as an array for the center of the screen.

typedef struct {
  const char *name;
  double distanceFromSun;
  double angle;
  double speed;
  int size;
  SDL_Color color;
} Planet;

void CircleFunction(SDL_Renderer *render, int x, int y, int r,
                    SDL_Color color) {
  SDL_SetRenderDrawColor(render, color.r, color.g, color.b,
                         255); // draws a circle based upon the colour inputted.
  for (int i = -r; i <= r; i++) {
    for (int j = -r; j <= r; j++) {
      if (i * i + j * j <= r * r) {
        SDL_RenderDrawPoint(render, x + i, j + y);
      }
    }
  }
}

void clearPrev(SDL_Renderer *renderer, TTF_Font *font, const char *current,
               const char *future, const char *past, int textWidth) {

  int horizontalLines[] = {270, 540, 810};
  SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
  SDL_RenderClear(renderer);

  SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);

  SDL_RenderDrawLine(renderer, drawWidth, 1, drawWidth, HEIGHT);

  for (int i = 0; i < 3; i++) {
    SDL_RenderDrawLine(renderer, drawWidth, horizontalLines[i], WIDTH,
                       horizontalLines[i]);
  }

  CircleFunction(renderer, center[0], center[1], 25,
                 (SDL_Color){255, 255, 0, 255});
  RenderText(renderer, font, current, future, past, textWidth);

  return;
}

void updatePosition(Planet *p) {
  p->angle += p->speed; // updates the angle relative to the speed.
  if (p->angle >
      2 * PI) // ensures that the angle doesn't exceed 2 * PI since
              // that's a full revolution and subtracts 2*PI if it is.
    p->angle -= 2 * PI;
}

void planetDraw(SDL_Renderer *render, Planet p, int x,
                int y) { // takes the value from updatePosition and updates the
                         // position using cos and sin

  int cx = x + cos(p.angle) * p.distanceFromSun;
  int cy = y + sin(p.angle) * p.distanceFromSun;

  CircleFunction(render, cx, cy, p.size, p.color);
}

    int q = 0;



int main() {
  int serial_port;

  if ((serial_port = serialOpen("/dev/ttyACM0", 9600)) < 0) {
    // fprintf(stderr, "Unable to open serial device : %s\n", strerror(errno));
    return 1;
  }
  if (wiringPiSetup() == -1) {
    // fprintf(stderr, "Unable to start wiringPi: %s\n", stderr(errno));
    return 1;
  }
  printf("Serial port opened successfully. Reading data ... \n");

  char buf[100];
  int i = 0;

  if (SDL_Init(SDL_INIT_VIDEO) < 0) {
    printf("SDL Init Failed: %s\n", SDL_GetError());
    return EXIT_FAILURE;
  }

  SDL_Window *window = SDL_CreateWindow("Planetarium", SDL_WINDOWPOS_CENTERED,
                                        SDL_WINDOWPOS_CENTERED, WIDTH,
                                        HEIGHT, // Window width and height.
                                        SDL_WINDOW_FULLSCREEN);

  if (TTF_Init() < 0) {
    SDL_Quit();
    return EXIT_FAILURE;
  }
  SDL_Renderer *renderer =
      SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);

  // FUNCTION THAT RETURNS TIME SINCE JANUARY 1 1970 USED TO MULTIPLY BY PLANET
  // SPEED TO SET COORDINATES.

  time_t currentDate;
  time(&currentDate);
  long long timeSinceEpoch = (long long)currentDate;
  int daysSinceEpoch = timeSinceEpoch / SECONDS_IN_DAY;

  Planet planets[] = {
      // Initialize the planets with distance from sun, initial angle (based
      // upon real time), orbit speed, size and colour. //REMEMBER TO CHANGE
      // BACK
      // TO REAL TIME THIS IS FAST FOR TESTING.

      {"Mercury", 60, 0, 4.091, 4, {183, 184, 185, 255}},
      {"Venus", 90, 0, 1.6, 6, {248, 226, 176, 255}},
      {"Earth", 130, 0, 0.985626, 6, {0, 100, 255, 255}},
      {"Mars", 170, 0, 0.5263, 5, {173, 98, 60, 255}},
      {"Jupiter", 240, 0, 0.0831, 14, {227, 220, 209, 255}},
      {"Saturn", 310, 0, 0.03346, 12, {206, 184, 184, 255}},
      {"Uranus", 380, 0, 0.01173, 9, {175, 229, 238, 255}},
      {"Neptune", 450, 0, 0.00598, 9, {91, 93, 223, 255}}

  };

  for (int i = 0; i < PLANETS;
       i++) { // takes days since epoch time and multiplies it by the orbital
              // speed of each planet.
    double angleCalculated = fmod(daysSinceEpoch * planets[i].speed, 2 * PI);

    if (angleCalculated < 0)
      angleCalculated += 2 * PI;
    planets[i].angle = angleCalculated;
  }

  char current[25];
  char future[25];
  char past[25];
  char simulated[25];
  int plusDays, minusDays;

  plusDays = 1000;
  minusDays = 1000;

  timeCalculation(current, future, past, plusDays, minusDays);

  // DEBUGGING
  printf("Current date:        %s\n", current);
  printf(" + %d days:      %s\n", plusDays, future);
  printf(" - %d days:      %s\n", minusDays, past);
  int simulatedDays = (timeSinceEpoch - (minusDays * SECONDS_IN_DAY));
  formatDate(simulatedDays, simulated);

  bool running = true;
  SDL_Event event;
  center[0] = drawWidth / 2;
  center[1] = HEIGHT / 2;

  TTF_Font *font = TTF_OpenFont(MY_FONT, 24);

  clearPrev(renderer, font, current, future, past, textWidth);

  while (running) {

    if(serialDataAvail(serial_port)){
    while (serialDataAvail(serial_port)) {
      char c = serialGetchar(serial_port);
      if (c == '\n')
        break;
      buf[i++] = c;
    }
    buf[i] = '\0';
    printf("Received: %s\n", buf);
    delay(1000);

    char *tokens[20];

    char *token;

    token = strtok(buf, "!");

    while (token != NULL) {
      tokens[q] = token;
      q++;

      token = strtok(NULL, "!");
    }
    if (q == 3) {
      button = true;
      printf("\nStart button\n");
    }

    plusDays = atoi(tokens[0]);
    minusDays = atoi(tokens[1]);
}

    while (SDL_PollEvent(&event)) {
      if (event.type == SDL_QUIT) {
        running = false;
      } else if (event.type == SDL_KEYDOWN) {
        if (event.key.keysym.sym == SDLK_q ||
            event.key.keysym.sym == SDLK_ESCAPE) {
          running = false;
        }
      }
    }
    clearPrev(renderer, font, current, future, past, textWidth);

    if (!font) {
      printf("Failed to load font: %s\n", TTF_GetError());
      return EXIT_FAILURE;
    }

    RenderText(renderer, font, current, future, past, textWidth);

    if (button == true) {
      simulated[0] = "\0";
      int start = daysSinceEpoch - minusDays;
      int finish = daysSinceEpoch + plusDays;

      while (start < finish) {
        clearPrev(renderer, font, current, future, past, textWidth);
        simulatedDate(renderer, font, simulated, textWidth);

        while (SDL_PollEvent(&event)) {
          if (event.type == SDL_QUIT) {
            running = false;
          } else if (event.type == SDL_KEYDOWN) {
            if (event.key.keysym.sym == SDLK_q ||
                event.key.keysym.sym == SDLK_ESCAPE) {
              running = false;
            }
          }
        }

        if (!running)
          break; /*** fix syntax***/

        for (int i = 0; i < PLANETS; i++) {
          double angleCalculated =
              fmod(start * planets[i].speed * SPEED_MULTIPLIER, 2 * PI);
          if (angleCalculated < 0)
            angleCalculated += 2 * PI;
          if (angleCalculated < 0) {
            angleCalculated += 2 * PI;
          }
          planets[i].angle = angleCalculated;
          planetDraw(renderer, planets[i], center[0], center[1]);
        }
        start++;

        SDL_RenderPresent(renderer);
        SDL_Delay(1);
        simulatedDays = simulatedDays + SECONDS_IN_DAY;
        formatDate(simulatedDays, simulated);
        simulatedDate(renderer, font, simulated, textWidth);
      }

      serialPuts(serial_port, "Hi");
        delay(1000); 
      buf[0] = '\0'; // clears the buffer. need to do this at end
      tcflush(serial_port, TCIOFLUSH);
      q = 0;
      i = 0;
      button = false;
    }
    if (button == false) {
      // strncpy(simulated, "Not Currently Simulating", 24);
      // simulated[24] = '\0';
      // simulatedDate(renderer, font, simulated, textWidth);

      for (int i = 0; i < PLANETS; i++) {
        double angleCalculated = fmod(daysSinceEpoch * planets[i].speed, 360);
        if (angleCalculated < 0) {
          angleCalculated += 2 * PI;
        }
        planets[i].angle = angleCalculated;
        planetDraw(renderer, planets[i], center[0], center[1]);
        // updatePosition(&planets[i]);
      }
    }

    SDL_RenderPresent(renderer);
    SDL_Delay(1); // 16 will give ~60fps if we are having issues can cut to 33
                  // for 30fps and it will still be fairly smooth.
                  
                  
      serialPuts(serial_port, "Hi");
        delay(1000); 
      buf[0] = '\0'; // clears the buffer. need to do this at end
      tcflush(serial_port, TCIOFLUSH);
      q = 0;
      i = 0;
  }

  SDL_DestroyRenderer(renderer);
  SDL_DestroyWindow(window);
  SDL_Quit();
  TTF_CloseFont(font);
  TTF_Quit();

  return 0;
}
// MAKE FILE

/*
# A simple Makefile for compiling small SDL projects

# set the compiler
CC := gcc

# set the compiler flags
CFLAGS := `sdl2-config --libs --cflags` -ggdb3 -O0 --std=c99 -Wall -lSDL2_image
-lSDL2_ttf -lm

# add header files here
HDRS :=

# add source files here
<<<<<<< HEAD
SRCS := Graphics.c
=======
SRCS := Graphics.c time_calc.c
>>>>>>> 570d761 (Added function that calculats +/- x days)

# generate names of object files
OBJS := $(SRCS:.c=.o)

# name of executable
EXEC := planetarium

# default recipe
all: $(EXEC)

# recipe for building the final executable
$(EXEC): $(OBJS) $(HDRS) makefile
        $(CC) -o $@ $(OBJS) $(CFLAGS)

# recipe for building object files
#$(OBJS): $(@:.o=.c) $(HDRS) makefile
#	$(CC) -o $@ $(@:.o=.c) -c $(CFLAGS)

# recipe to clean the workspace
clean:
        rm -f $(EXEC) $(OBJS)

.PHONY: all clean
*/

/*OLD PLANET SCALING FOR TESTING WHERE ITS NOT GOING AT 47,000 KM/H

    Planet planets[] ={ //Initialize the planets with distance from sun, initial
angle (will change when adding real time), speed around the sun, size and
colour.
        {"Mercury", 60, 0, 0.05, 4, {183, 184, 185, 255}},
        {"Venus", 90, 0, 0.01667, 6 ,{248, 226, 176, 255}},
        {"Earth", 130, 0, 0.01, 6, {0, 100, 255, 255}},
        {"Mars", 170, 0,  0.005, 5, {173,98, 60, 255}},
        {"Jupiter", 240, 0, 0.00084, 14, {227, 220, 209, 255}},
        {"Saturn", 310, 0, 0.0003898, 12, {206, 184, 184, 255}},
        {"Uranus", 380, 0, 0.0001905, 9, {175, 229, 238, 255}},
        {"Neptune", 450,0, 0.00006068, 9, {91, 93, 223, 255}}
    };

*CURRENT PLANET SCALING FOR ACTUAL PROJECT.
*     Planet planets[] ={ //Initialize the planets with distance from sun,
initial angle (will change when adding real time), speed around the sun, size
and colour.
        {"Mercury", 60, 0, 4.091, 4, {183, 184, 185, 255}},
        {"Venus", 90, 0, 1.6, 6 ,{248, 226, 176, 255}},
        {"Earth", 130, 0, 0.985626, 6, {0, 100, 255, 255}},
        {"Mars", 170, 0, 0.5263, 5,{173,98, 60, 255}},
        {"Jupiter", 240, 0, 0.0831, 14, {227, 220, 209, 255}},
        {"Saturn", 310, 0, 0.03346, 12, {206, 184, 184, 255}},
        {"Uranus", 380, 0, 0.01173, 9, {175, 229, 238, 255}},
        {"Neptune", 450,0, 0.00598, 9, {91, 93, 223, 255}}
    };
    *
    * */






// /*
//  * File: main.c
//  * Author:
//  * Date:
//  * Description:
//  */

// #include "status.h"

// static void Usage(const char* prog) {
//     fprintf(stderr, "Usage:\n");
//     fprintf(stderr, "  %s <CODE>\n", prog);
//     fprintf(stderr, "  %s <LOW>-<HIGH>\n", prog);
//     fprintf(stderr, "Examples:\n");
//     fprintf(stderr, "  %s 404\n", prog);
//     fprintf(stderr, "  %s 200-204\n", prog);
// }

// // Takes a string and parses it for an integer value. Ignore surrounding whitespace.
// static bool ParseInt(const char* s, int* out) {

//     return false;
// }

// int main(int argc, char* argv[]) {
//     // int firstNum; 
//     printf("what");
//     if (argc != 2) {
//         Usage(argv[0]); // Calls usage with program name (first argument from CLI)
//         return 1;
//     }

//     char* arg = argv[1]; // argument passed in from CLI

//     char* argRec = strchr(arg, '-');
//     if (argRec != NULL) { // hyphen detected in the string 
//         char* numOnePtr = strtok(arg, "-"); // tokenizes the string, makes a pointer to the first number 
//         char* numTwoPtr = strtok(NULL, "-"); // tokenizes the string, makes a pointer to the second number 

//         if (numOnePtr != NULL && numTwoPtr != NULL) {
//             int firstNum, scndNum;
//             bool validNumOne = ParseInt(numOnePtr, &firstNum);
//             bool validNumTwo = ParseInt(numTwoPtr, &scndNum);
//             if (validNumOne && validNumTwo == true) {
//                 if (firstNum < scndNum) {
//                     PrintRange(stdout, firstNum, scndNum);
//                 }
//                 else {
//                     // error because num 1 > num 2 
//                 }
//             }
//             else {
//                 //              error because the parsing failed 
//             }
//         }
//         else {
//             //error because the ptr returned null values 
//         }
//     }
//     // Detect range "A-B": need to do this with strtok to divide the string based off of the '-' delimiter 
// // parse first integer
// // parse second integer
// // if first < second, then print range
// // otherwise print error msg and exit


//     else if (argRec == NULL) {
//         int snglNum;
//         bool validSnglNum = ParseInt(arg, &snglNum);
//         if (validSnglNum == false) {
//             //error 
//         }
//         else {
//             const StatusEntry* snglNumPtr = LookupStatus(snglNum);
//             if (snglNumPtr != NULL) {
//                 PrintStatus(stdout, snglNumPtr);
//             }
//         }
//     }
//     // Single code
// // Parse integer
// // if invalid int, print error msg and exit
// // lookup value in table
// // print to stdout

//     return 0;
// }
