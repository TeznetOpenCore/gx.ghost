/*
====================================================================
 CHICAGO / SUBURBAN TEXT ROUTER
 ESP32 + SSD1306 + 4x4 KEYPAD + RYLR896
====================================================================

 NO LOCATION CODES REQUIRED

 HOME:
   A = CHOOSE START
   B = CHOOSE DESTINATION
   C = CALCULATE ROUTE
   D = SHOW LOCATIONS

 START / DESTINATION MENU:
   8 = PREVIOUS
   2 = NEXT
   # = SELECT
   * = CANCEL
   D = HOME

 ROUTE:
   8 = PREVIOUS STEP
   2 = NEXT STEP
   D = HOME
   * = HOME

====================================================================
*/


// ================================================================
// LIBRARIES
// ================================================================

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "Adafruit_Keypad.h"


// ================================================================
// OLED
// ================================================================

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C

#define SDA_PIN 21
#define SCL_PIN 22

Adafruit_SSD1306 display(
  SCREEN_WIDTH,
  SCREEN_HEIGHT,
  &Wire,
  OLED_RESET
);


// ================================================================
// LORA
// ================================================================

#define RXD1 5
#define TXD1 4


// ================================================================
// KEYPAD
// ================================================================

const byte ROWS = 4;
const byte COLS = 4;

char keys[ROWS][COLS] = {
  {'1','2','3','A'},
  {'4','5','6','B'},
  {'7','8','9','C'},
  {'*','0','#','D'}
};

byte rowPins[ROWS] = {
  23,
  26,
  25,
  27
};

byte colPins[COLS] = {
  32,
  13,
  12,
  19
};

Adafruit_Keypad customKeypad =
  Adafruit_Keypad(
    makeKeymap(keys),
    rowPins,
    colPins,
    ROWS,
    COLS
  );


// ================================================================
// LOCATION
// ================================================================

struct Location {

  const char* name;

  const char* area;

};


// ================================================================
// 33 LOCATIONS
// ================================================================

Location locations[] = {

  {"CHICAGO",        "CENTER"},
  {"EVANSTON",       "NORTH"},
  {"SKOKIE",         "NORTHWEST"},
  {"OAK PARK",       "WEST"},
  {"ROSEMONT",       "NORTHWEST"},
  {"DES PLAINES",    "NORTHWEST"},
  {"ARLINGTON HTS",  "NORTHWEST"},
  {"PALATINE",       "NORTHWEST"},
  {"SCHAUMBURG",     "WEST"},
  {"ELGIN",          "FAR WEST"},
  {"WHEATON",        "WEST"},
  {"NAPERVILLE",     "WEST"},
  {"AURORA",         "FAR WEST"},
  {"JOLIET",         "SOUTHWEST"},
  {"PLAINFIELD",     "SOUTHWEST"},
  {"BOLINGBROOK",    "SOUTHWEST"},
  {"ROMEOVILLE",     "SOUTHWEST"},
  {"LEMONT",         "SOUTHWEST"},
  {"OAK LAWN",       "SOUTHWEST"},
  {"TINLEY PARK",    "SOUTH"},
  {"ORLAND PARK",    "SOUTHWEST"},
  {"WAUKEGAN",       "NORTH"},
  {"GURNEE",         "NORTH"},
  {"KENOSHA",        "NORTH"},
  {"RACINE",         "NORTH"},
  {"MILWAUKEE",      "NORTH"},
  {"ROCKFORD",       "NORTHWEST"},
  {"DEKALB",         "WEST"},
  {"KANKAKEE",       "SOUTH"},
  {"GARY",           "SOUTHEAST"},
  {"HAMMOND",        "SOUTHEAST"},
  {"VALPARAISO",     "SOUTHEAST"},
  {"MICHIGAN CITY",  "SOUTHEAST"}

};

const int LOCATION_COUNT =
  sizeof(locations) / sizeof(locations[0]);


