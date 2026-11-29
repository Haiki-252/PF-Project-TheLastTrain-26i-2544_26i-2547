#include "viewer_iface.h" // Contains declarations of display functionss
#include "level.h"        // Contains floor, room and entity information
#include "util.h"         // Contains utility functions like clampInt()
#include <iostream>       // Allows us to use cout for displaying output

// Stores the names of all 20 rooms
// NUM_FLOORS = rows and ROOMS_PER_FLOOR = columns
const char* roomNames[NUM_FLOORS][ROOMS_PER_FLOOR] = {
    { "Entrance Lobby",   "Reception",          "Waiting Area",          "Utility Room" },
    { "Lounge",           "Archive",            "Lab",                   "Meeting Room" },
    { "Stairwell Annex",  "Security Vestibule", "Animal Room",           "Control Room" },
    { "First Aid Station","Medical Room",       "Maintenance Corridor",  "Office" },
    { "Security Room",    "Train Boarding Platform", "Storage Room",     "Observation Deck" }
};
// floor number and room number
// const char* means the function returns a pointer to a constant character string
const char* getRoomName(int floor, int room) {

    // Check if the floor or room number is outside the valid range
    if (floor < 0 || floor >= NUM_FLOORS || room < 0 || room >= ROOMS_PER_FLOOR) {
        return "Unknown Room"; // Return this if the numbers are invalid
    }

    // Return the room name from the 2D array
    return roomNames[floor][room];
}

// Draws a visual bar showing energy or time
// static means this function can only be used inside this file
// int value = the amount of energy or time
static void printBar(int value) {

    // Keep the value between 0 and 100, then divide by 10
    // This tells us how many '#' symbols should be displayed
    int filled = clampInt(value, 0, 100) / 10;

    std::cout << "[";

    // Loop runs 10 times because the bar contains 10 positions
    for (int i = 0; i < 10; i++) {

        if (i < filled) {
            std::cout << "#"; // Display a filled position
        } else {
            std::cout << "-"; // Display an empty position
        }
    }

    std::cout << "]"; // Close the bar
}

//  Displays the player's complete status dashboard
// int parameters store the player's current information
// const inventory means this function cannot change the inventory
// int emergencyTripsLeft stores the remaining emergency lift trips
void renderDashboard(int playerFloor, int playerRoom, int energy, int time, int score,
                     const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                     int emergencyTripsLeft) {

    std::cout << "\n------------------------------------------\n";

    // Display the player's current location and room name
    // +1 is used because array indexes start from 0, but the game shows numbers from 1
    std::cout << " Location : F" << playerFloor + 1 << "-R" << playerRoom + 1
              << " (" << getRoomName(playerFloor, playerRoom) << ")\n";

    // Display the energy bar and its numerical value
    std::cout << " Energy   : ";
    printBar(energy);
    std::cout << " " << energy << "/100\n";

    // Display the time bar and its numerical value
    std::cout << " Time     : ";
    printBar(time);
    std::cout << " " << time << "/100\n";

    // Display the players current score
    std::cout << " Score    : " << score << "/520\n";

    // Display the items currently stored in the player's bag
    std::cout << " Bag      : ";

    if (inventoryCount == 0) {
        std::cout << "empty"; // Display empty if there are no items
    }

    // Loop through the inventory and display every collected item
    for (int i = 0; i < inventoryCount; i++) {

        std::cout << getEntityName(inventory[i]);

        // Add a comma between items, but not after the last item
        if (i < inventoryCount - 1) {
            std::cout << ", ";
        }
    }

    std::cout << "\n";

    // Display remaining emergency lift trips if the player has any
    if (emergencyTripsLeft > 0) {
        std::cout << " Emergency Lift 2 trips left: " << emergencyTripsLeft << "\n";
    }

    std::cout << "------------------------------------------\n";
}

// Displays the objects that the player can see in the current room
// floor and room identify the players current location
// const roomEntities means the function cannot modify the room's objects
// entityCount tells how many objects are present in the room
void renderRoomDetails(int floor, int room,
                       const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                       int entityCount) {
    std::cout << " You can see: ";

    int shown = 0;
    for (int i = 0; i < entityCount; i++) {
        char symbol = roomEntities[floor][room][i];
        if (symbol == ENT_CLUE_4 || symbol == ENT_CLUE_2 || symbol == ENT_CLUE_7) {
            continue;   // hidden clue, skip it
        }
        if (shown > 0) {
            std::cout << ", ";
        }
        std::cout << getEntityName(symbol) << " (" << symbol << ")";
        shown++;
    }

    if (shown == 0) {
        std::cout << "nothing special";
    }
    std::cout << "\n";
}

// Draws the building with Floor 5 at the top. P shows where the player is
void renderAsciiBuilding(int playerFloor, int playerRoom) {
    std::cout << "\n          BUILDING MAP (P = you)\n";
    std::cout << "      +------+------+------+------+\n";

    for (int f = NUM_FLOORS - 1; f >= 0; f--) {
        std::cout << "  F" << f + 1 << "  |";
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
            if (f == playerFloor && r == playerRoom) {
                std::cout << "  P   |";
            } else {
                std::cout << "  R" << r + 1 << "  |";
            }
        }
        std::cout << "\n      +------+------+------+------+\n";
    }

    std::cout << "  Stairs: F1-R1/F2-R1/F3-R1 and F4-R1/F5-R1\n";
    std::cout << "  Lift 1: F1 and F2 (R2, R3)   Lift 2: F2, F4, F5 (R4)\n";
}

// Shows every goal with [x] if done or [ ] if not done yet
void renderObjectivesChecklist(const bool objectives[NUM_OBJECTIVES]) {
    const char* goalNames[NUM_OBJECTIVES] = {
        "Master Key collected",
        "Clue digit 4 found",
        "Clue digit 2 found",
        "Clue digit 7 found",
        "Cabinet unlocked",
        "Train Key acquired",
        "Fuse collected",
        "Fuse installed",
        "Lift Pass collected",
        "Lift 2 working",
        "Passenger rescued",
        "Cat Carrier collected",
        "Cat secured",
        "Train prepared",
        "Mission won",
        "Mission failed"
    };

    std::cout << "\n GOALS\n";
    for (int i = 0; i < NUM_OBJECTIVES; i++) {
        if (i == OBJ_MISSION_FAILED) {
            continue;   // not a goal, so not shown in the list
        }
        if (objectives[i]) {
            std::cout << "  [x] ";
        } else {
            std::cout << "  [ ] ";
        }
        std::cout << goalNames[i] << "\n";
    }
}