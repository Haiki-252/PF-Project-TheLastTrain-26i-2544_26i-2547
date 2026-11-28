#include "level.h"
#include "util.h"
#include <fstream>
#include <cstring> // Lets us use C-string functions like strlen and strncmp

// Modular implementation using primitive arrays for map parsing and verification
using namespace std;
// Reads the building layout and items from building.txt into our 2D and 3D arrays
bool loadBuildingMap(const char* filename,
                     char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                     char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                     int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    ifstream file(filename); // Try to open the map file (e.g., data/building.txt)
    if (!file.is_open())
    {
        return false; // Failed to open the file
    }
    for (int f = 0; f < NUM_FLOORS; f++)   // Loop through all 5 floors (index 0 to 4)
    {
        for (int c = 0; c < ROOMS_PER_FLOOR - 1; c++) // Loop through the 3 gaps between the 4 rooms on each floor (3 horizontal connections)
            {
                horizontalConn[f][c] = CONN_NONE; // Clear each connection to empty space (' ') first
            }
        for (int r =0; r < ROOMS_PER_FLOOR; r++)  // Loop through all 4 rooms on floor f (index 0 to 3)
        {
            entityCounts[f][r]=0; // Set the number of items in this room to 0
            for (int e = 0; e < MAX_ENTITIES_PER_ROOM; e++)// Loop through every item slot inside this room
            {
                roomEntities[f][r][e] = ENT_NONE; // Clear every item slot to empty (' ')
            }
        }
    }
    int roomsFound = 0; // Counter to make sure we find all 20 rooms in the file
    char line[256]; // Buffer array to hold one line of text from the file at a time
    while (file.getline(line,256)) // Read the file line by line until the end
    {  
        // So that when the building.txt file is getting read it only reads till the building map.
        // And if it comes to line  19 (D) or line 29 (Objects) it would break and stop so it doesnt count that as the extra rooms or floors.
        if (strncmp(line, "D = ", 4) == 0 || strncmp(line, "OBJECTS:", 8) == 0)
        {
            break; // Exit the reading loop so legend lines are not mistaken for rooms
        }
        //strncmp : string n-compare from <cstring> It compares the 1st n characters of 2 c-strings(char arrays).
        // we used 8 size in strncmp because the word "OBJECTS:" has 8 characters in it.
        //strncmp(const char* str1, const char* str2, size_t n)
        // str1: 1st string to check, str2: 2nd string to compare against, n: how many number of characters from the start to compare.
        // it gives us 0 when str1 an str2 are identical and non-zero when they are different.
        // 2. Scan the line for room labels (pattern: F1-R1 ... F5-R4)
        int len = static_cast<int>(strlen(line)); 
        //strnlen tells us how many characters are in line before '\0'. If line holds "HELLO\0", strlen(line) returns 5.
        // static_cast converts a value from one data type to another.
        // as strlen() return unsigned int type (called size_t) so we use static cast to changeits data type to int to avoid any warnings when we r gonna compare it later on with other integers.
        int labelCol[ROOMS_PER_FLOOR]; // Stores the column index where each of the 4 room labels (F?-R?) starts
        // 1D int array of size 4
        int labelsOnLine = 0; // Counts how many room labels we found on this single line
        //per-line counter that tracks how many room labels (F?-R?) we have spotted so far on the single line currently stored in line.
        // It is reset to 0 at the start of each new line, and incremented each time we find a valid room label. When it reaches 4, we know we have found all 4 room labels on this line.
        //Filters out non-floor lines: Right after scanning the line, we check if (labelsOnLine != ROOMS_PER_FLOOR) { continue; }
        int floorIdx = -1; // Stores which floor (0 to 4) this line belongs to
        for (int i = 0; i <= len - 5; i++)
        // i <= len - 5 stops safely 5 characters before the end of line so line[i + 4] never reads past '\0'.
        {
            if (line[i] == 'F' &&
                line[i + 1] >= '1' && line[i + 1] <= '5' &&
                line[i + 2] == '-' &&
                line[i + 3] == 'R' &&
                line[i + 4] >= '1' && line[i + 4] <= '4')
                // F1-R1, F1-R2, F1-R3, F1-R4, F2-R1, ..., F5-R4
            {
                if (labelsOnLine < ROOMS_PER_FLOOR) // Make sure we don't store more than 4 labels per line
                {
                    labelCol[labelsOnLine] = i; // Save the starting column position of this room label
                    floorIdx = line[i + 1] - '1'; // Convert floor character '1'..'5' into 0-based index 0..4
                    labelsOnLine++; // Add 1 to the count of labels found on this line
                    roomsFound++;  // Add 1 to the total rooms found across the whole building
                }
            }
        }
        // If this line did not contain all 4 room labels (e.g. title or border line), skip it
        if (labelsOnLine != ROOMS_PER_FLOOR)
        {
            continue; // Skip it and move to the next line in the file
        }
        // Read the 3 horizontal connections sitting between the 4 room labels on this line
        for (int connIdx = 0; connIdx < ROOMS_PER_FLOOR - 1; connIdx++) // Loop over the 3 gaps (0, 1, 2)
        {
            for (int k = labelCol[connIdx] + 5; k < labelCol[connIdx + 1]; k++) // Scan characters between end of one label and start of next
            {
                if (line[k] == 'L' && line[k + 1] == '1') // Check if the text is "L1" (Lift 1)
                {
                    k++; // Skip past the '1' as well
                    continue; // Do not treat "L1" as a locked door 'L'; leave horizontalConn as space (' ')
                }
                if (line[k] == CONN_DOOR || line[k] == CONN_WINDOW || // Check if character is Door ('D') or Window ('W')
                line[k] == CONN_LOCKED_DOOR || line[k] == CONN_SOLID_WALL) // Or Locked Door ('L') or Solid Wall ('#')
                {
                    horizontalConn[floorIdx][connIdx] = line[k]; // Save this wall/door symbol for this floor and gap
                    break; // Stop scanning this gap once the symbol is saved
                }
            }
        }
        // and then read the very next line for this floor's items!
        char itemLine[256];
        if (!file.getline(itemLine, 256))  // Read that next line from the file
        {
            return false; // If the file ended unexpectedly without an item row, return false
        }

        int itemLen = static_cast<int>(strlen(itemLine)); // Get the length of the item line
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) // Loop through each of the 4 rooms on this floor
        {
            int startCol = (r == 0) ? 0 : labelCol[r];  // Room 0 starts at column 0; others start at their label column
            int endCol = (r < ROOMS_PER_FLOOR - 1) ? labelCol[r + 1] : itemLen; // End right before the next room's label (or end of line)
            for (int col = startCol; col < endCol && col < itemLen; col++) // Scan all columns belonging to room r
            {
                char ch = itemLine[col]; // Get the character at this column
                if (ch == ' ' || ch == '|' || ch == '\r' || ch == '\n') // Ignore spaces, box walls '|', and line breaks
                {
                    continue; // Move to the next character
                }

                if (entityCounts[floorIdx][r] < MAX_ENTITIES_PER_ROOM)  // Make sure the room isn't already at max item capacity
                {
                    roomEntities[floorIdx][r][entityCounts[floorIdx][r]] = ch;  // Save the item symbol into this room's list
                    entityCounts[floorIdx][r]++;  // Increase this room's item count by 1
                }
            }
        }
    }
    file.close();  // Close building.txt now that we are done reading it
    return (roomsFound == NUM_FLOORS * ROOMS_PER_FLOOR);  // Return true only if all 20 rooms (5 floors x 4 rooms) were found
}
// Reads starting stats, inventory, and objective flags from initial-state.txt
bool loadInitialState(const char* filename,
                      int& playerFloor, int& playerRoom,
                      int& energy, int& time, int& score,
                      char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                      bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft)
{
    ifstream file(filename);
    if (!file.is_open())
    {
        return false;
    }
    // Initialize defaults safely
    playerFloor = -1; // -1 means the player will choose their starting floor later
    playerRoom = -1;  // -1 means the player will choose their starting room later
    energy = 100;
    time = 50;
    score = 0;
    inventoryCount = 0;  // Start with an empty bag (0 items)
    emergencyTripsLeft = 3; // Default emergency Lift 2 trips
    for (int i = 0; i < MAX_INVENTORY_CAPACITY; i++)  // Loop through all 10 bag slots
    {
        inventory[i] = ENT_NONE;  // Mark every bag slot as empty
    }
    for (int i = 0; i < NUM_OBJECTIVES; i++)  // Loop through all 16 mission objectives
    {
        objectives[i] = false;  // Mark every objective as not completed yet
    } 
    char line[256];  // Buffer to hold one line at a time from initial-state.txt
    while (file.getline(line, 256))  // Read the file line by line
    {
        int len = static_cast<int>(strlen(line)); // Get current line length
        //static_cast converts data type
        while (len > 0 && (line[len - 1] == '\r' || line[len - 1] == '\n' || line[len - 1] == ' ')) // Trim trailing spaces/newlines
        {
            line[len - 1] = '\0'; // Replace trailing whitespace with null terminator
            len--;  // Reduce stored line length by 1
        }
        if (len == 0)  // If the line is completely empty after trimming
        {
            continue;  // Skip blank lines
        }
        if (strncmp(line, "START_ROOM:", 11) == 0)  // Check if line starts with "START_ROOM:"
        {
            const char* val = line + 11; //val is a pointer  // Point right after "START_ROOM:"
            //Moves the pointer val 11 characters forward (right past the :)
            while (*val == ' ')
            { val++;}
            //skips any space after the colon soo val points to the first non-space character after "START_ROOM:"
            if (strncmp(val, "PLAYER_SELECTS", 14) == 0)  // Check if value is "PLAYER_SELECTS"
            { 
                playerFloor = -1;
                playerRoom = -1;  
            }
            //-1 values signal to main_core.cpp that the game should prompt the user to pick a starting floor/room and validate it with validateStartingRoom()
            else if (val[0] == 'F' && val[1] >= '1' && val[1] <= '5' &&  // Otherwise check if a fixed room like "F1-R1" is given
                     val[2] == '-' && val[3] == 'R' && val[4] >= '1' && val[4] <= '4')
            {
                playerFloor = val[1] - '1';  // Convert floor '1'..'5' to 0..4
                playerRoom = val[4] - '1';  // Convert room '1'..'4' to 0..3
            }
        }
        else if (strncmp(line, "INITIAL_ENERGY:", 15) == 0)  // Check if line sets starting energy
        {
            const char* p = line + 15;  // Point right after "INITIAL_ENERGY:"
            while (*p == ' ')
            { p++; }   // Skip spaces
            int val = 0;   // Variable to build the integer number digit by digit
            while (*p >= '0' && *p <= '9')  // While pointing at a digit '0'..'9'
            {
                val = val * 10 + (*p - '0');  // Shift previous digits left and add new digit
                p++;  // Move to next character
            }
            energy = val;  // Store parsed number into energy
        }
        else if (strncmp(line, "INITIAL_TIME:", 13) == 0)  // Check if line sets starting time
        {
            const char* p = line + 13;  // Point right after "INITIAL_TIME:"
            while (*p == ' ')
            { p++; }
            int val = 0;
            while (*p >= '0' && *p <= '9')  // Convert text digits into an integer
            {
                val = val * 10 + (*p - '0');
                p++;
            }
            time = val;  // Store parsed number into time
        }
        else if (strncmp(line, "INITIAL_SCORE:", 14) == 0) // Check if line sets starting score
        {
            const char* p = line + 14;  // Point right after "INITIAL_SCORE:"
            while (*p == ' ')
            { p++; }  //skip space
            int sign = 1;  // Track whether the score is positive or negative
            if (*p == '-')  // Check for a minus sign
            { 
                sign = -1;  // Remember that the number is negative
                p++;  // Move past the '-' sign
            }
            int val = 0;
            while (*p >= '0' && *p <= '9')  // Convert text digits into an integer
            {
                val = val * 10 + (*p - '0');
                p++;
            }
            score = val * sign; // Apply sign and store in score
        }
        else if (strncmp(line, "EMERGENCY_TRIPS:", 16) == 0)   // Check if line sets emergency Lift 2 trips
        {
            const char* p = line + 16;  // Point right after "EMERGENCY_TRIPS:"
            while (*p == ' ') 
            { p++; }  //skip space
            int val = 0;
            while (*p >= '0' && *p <= '9')
            {
                val = val * 10 + (*p - '0');
                p++;
            }
            emergencyTripsLeft = val;  // Store parsed number into emergencyTripsLeft
        }
        else if (strncmp(line, "INITIAL_INVENTORY:", 18) == 0)  // Check if line lists starting items in the bag
        {
            const char* val = line + 18;
            while (*val == ' ')
            { val++; }

            if (strncmp(val, "NONE", 4) != 0)  // If it does NOT say "NONE"
            {
                for (int i = 0; val[i] != '\0'; i++)  // Loop through each character in the item list
                {
                    if (val[i] != ' ' && val[i] != ',' && inventoryCount < MAX_INVENTORY_CAPACITY)  // Ignore spaces/commas and check bag limit
                    {
                        inventory[inventoryCount++] = val[i]; // Put item symbol into bag and increment count
                    }
                }
            }
        }
        else if (strncmp(line, "PASSENGER_RESCUED:", 18) == 0)  // Check passenger rescue flag
        {
            const char* val = line + 18;
            while (*val == ' ') 
            { val++;}
            objectives[OBJ_PASSENGER_RESCUED] = (strncmp(val, "YES", 3) == 0);  // Set true if "YES", false if "NO"
        }
        else if (strncmp(line, "CAT_RESCUED:", 12) == 0)  // Check cat rescue flag
        {
            const char* val = line + 12;
            while (*val == ' ') 
            { val++; }
            objectives[OBJ_CAT_SECURED] = (strncmp(val, "YES", 3) == 0);
        }
        else if (strncmp(line, "CABINET_UNLOCKED:", 17) == 0)
        {
            const char* val = line + 17;
            while (*val == ' ') 
            { val++; }
            objectives[OBJ_CABINET_UNLOCKED] = (strncmp(val, "YES", 3) == 0);
        }
        else if (strncmp(line, "TRAIN_KEY_COLLECTED:", 20) == 0)
        {
            const char* val = line + 20;
            while (*val == ' ')
            { val++; }
            objectives[OBJ_TRAIN_KEY] = (strncmp(val, "YES", 3) == 0);
        }
        else if (strncmp(line, "FUSE_INSTALLED:", 15) == 0)
        {
            const char* val = line + 15;
            while (*val == ' ') 
            { val++; }
            objectives[OBJ_FUSE_INSTALLED] = (strncmp(val, "YES", 3) == 0);
        }
        else if (strncmp(line, "LIFT_PASS_COLLECTED:", 20) == 0)
        {
            const char* val = line + 20;
            while (*val == ' ') 
            { val++; }
            objectives[OBJ_LIFT_PASS] = (strncmp(val, "YES", 3) == 0);
        }
        else if (strncmp(line, "TRAIN_PREPARED:", 15) == 0)
        {
            const char* val = line + 15;
            while (*val == ' ') 
            { val++; }
            objectives[OBJ_TRAIN_PREPARED] = (strncmp(val, "YES", 3) == 0);
        }
        else if (strncmp(line, "CLUES_COLLECTED:", 16) == 0)  // Check which clue digits are already collected
        {
            const char* val = line + 16;
            while (*val == ' ') 
            { val++; }
            if (strncmp(val, "NONE", 4) != 0)  // If clues are listed
            {
                for (int i = 0; val[i] != '\0'; i++) // Scan each character in the value
                {
                    if (val[i] == ENT_CLUE_4) objectives[OBJ_CLUE_4] = true;  // Mark clue '4' found
                    if (val[i] == ENT_CLUE_2) objectives[OBJ_CLUE_2] = true;  // Mark clue '2' found
                    if (val[i] == ENT_CLUE_7) objectives[OBJ_CLUE_7] = true;  // Mark clue '7' found
                }
            }
        }
    }

    file.close();  // Close initial-state.txt
    return true;  // Return true because the starting state loaded cleanly
}
// Uses Breadth-First Search (BFS) to check if the player can reach the Master Key (F1-R2) without getting trapped
bool validateStartingRoom(int startFloor, int startRoom,
                          const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1])
{
    // Bounds check (0-indexed: floors 0..4, rooms 0..3)
    if (startFloor < 0 || startFloor >= NUM_FLOORS ||
        startRoom < 0 || startRoom >= ROOMS_PER_FLOOR)
    {
        return false;
    }
    bool visited[NUM_FLOORS][ROOMS_PER_FLOOR];  // Tracks which rooms our search has already reached
    for (int f = 0; f < NUM_FLOORS; f++)  // Loop through all 5 floors
    {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++)  // Loop through all 4 rooms
        {
            visited[f][r] = false;   // Start with every room marked unvisited
        }
    }
    int queueFloor[NUM_FLOORS * ROOMS_PER_FLOOR];  // Queue array storing floor numbers of rooms to explore
    int queueRoom[NUM_FLOORS * ROOMS_PER_FLOOR];   // Queue array storing room numbers of rooms to explore
    int head = 0;  // Index of the next room to take out of the queue
    int tail = 0;  // Index where the next newly discovered room will be added

    visited[startFloor][startRoom] = true;  // Mark the chosen starting room as visited
    queueFloor[tail] = startFloor;  // Add starting floor to the queue
    queueRoom[tail] = startRoom;   // Add starting room to the queue
    tail++;
    bool hasEmergencyCard = false;  // Tracks whether our search has reached F4-R2 to pick up the Emergency Card
    // Run BFS (spread through all passable paths)
    while (head < tail)  // Keep searching while there are still unvisited reachable rooms in the queue
    {
        int currF = queueFloor[head];  // Take the next room's floor from the front of the queue
        int currR = queueRoom[head];   // Take the next room's number from the front of the queue  
        head++;  // Move head forward to remove this room from the queue

        if (currF == 0 && currR == 1)  // Check if we reached F1-R2 (floor 0, room 1), where the Master Key is
        { 
            return true;  // Valid start room! The player is not trapped
        }
        if (currF == 3 && currR == 1 && !hasEmergencyCard)  // If we reach F4-R2 (floor 3, room 1), we can pick up the Emergency Card
        {
            hasEmergencyCard = true;  // Unlock Lift 2 for the rest of this search
            // If we already visited any Lift 2 room (F2-R4, F4-R4, F5-R4) earlier, add the other Lift 2 stops now
            int lift2Floors[3] = {1, 3, 4};  // Floors served by Lift 2: F2 (1), F4 (3), F5 (4)
            for (int i = 0; i < 3; i++)  // Check each of the 3 Lift 2 floors
            {
                if (visited[lift2Floors[i]][3])  // If we already reached Room 4 on that floor
                {
                    for (int j = 0; j < 3; j++)  // Loop through all 3 Lift 2 floors
                    {
                        int nf = lift2Floors[j];
                        if (!visited[nf][3])  // If that Lift 2 stop hasn't been visited yet
                        {
                            visited[nf][3] = true;  // Mark it visited
                            queueFloor[tail] = nf;   // Add floor to queue
                            queueRoom[tail] = 3;   // Add room 3 (R4) to queue
                            tail++;
                        }
                    }
                }
            }
        }
        //Check left neighbor room (currR - 1) on the same floor
        if (currR > 0 && !visited[currF][currR - 1])
        {
            char conn = horizontalConn[currF][currR - 1];  // Get connection between currR-1 and currR
            if (conn == CONN_DOOR || conn == CONN_WINDOW)  // Passable without a key only if Door ('D') or Window ('W')
            {
                visited[currF][currR - 1] = true;  // Mark left room visited
                queueFloor[tail] = currF;   // Add to queue
                queueRoom[tail] = currR - 1;
                tail++;
            }
        }
        //Check right neighbor room (currR + 1) on the same floor
        if (currR < ROOMS_PER_FLOOR - 1 && !visited[currF][currR + 1])
        {
            char conn = horizontalConn[currF][currR];   // Get connection between currR and currR+1
            if (conn == CONN_DOOR || conn == CONN_WINDOW)  // Passable without a key only if Door ('D') or Window ('W')
            {
                visited[currF][currR + 1] = true;  // Mark right room visited
                queueFloor[tail] = currF;  // Add to queue
                queueRoom[tail] = currR + 1;
                tail++;
            }
        }
        //Check Stairs in Room 0 (R1): connects F1<->F2, F2<->F3, and F4<->F5
        if (currR == 0)
        {
            int stairTargets[2] = {-1, -1};  // Up to 2 floors reachable by stairs from here
            if (currF == 0) { stairTargets[0] = 1; }  // F1 stairs go to F2
            else if (currF == 1) { stairTargets[0] = 0; stairTargets[1] = 2; }  // F2 stairs go to F1 and F3
            else if (currF == 2) { stairTargets[0] = 1; }  // F3 stairs go to F2
            else if (currF == 3) { stairTargets[0] = 4; }  // F4 stairs go to F5
            else if (currF == 4) { stairTargets[0] = 3; }  // F5 stairs go to F4
            for (int i = 0; i < 2; i++)  // Check both possible stair destinations
            {
                int nf = stairTargets[i];
                if (nf != -1 && !visited[nf][0])  // If destination exists and is unvisited
                {
                    visited[nf][0] = true;  // Mark it visited
                    queueFloor[tail] = nf;  //Add to queue
                    queueRoom[tail] = 0;
                    tail++;
                }
            }
        }
        //Check Lift 1: connects F1-R2/R3 (floor 0, rooms 1..2) with F2-R2/R3 (floor 1, rooms 1..2)
        if ((currF == 0 || currF == 1) && (currR == 1 || currR == 2))
        {
            for (int nf = 0; nf <= 1; nf++)  // Check both Floor 1 (0) and Floor 2 (1)
            {
                for (int nr = 1; nr <= 2; nr++)  // Check both R2 (1) and R3 (2)
                {
                    if (!visited[nf][nr])  // If not visited yet
                    {
                        visited[nf][nr] = true;  // Mark visited
                        queueFloor[tail] = nf;   // Add to queue
                        queueRoom[tail] = nr;
                        tail++;
                    }
                }
            }
        }
        //Check Lift 2: connects F2-R4 (1), F4-R4 (3), and F5-R4 (4) once Emergency Card is found
        if (hasEmergencyCard && currR == 3 &&
            (currF == 1 || currF == 3 || currF == 4))
        {
            int lift2Floors[3] = {1, 3, 4};  // All 3 Lift 2 floors
            for (int i = 0; i < 3; i++)
            {
                int nf = lift2Floors[i];
                if (!visited[nf][3])   // If unvisited
                {
                    visited[nf][3] = true;  // Mark visited
                    queueFloor[tail] = nf;  // Add to queue
                    queueRoom[tail] = 3;
                    tail++;
                }
            }
        }
    }
    return false;      // Never reached F1-R2 -> player is trapped
}
// Converts a 1-character entity symbol from the map into its full English name
const char* getEntityName(char entitySymbol)
{
    // Return the name of the entity based on its symbol
    switch (entitySymbol)
    {
        case ENT_MASTER_KEY:
            return "Master Key";           // '<'
        case ENT_ENERGY_PACK:
            return "Energy Pack";          // ')'
        case ENT_EMERGENCY_TOOLKIT:
            return "Emergency Toolkit";     // '\'
        case ENT_CLUE_4: 
            return "Clue Digit 4";         // '4'
        case ENT_FUSE:
            return "Fuse";                  // '*'
        case ENT_CAT:
            return "Stranded Cat";            // '~'
        case ENT_CONTROL_PANEL:
            return "Control Panel Terminal";    // '!'
        case ENT_LIFT_PASS:
            return "Lift Pass";                // '+'
        case ENT_PASSENGER:
            return "Stranded Passenger";        // ';'
        case ENT_MEDICAL_KIT:
            return "Medical Kit";              // '%'
        case ENT_EMERGENCY_CARD:
            return "Emergency Access Card";      // '$'
        case ENT_CLUE_2 :
            return "Clue Digit 2";              // '2'
        case ENT_CLUE_7:
            return "Clue Digit 7";              // '7'
        case ENT_CABINET_TRAIN_KEY:
            return "Cabinet / Train Key";        // '^'
        case ENT_CAT_CARRIER:
            return "Cat Carrier";                // '@'
        case ENT_OBSERVATION_TOKEN:
            return "Observation Token";          // '&'
        default:
            return "Unknown";
    }
}