// ================================================================
// ROAD EDGE
// ================================================================

struct RoadEdge {

  int from;

  int to;

  const char* road;

  const char* direction;

  float miles;

  float speed;

};


// ================================================================
// ROAD NETWORK
// ================================================================
//
// This is the embedded major-road network.
// It is NOT a complete street-by-street Chicago map.
//
// The routing engine uses these connected road segments.
// ================================================================

RoadEdge roads[] = {

  // --------------------------------------------------------------
  // I-90
  // --------------------------------------------------------------

  {26, 9, "I-90", "EAST", 38.0, 65},
  {9,  8, "I-90", "EAST", 18.0, 60},
  {8,  4, "I-90", "EAST", 12.0, 60},
  {4,  0, "I-90", "EAST", 18.0, 55},

  {0, 4, "I-90", "WEST", 18.0, 55},
  {4, 8, "I-90", "WEST", 12.0, 60},
  {8, 9, "I-90", "WEST", 18.0, 60},
  {9, 26, "I-90", "WEST", 38.0, 65},


  // --------------------------------------------------------------
  // I-94
  // --------------------------------------------------------------

  {4, 2, "I-94", "NORTH", 9.0, 50},
  {2, 1, "I-94", "NORTH", 8.0, 50},
  {1, 21, "I-94", "NORTH", 24.0, 55},
  {21, 22, "I-94", "NORTH", 8.0, 55},
  {22, 23, "I-94", "NORTH", 25.0, 60},
  {23, 24, "I-94", "NORTH", 22.0, 60},
  {24, 25, "I-94", "NORTH", 38.0, 60},

  {25, 24, "I-94", "SOUTH", 38.0, 60},
  {24, 23, "I-94", "SOUTH", 22.0, 60},
  {23, 22, "I-94", "SOUTH", 25.0, 60},
  {22, 21, "I-94", "SOUTH", 8.0, 55},
  {21, 1, "I-94", "SOUTH", 24.0, 55},
  {1, 2, "I-94", "SOUTH", 8.0, 50},
  {2, 4, "I-94", "SOUTH", 9.0, 50},


  // --------------------------------------------------------------
  // I-294
  // --------------------------------------------------------------

  {4, 5, "I-294", "NORTH", 7.0, 55},
  {5, 6, "I-294", "NORTH", 10.0, 60},
  {6, 7, "I-294", "NORTH", 6.0, 60},
  {7, 21, "I-294", "NORTH", 20.0, 60},

  {21, 7, "I-294", "SOUTH", 20.0, 60},
  {7, 6, "I-294", "SOUTH", 6.0, 60},
  {6, 5, "I-294", "SOUTH", 10.0, 60},
  {5, 4, "I-294", "SOUTH", 7.0, 55},


  // --------------------------------------------------------------
  // I-355
  // --------------------------------------------------------------

  {8, 7, "I-355", "NORTH", 13.0, 60},
  {7, 6, "I-355", "NORTH", 8.0, 60},

  {8, 10, "I-355", "SOUTH", 18.0, 60},
  {10, 15, "I-355", "SOUTH", 12.0, 60},
  {15, 16, "I-355", "SOUTH", 8.0, 60},
  {16, 17, "I-355", "SOUTH", 8.0, 60},
  {17, 13, "I-355", "SOUTH", 15.0, 55},

  {13, 17, "I-355", "NORTH", 15.0, 55},
  {17, 16, "I-355", "NORTH", 8.0, 60},
  {16, 15, "I-355", "NORTH", 8.0, 60},
  {15, 10, "I-355", "NORTH", 12.0, 60},
  {10, 8, "I-355", "NORTH", 18.0, 60},


  // --------------------------------------------------------------
  // I-88
  // --------------------------------------------------------------

  {8, 10, "I-88", "EAST", 18.0, 65},
  {10, 11, "I-88", "WEST", 10.0, 60},
  {11, 12, "I-88", "WEST", 12.0, 60},
  {12, 27, "I-88", "WEST", 35.0, 65},

  {27, 12, "I-88", "EAST", 35.0, 65},
  {12, 11, "I-88", "EAST", 12.0, 60},
  {11, 10, "I-88", "EAST", 10.0, 60},
  {10, 8, "I-88", "WEST", 18.0, 65},


  // --------------------------------------------------------------
  // I-55
  // --------------------------------------------------------------

  {0, 18, "I-55", "SOUTH", 18.0, 55},
  {18, 17, "I-55", "SOUTH", 17.0, 55},
  {17, 16, "I-55", "SOUTH", 8.0, 55},
  {16, 13, "I-55", "SOUTH", 18.0, 60},

  {13, 16, "I-55", "NORTH", 18.0, 60},
  {16, 17, "I-55", "NORTH", 8.0, 55},
  {17, 18, "I-55", "NORTH", 17.0, 55},
  {18, 0, "I-55", "NORTH", 18.0, 55},


  // --------------------------------------------------------------
  // I-57
  // --------------------------------------------------------------

  {0, 19, "I-57", "SOUTH", 25.0, 60},
  {19, 28, "I-57", "SOUTH", 42.0, 60},

  {28, 19, "I-57", "NORTH", 42.0, 60},
  {19, 0, "I-57", "NORTH", 25.0, 60},


  // --------------------------------------------------------------
  // I-80
  // --------------------------------------------------------------

  {20, 19, "I-80", "EAST", 10.0, 60},
  {19, 30, "I-80", "EAST", 22.0, 60},
  {30, 29, "I-80", "EAST", 10.0, 55},
  {29, 31, "US-30", "EAST", 35.0, 55},

  {31, 29, "US-30", "WEST", 35.0, 55},
  {29, 30, "I-80", "WEST", 10.0, 55},
  {30, 19, "I-80", "WEST", 22.0, 60},
  {19, 20, "I-80", "WEST", 10.0, 60},


  // --------------------------------------------------------------
  // WESTERN SUBURBS
  // --------------------------------------------------------------

  {0, 3, "I-290", "WEST", 10.0, 50},
  {3, 10, "IL-38", "WEST", 16.0, 50},
  {10, 11, "IL-38", "WEST", 10.0, 50},

  {11, 10, "IL-38", "EAST", 10.0, 50},
  {10, 3, "IL-38", "EAST", 16.0, 50},
  {3, 0, "I-290", "EAST", 10.0, 50},


  // --------------------------------------------------------------
  // IL-53
  // --------------------------------------------------------------

  {5, 6, "IL-53", "NORTHWEST", 8.0, 50},
  {6, 7, "IL-53", "NORTHWEST", 7.0, 50},
  {7, 8, "IL-53", "SOUTH", 9.0, 50},

  {8, 7, "IL-53", "NORTH", 9.0, 50},
  {7, 6, "IL-53", "SOUTHEAST", 7.0, 50},
  {6, 5, "IL-53", "SOUTHEAST", 8.0, 50},


  // --------------------------------------------------------------
  // SCHAUMBURG / ELGIN
  // --------------------------------------------------------------

  {8, 9, "IL-31", "WEST", 18.0, 45},
  {9, 8, "IL-31", "EAST", 18.0, 45},


  // --------------------------------------------------------------
  // ROCKFORD / DEKALB
  // --------------------------------------------------------------

  {26, 27, "US-20 / I-39", "SOUTH", 48.0, 60},
  {27, 12, "I-88", "EAST", 35.0, 65},

  {12, 27, "I-88", "WEST", 35.0, 65},
  {27, 26, "US-20 / I-39", "NORTH", 48.0, 60},


  // --------------------------------------------------------------
  // NAPERVILLE / AURORA
  // --------------------------------------------------------------

  {12, 11, "I-88", "EAST", 12.0, 60},
  {11, 12, "I-88", "WEST", 12.0, 60},


  // --------------------------------------------------------------
  // JOLIET / PLAINFIELD
  // --------------------------------------------------------------

  {11, 14, "IL-59", "SOUTH", 17.0, 50},
  {14, 13, "IL-59", "SOUTH", 15.0, 50},

  {13, 14, "IL-59", "NORTH", 15.0, 50},
  {14, 11, "IL-59", "NORTH", 17.0, 50},


  // --------------------------------------------------------------
  // BOLINGBROOK / ROMEOVILLE
  // --------------------------------------------------------------

  {14, 15, "IL-53", "SOUTHEAST", 12.0, 50},
  {15, 16, "I-55", "SOUTH", 8.0, 55},

  {16, 15, "I-55", "NORTH", 8.0, 55},
  {15, 14, "IL-53", "NORTHWEST", 12.0, 50},


  // --------------------------------------------------------------
  // LEMONT
  // --------------------------------------------------------------

  {17, 16, "I-355", "NORTH", 8.0, 60},
  {16, 17, "I-355", "SOUTH", 8.0, 60},


  // --------------------------------------------------------------
  // OAK LAWN / ORLAND / TINLEY
  // --------------------------------------------------------------

  {18, 20, "IL-7", "SOUTHWEST", 12.0, 45},
  {20, 19, "US-6", "SOUTH", 10.0, 55},

  {19, 20, "US-6", "NORTH", 10.0, 55},
  {20, 18, "IL-7", "NORTHEAST", 12.0, 45},


  // --------------------------------------------------------------
  // KANKAKEE
  // --------------------------------------------------------------

  {13, 28, "I-57", "SOUTH", 35.0, 60},
  {28, 13, "I-57", "NORTH", 35.0, 60},


  // --------------------------------------------------------------
  // HAMMOND / GARY
  // --------------------------------------------------------------

  {0, 30, "I-90 / I-94", "EAST", 28.0, 55},
  {30, 29, "I-80 / I-94", "EAST", 10.0, 55},

  {29, 30, "I-80 / I-94", "WEST", 10.0, 55},
  {30, 0, "I-90 / I-94", "WEST", 28.0, 55},


  // --------------------------------------------------------------
  // VALPARAISO
  // --------------------------------------------------------------

  {29, 31, "US-30", "EAST", 35.0, 55},
  {31, 29, "US-30", "WEST", 35.0, 55},


  // --------------------------------------------------------------
  // MICHIGAN CITY
  // --------------------------------------------------------------

  {31, 32, "US-421", "NORTHWEST", 42.0, 50},
  {32, 31, "US-421", "SOUTHEAST", 42.0, 50},


  // --------------------------------------------------------------
  // CHICAGO / EVANSTON
  // --------------------------------------------------------------

  {0, 1, "US-41", "NORTH", 12.0, 40},
  {1, 0, "US-41", "SOUTH", 12.0, 40},


  // --------------------------------------------------------------
  // EVANSTON / SKOKIE
  // --------------------------------------------------------------

  {1, 2, "US-41", "SOUTHWEST", 8.0, 40},
  {2, 1, "US-41", "NORTHEAST", 8.0, 40},


  // --------------------------------------------------------------
  // SKOKIE / ROSEMONT
  // --------------------------------------------------------------

  {2, 4, "I-94", "NORTHWEST", 9.0, 50},
  {4, 2, "I-94", "SOUTHEAST", 9.0, 50},


  // --------------------------------------------------------------
  // WAUKEGAN / GURNEE
  // --------------------------------------------------------------

  {21, 22, "US-41", "NORTH", 8.0, 50},
  {22, 21, "US-41", "SOUTH", 8.0, 50},


  // --------------------------------------------------------------
  // GURNEE / KENOSHA
  // --------------------------------------------------------------

  {22, 23, "I-94", "NORTH", 25.0, 60},
  {23, 22, "I-94", "SOUTH", 25.0, 60},


  // --------------------------------------------------------------
  // KENOSHA / RACINE
  // --------------------------------------------------------------

  {23, 24, "I-94", "NORTH", 22.0, 60},
  {24, 23, "I-94", "SOUTH", 22.0, 60},


  // --------------------------------------------------------------
  // RACINE / MILWAUKEE
  // --------------------------------------------------------------

  {24, 25, "I-94", "NORTH", 38.0, 60},
  {25, 24, "I-94", "SOUTH", 38.0, 60}

};

