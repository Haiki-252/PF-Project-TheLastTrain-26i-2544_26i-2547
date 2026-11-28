#include "logger.h"
#include "util.h"
#include <fstream>  // Provides ofstream (writing to files) and ifstream (reading from files)

// File persistence for savegame.txt and game_summary.txt using primitive variables
using namespace std;

// Saves the entire current game state (position, stats, bag, goals, and room items) to a text file
bool saveGameStateToFile(const char* filename,
                         int playerFloor, int playerRoom,
                         int energy, int time, int score,
                         const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                         const bool objectives[NUM_OBJECTIVES], int emergencyTripsLeft,
                         const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                         const int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    ofstream out(filename); // Open the target file for writing (creates it if it does not exist)
    if (!out.is_open())     // Check whether the file failed to open (e.g., missing folder)
    {
        return false;       // Report failure if the file could not be opened
    }
    //Write the player's current floor and room indices separated by a space
    out << playerFloor << " " << playerRoom <<endl;
    //Write energy, remaining time, score, and remaining emergency Lift 2 trips
    out << energy << " " << time << " " << score << " " << emergencyTripsLeft <<endl;
    //Write how many items are in the player's bag, followed by each item's symbol
    out << inventoryCount;
    for (int i = 0; i < inventoryCount; i++) // Loop through every active slot in the inventory array
    {
        out << " " << inventory[i];          // Write each item symbol separated by a space
    }
    out<<endl;   
    //Write all objective statuses as 1 (true/completed) or 0 (false/incomplete)
    for (int i = 0; i < NUM_OBJECTIVES; i++)
    {
        // Convert boolean to 1 or 0, and add a space between values (but not after the last one)
        out << (objectives[i] ? 1 : 0) << (i + 1 < NUM_OBJECTIVES ? " " : "");
    }
    out <<endl; // Move to the next line after writing all objectives
    // Remaining lines: Save the contents of all 20 rooms (5 floors x 4 rooms)
    for (int f = 0; f < NUM_FLOORS; f++)              // Loop through each floor (0 to 4)
    {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++)     // Loop through each room on that floor (0 to 3)
        {
            int count = entityCounts[f][r];           // Get how many entities are currently in this room
            out << count;                             // Write the room's entity count first
            for (int k = 0; k < count; k++)           // Loop through each entity symbol in this room
            {
                out << " " << roomEntities[f][r][k];  // Write each entity symbol separated by a space
            }
            out <<endl;                              // End this room's record on a new line
        }
    }
    return true; // File automatically closes when 'out' goes out of scope; report success
}