const int ROAD_COUNT =
  sizeof(roads) / sizeof(roads[0]);


// ================================================================
// ROUTING
// ================================================================

#define MAX_ROUTE_STEPS 64

int routeEdge[MAX_ROUTE_STEPS];

int routeCount = 0;

float totalDistance = 0;

float totalMinutes = 0;

float distanceToNode[LOCATION_COUNT];

int previousNode[LOCATION_COUNT];

int previousEdge[LOCATION_COUNT];

bool visited[LOCATION_COUNT];

int currentRouteStep = 0;


// ================================================================
// USER INTERFACE MODES
// ================================================================

enum Mode {

  HOME,
  START_MENU,
  DEST_MENU,
  LOCATION_LIST,
  ROUTE_MENU

};

Mode mode = HOME;


// ================================================================
// MENU POSITIONS
// ================================================================

int startCursor = 0;
int destCursor = 0;
int locationCursor = 0;


// ================================================================
// HOME SCREEN
// ================================================================

void showHome() {

  mode = HOME;

  display.clearDisplay();

  display.setCursor(0,0);

  display.println("CHICAGO ROUTER");

  display.println();

  display.print("START: ");

  display.println(
    locations[startCursor].name
  );

  display.print("DEST:  ");

  display.println(
    locations[destCursor].name
  );

  display.println();

  display.println("A START B DEST");

  display.println("C ROUTE D LIST");

  display.display();

}


// ================================================================
// START MENU
// ================================================================

void showStartMenu() {

  mode = START_MENU;

  display.clearDisplay();

  display.setCursor(0,0);

  display.println("CHOOSE START");

  display.println();

  display.println(
    locations[startCursor].name
  );

  display.println(
    locations[startCursor].area
  );

  display.println();

  display.println("8 UP  2 DOWN");

  display.println("# SELECT");

  display.display();

}


// ================================================================
// DESTINATION MENU
// ================================================================

void showDestMenu() {

  mode = DEST_MENU;

  display.clearDisplay();

  display.setCursor(0,0);

  display.println("CHOOSE DEST");

  display.println();

  display.println(
    locations[destCursor].name
  );

  display.println(
    locations[destCursor].area
  );

  display.println();

  display.println("8 UP  2 DOWN");

  display.println("# SELECT");

  display.display();

}


// ================================================================
// LOCATION LIST
// ================================================================

void showLocationList() {

  mode = LOCATION_LIST;

  display.clearDisplay();

  display.setCursor(0,0);

  display.println("ALL LOCATIONS");

  display.println();

  display.println(
    locations[locationCursor].name
  );

  display.println(
    locations[locationCursor].area
  );

  display.println();

  display.println("8 UP  2 DOWN");

  display.println("# SELECT");

  display.display();

}