// Loads a previously saved game state from a text file back into the game variables and arrays
bool loadGameStateFromFile(const char* filename,
                           int& playerFloor, int& playerRoom,
                           int& energy, int& time, int& score,
                           char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                           bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
                           char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                           int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    ifstream in(filename); // Open the saved game file for reading
    if (!in.is_open())     // Check whether the file exists and opened properly
    {
        return false;      // Report failure if the save file cannot be opened
    }
    // Read the 6 core player state integers; fail safely if the file is empty or corrupted
    if (!(in >> playerFloor >> playerRoom >> energy >> time >> score >> emergencyTripsLeft))
    {
        return false;
    }
    // Read inventory count and verify it is within valid bounds [0, MAX_INVENTORY_CAPACITY]
    if (!(in >> inventoryCount) || inventoryCount < 0 || inventoryCount > MAX_INVENTORY_CAPACITY)
    {
        return false; // Reject corrupted inventory counts to prevent out-of-bounds array access
    }
    for (int i = 0; i < inventoryCount; i++) // Read each saved item symbol back into the bag
    {
        in >> inventory[i];
    }
    // Read each objective flag (0 or 1) and convert it back into a boolean (true or false)
    for (int i = 0; i < NUM_OBJECTIVES; i++)
    {
        int flag = 0;
        if (!(in >> flag)) // Ensure there are enough numbers in the file for all objectives
        {
            return false;
        }
        objectives[i] = (flag != 0); // Any non-zero integer becomes true; 0 becomes false
    }
    //if the file line is 1 0 1 0 0, after the loop finishes, objectives becomes { true, false, true, false, false }.

    // Read back the entities for all 20 rooms (5 floors x 4 rooms)
    for (int f = 0; f < NUM_FLOORS; f++)
    {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++)
    //You walk through the building one room at a time—starting at Floor 0, Room 0, then Room 1, Room 2, Room 3, then Floor 1, and so on—until you have visited all 20 rooms.
        {
            int count = 0;
            // Read entity count for room (f, r) and validate it fits inside MAX_ENTITIES_PER_ROOM
            if (!(in >> count) || count < 0 || count > MAX_ENTITIES_PER_ROOM)
            //in >> count reads a number written inside the save file and puts it in count. so now the count does not store 0 but the number (e.g 2) read from the file.
            //!(in >> count) means if in has a number in it like 3 it continues but
            //but if there is smthing else than a numebr or empty it gives !(false) which bcms true and then it gives false to stop
            {
                return false;
            }
            entityCounts[f][r] = count; 
            //writes that number (2) on the door of room (f, r) so the game remembers how many things are inside.
            for (int k = 0; k < count; k++) // Read each entity symbol into the room array
            {
                in >> roomEntities[f][r][k];
                //e.g we have 2 K C: count = 2, so k=0,1. roomEntities[f][r][0] = K, roomEntities[f][r][1] = C
            }
            for (int k = count; k < MAX_ENTITIES_PER_ROOM; k++) 
            {
                roomEntities[f][r][k] = ENT_NONE;
            }
            // Fill remaining unused slots with ENT_NONE 
        }
    }
    return true; // All data loaded and validated successfully
}

// Writes the final human-readable mission summary report when the game ends
void writeGameSummaryReport(const char* filename,
                            int score, int remainingEnergy, int remainingTime,
                            const bool objectives[NUM_OBJECTIVES], bool victory)
{
    ofstream out(filename); // Open the summary report file (e.g., out/game_summary.txt)
    if (!out.is_open())     // If the file cannot be opened, exit quietly without crashing
    {
        return;
    }
    // Write the formatted report header and final statistics
    out << "===========================================\n";
    out << "      THE LAST TRAIN - MISSION REPORT      \n";
    out << "===========================================\n";
    out << "Outcome          : " << (victory ? "VICTORY" : "DEFEAT") <<endl; // Print VICTORY or DEFEAT
    out << "Final Score      : " << score << " / 520"<<endl;                     // Print final score out of 520
    out << "Remaining Energy : " << remainingEnergy <<endl;                  // Print leftover energy
    out << "Remaining Time   : " << remainingTime <<endl;      // Print leftover time
    out << endl;            
    out << "Objectives Status:"<<endl;
    // Loop through all objectives and print [X] if completed or [ ] if incomplete
    for (int i = 0; i < NUM_OBJECTIVES; i++)
    {
        out << "  [" << (objectives[i] ? "X" : " ") << "] Objective " << (i + 1) << endl;
    }
    //output wld be:
    //  [X] Objective 1
    //  [ ] Objective 2
}
// Writes the step-by-step history of energy and time from the dynamic arrays into a CSV log
void writeResourceLog(const char* filename,
                      const int* energyLog, const int* timeLog, int count)
{
    ofstream out(filename); // Open the resource log file (e.g., out/resource_log.txt)
    if (!out.is_open())     // Exit safely if the file could not be opened
    {
        return;
    }
    out << "Step,Energy,Time"<<endl;       // Write the CSV(comma-separated values) column header row
    for (int i = 0; i < count; i++)    // Loop through every recorded action step (0 up to count - 1)
    {
        // Write the step number, energy at that step, and time at that step separated by commas
        out << i << "," << energyLog[i] << "," << timeLog[i] << "\n";
    }
    //one row per turn with the step number, energy at that step, and time at that step.
    //OUTPUT:
    //  Step,Energy,Time
    //   0,100,300
    //   1,95,290
    //   2,88,275
}