// ================================================================
// ROUTE CALCULATION
// ================================================================

bool calculateRoute() {

  for (
    int i = 0;
    i < LOCATION_COUNT;
    i++
  ) {

    distanceToNode[i] = 999999.0;

    previousNode[i] = -1;

    previousEdge[i] = -1;

    visited[i] = false;

  }


  distanceToNode[startCursor] = 0;


  // --------------------------------------------------------------
  // DIJKSTRA
  // --------------------------------------------------------------

  for (
    int iteration = 0;
    iteration < LOCATION_COUNT;
    iteration++
  ) {

    int current = -1;

    float best = 999999.0;


    for (
      int i = 0;
      i < LOCATION_COUNT;
      i++
    ) {

      if (
        !visited[i] &&
        distanceToNode[i] < best
      ) {

        best = distanceToNode[i];

        current = i;

      }

    }


    if (
      current == -1
    ) {

      break;

    }


    visited[current] = true;


    if (
      current == destCursor
    ) {

      break;

    }


    for (
      int e = 0;
      e < ROAD_COUNT;
      e++
    ) {

      if (
        roads[e].from != current
      ) {

        continue;

      }


      int next =
        roads[e].to;


      float travelTime =
        roads[e].miles /
        roads[e].speed;


      float newDistance =
        distanceToNode[current] +
        travelTime;


      if (
        newDistance <
        distanceToNode[next]
      ) {

        distanceToNode[next] =
          newDistance;

        previousNode[next] =
          current;

        previousEdge[next] =
          e;

      }

    }

  }


  // --------------------------------------------------------------
  // SAME LOCATION
  // --------------------------------------------------------------

  if (
    startCursor == destCursor
  ) {

    routeCount = 0;

    totalDistance = 0;

    totalMinutes = 0;

    return true;

  }


  // --------------------------------------------------------------
  // NO ROUTE
  // --------------------------------------------------------------

  if (
    previousNode[destCursor] == -1
  ) {

    display.clearDisplay();

    display.setCursor(0,0);

    display.println("NO ROUTE");

    display.println();

    display.println(
      "LOCATIONS NOT"
    );

    display.println(
      "CONNECTED"
    );

    display.println();

    display.println(
      "D = HOME"
    );

    display.display();

    delay(1500);

    showHome();

    return false;

  }


  // --------------------------------------------------------------
  // RECONSTRUCT ROUTE
  // --------------------------------------------------------------

  int reverseEdges[MAX_ROUTE_STEPS];

  int reverseCount = 0;

  int node = destCursor;


  while (
    node != startCursor &&
    reverseCount < MAX_ROUTE_STEPS
  ) {

    int edge =
      previousEdge[node];


    if (
      edge < 0
    ) {

      break;

    }


    reverseEdges[reverseCount] =
      edge;


    reverseCount++;


    node =
      previousNode[node];

  }


  routeCount = 0;

  totalDistance = 0;

  totalMinutes = 0;


  for (
    int i = reverseCount - 1;
    i >= 0;
    i--
  ) {

    int edge =
      reverseEdges[i];


    routeEdge[routeCount] =
      edge;


    totalDistance +=
      roads[edge].miles;


    totalMinutes +=
      (
        roads[edge].miles /
        roads[edge].speed
      ) * 60.0;


    routeCount++;

  }


  currentRouteStep = 0;


  return true;

}


// ================================================================
// ROUTE DISPLAY
// ================================================================

void showRouteStep() {

  mode = ROUTE_MENU;

  display.clearDisplay();

  display.setCursor(0,0);


  // --------------------------------------------------------------
  // ARRIVAL
  // --------------------------------------------------------------

  if (
    currentRouteStep >= routeCount
  ) {

    display.println("ARRIVED");

    display.println();

    display.println(
      locations[destCursor].name
    );

    display.println();

    display.print("TOTAL ");

    display.print(
      totalDistance,
      1
    );

    display.println(" MI");

    display.print("ETA ");

    display.print(
      totalMinutes,
      0
    );

    display.println(" MIN");

    display.display();

    return;

  }


  // --------------------------------------------------------------
  // NORMAL ROUTE STEP
  // --------------------------------------------------------------

  RoadEdge &r =
    roads[
      routeEdge[
        currentRouteStep
      ]
    ];


  display.print("STEP ");

  display.print(
    currentRouteStep + 1
  );

  display.print("/");

  display.println(
    routeCount
  );


  display.println();


  display.println(
    r.road
  );


  display.println(
    r.direction
  );


  display.println();


  display.print(
    locations[r.from].name
  );

  display.println();


  display.print(
    "-> "
  );

  display.println(
    locations[r.to].name
  );


  display.print(
    r.miles,
    1
  );

  display.println(
    " MI"
  );


  display.display();

}


// ================================================================
// SEND COMPLETE ROUTE THROUGH LORA
// ================================================================

void sendRoute() {

  String summary =
    "ROUTE ";

  summary +=
    locations[startCursor].name;

  summary +=
    " TO ";

  summary +=
    locations[destCursor].name;

  summary +=
    " ";

  summary +=
    String(totalDistance, 1);

  summary +=
    "MI ";

  summary +=
    String(totalMinutes, 0);

  summary +=
    "MIN";


  String command =
    "AT+SEND=0," +
    String(summary.length()) +
    "," +
    summary;


  Serial1.println(command);


  Serial.print(
    "LORA: "
  );

  Serial.println(summary);


  // --------------------------------------------------------------
  // SEND EVERY ROUTE STEP
  // --------------------------------------------------------------

  for (
    int i = 0;
    i < routeCount;
    i++
  ) {

    RoadEdge &r =
      roads[
        routeEdge[i]
      ];


    String step =
      "STEP ";

    step +=
      String(i + 1);

    step +=
      "/";

    step +=
      String(routeCount);

    step +=
      " ";

    step +=
      r.road;

    step +=
      " ";

    step +=
      r.direction;

    step +=
      " ";

    step +=
      String(r.miles, 1);

    step +=
      "MI";


    String commandStep =
      "AT+SEND=0," +
      String(step.length()) +
      "," +
      step;


    Serial1.println(
      commandStep
    );


    delay(150);

  }

}


// ================================================================
// HANDLE KEYPAD
// ================================================================

void handleKey(char key) {


  // ==============================================================
  // HOME
  // ==============================================================

  if (
    mode == HOME
  ) {

    if (
      key == 'A'
    ) {

      startCursor = 0;

      showStartMenu();

      return;

    }


    if (
      key == 'B'
    ) {

      destCursor = 0;

      showDestMenu();

      return;

    }


    if (
      key == 'C'
    ) {

      if (
        calculateRoute()
      ) {

        sendRoute();

        showRouteStep();

      }

      return;

    }


    if (
      key == 'D'
    ) {

      locationCursor = 0;

      showLocationList();

      return;

    }

  }


  // ==============================================================
  // START MENU
  // ==============================================================

  if (
    mode == START_MENU
  ) {

    if (
      key == '8'
    ) {

      startCursor--;

      if (
        startCursor < 0
      ) {

        startCursor =
          LOCATION_COUNT - 1;

      }

      showStartMenu();

      return;

    }


    if (
      key == '2'
    ) {

      startCursor++;

      if (
        startCursor >= LOCATION_COUNT
      ) {

        startCursor = 0;

      }

      showStartMenu();

      return;

    }


    if (
      key == '#'
    ) {

      showHome();

      return;

    }


    if (
      key == '*'
    ) {

      showHome();

      return;

    }


    if (
      key == 'D'
    ) {

      showHome();

      return;

    }

  }


  // ==============================================================
  // DESTINATION MENU
  // ==============================================================

  if (
    mode == DEST_MENU
  ) {

    if (
      key == '8'
    ) {

      destCursor--;

      if (
        destCursor < 0
      ) {

        destCursor =
          LOCATION_COUNT - 1;

      }

      showDestMenu();

      return;

    }


    if (
      key == '2'
    ) {

      destCursor++;

      if (
        destCursor >= LOCATION_COUNT
      ) {

        destCursor = 0;

      }

      showDestMenu();

      return;

    }


    if (
      key == '#'
    ) {

      showHome();

      return;

    }


    if (
      key == '*'
    ) {

      showHome();

      return;

    }


    if (
      key == 'D'
    ) {

      showHome();

      return;

    }

  }


  // ==============================================================
  // ALL LOCATIONS
  // ==============================================================

  if (
    mode == LOCATION_LIST
  ) {

    if (
      key == '8'
    ) {

      locationCursor--;

      if (
        locationCursor < 0
      ) {

        locationCursor =
          LOCATION_COUNT - 1;

      }

      showLocationList();

      return;

    }


    if (
      key == '2'
    ) {

      locationCursor++;

      if (
        locationCursor >= LOCATION_COUNT
      ) {

        locationCursor = 0;

      }

      showLocationList();

      return;

    }


    if (
      key == '*'
    ) {

      showHome();

      return;

    }


    if (
      key == 'D'
    ) {

      showHome();

      return;

    }

  }


  // ==============================================================
  // ROUTE
  // ==============================================================

  if (
    mode == ROUTE_MENU
  ) {

    if (
      key == '8'
    ) {

      currentRouteStep--;

      if (
        currentRouteStep < 0
      ) {

        currentRouteStep = 0;

      }

      showRouteStep();

      return;

    }


    if (
      key == '2'
    ) {

      currentRouteStep++;

      if (
        currentRouteStep > routeCount
      ) {

        currentRouteStep =
          routeCount;

      }

      showRouteStep();

      return;

    }


    if (
      key == 'D' ||
      key == '*'
    ) {

      showHome();

      return;

    }


    if (
      key == 'C'
    ) {

      if (
        calculateRoute()
      ) {

        sendRoute();

        showRouteStep();

      }

      return;

    }

  }

}


// ================================================================
// SETUP
// ================================================================

void setup() {

  Serial.begin(
    115200
  );


  while (!Serial) {

    delay(10);

  }


  // --------------------------------------------------------------
  // OLED
  // --------------------------------------------------------------

  Wire.begin(
    SDA_PIN,
    SCL_PIN
  );


  if (
    !display.begin(
      SSD1306_SWITCHCAPVCC,
      SCREEN_ADDRESS
    )
  ) {

    while (true) {

      delay(1000);

    }

  }


  display.clearDisplay();

  display.setTextSize(1);

  display.setTextColor(
    SSD1306_WHITE
  );

  display.setCursor(
    0,
    0
  );


  display.println(
    "CHICAGO ROUTER"
  );

  display.println();

  display.println(
    "LOADING..."
  );

  display.display();


  // --------------------------------------------------------------
  // LORA
  // --------------------------------------------------------------

  Serial1.begin(
    115200,
    SERIAL_8N1,
    RXD1,
    TXD1
  );


  delay(300);


  Serial1.println(
    "AT"
  );

  delay(200);


  Serial1.println(
    "AT+ADDRESS=77"
  );

  delay(200);


  Serial1.println(
    "AT+NETWORKID=13"
  );

  delay(200);


  // --------------------------------------------------------------
  // KEYPAD
  // --------------------------------------------------------------

  customKeypad.begin();


  delay(1000);


  // --------------------------------------------------------------
  // DEFAULTS
  // --------------------------------------------------------------

  startCursor = 8;

  destCursor = 0;


  showHome();

}


// ================================================================
// MAIN LOOP
// ================================================================

void loop() {

  customKeypad.tick();


  while (
    customKeypad.available()
  ) {

    keypadEvent e =
      customKeypad.read();


    char key =
      (char)e.bit.KEY;


    if (
      e.bit.EVENT ==
      KEY_JUST_PRESSED
    ) {

      handleKey(key);

    }

  }


  // --------------------------------------------------------------
  // LORA RECEIVE
  // --------------------------------------------------------------

  if (
    Serial1.available()
  ) {

    String response =
      Serial1.readString();


    Serial.print(
      "LORA RESPONSE: "
    );

    Serial.println(
      response
    );

  }


  delay(20);

}
