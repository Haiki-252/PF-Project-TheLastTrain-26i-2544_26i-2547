#include "physics.h"
#include "util.h"

// Movement validation and resource adjustments without structures
using namespace std;

bool isDirectlyConnected(int fromF, int fromR, int toF, int toR,
                         const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                         char& outConnType)
// Checks if two rooms touch each other directly and saves how they connect into outConnType
{
    outConnType = CONN_NONE; // Start by assuming there is no connection between the two rooms
    // Bounds check and reject moving to the exact same room
    if (fromF < 0 || fromF >= NUM_FLOORS || fromR < 0 || fromR >= ROOMS_PER_FLOOR ||
        toF < 0 || toF >= NUM_FLOORS || toR < 0 || toR >= ROOMS_PER_FLOOR)
    {
        return false;
    }
    if (fromF == toF && fromR == toR) //Checks if user is trying to move to the same room they are already in. If so, it returns false because you can't move to the same room.
    {
        return false;
    }
    // Same floor, adjacent rooms -> check horizontalConn
    if (fromF == toF) // Check if both rooms are on the exact same floor
    {
        if (toR == fromR + 1) // Check if the destination room is one step to the right
        {
            char c = horizontalConn[fromF][fromR]; // Look up the connection symbol between fromR and fromR + 1
            if (c != CONN_NONE) // Check if there is an actual connection (not an empty space)
            {
                outConnType = c; // Save the connection type (like 'D', 'W', 'L', or '#')
                return true; // Tell the caller the two rooms are directly next to each other
            }
            return false; // Return false because a space means these two rooms are not joined
        }
        if (toR == fromR - 1) // Check if the destination room is one step to the left
        {
            char c = horizontalConn[fromF][toR];
            if (c != CONN_NONE)
            {
                outConnType = c;
                return true;
            }
            return false;
        }
        return false;
    }

    // Stairs: F1-R1 <-> F2-R1 (0<->1), F2-R1 <-> F3-R1 (1<->2), F4-R1 <-> F5-R1 (3<->4)
    if (fromR == 0 && toR == 0) // Stairs only exist in the first room (index 0, i.e., R1) of each floor
    {
        if ((fromF == 0 && toF == 1) || (fromF == 1 && toF == 0) || // Check stairs between Floor 1 and Floor 2
            (fromF == 1 && toF == 2) || (fromF == 2 && toF == 1) ||  // Check stairs between Floor 2 and Floor 3
            (fromF == 3 && toF == 4) || (fromF == 4 && toF == 3))  // Check stairs between Floor 4 and Floor 5
            //(note: no stairs between F3 and F4)
        {
            outConnType = 'S'; // Set the connection type to 'S' for Stairs
            return true;
        }
    }

    // Lift 1: F1-R2 or F1-R3 (floor 0, rooms 1..2) <-> F2-R2 or F2-R3 (floor 1, rooms 1..2)
    if (((fromF == 0 && toF == 1) || (fromF == 1 && toF == 0)) && // Check if moving between Floor 1 (0) and Floor 2 (1)
        (fromR == 1 || fromR == 2) && (toR == 1 || toR == 2))  // Check if both rooms are either R2 (1) or R3 (2)
    {
        outConnType = '1'; // Set the connection type to '1' for Lift 1
        return true;
    }

    // Lift 2: any two different floors among F2-R4 (1), F4-R4 (3), F5-R4 (4)
    if (fromR == 3 && toR == 3 && fromF != toF) // Lift 2 only stops at R4 (index 3) on different floors
    {
        bool fromValid = (fromF == 1 || fromF == 3 || fromF == 4); // Lift 2 only stops at R4 (index 3) on different floors
        bool toValid   = (toF == 1 || toF == 3 || toF == 4); // Check if destination floor is F2 (idx 1), F4 (idx 3), F5 (idx4)
        if (fromValid && toValid) 
        {
            outConnType = '2'; // Set the connection type to '2' for Lift 2
            return true;
        }
    } 
    return false; // If none of the above rules matched, there is no direct path between the two rooms
}
// Checks whether the player is allowed to pass through a given connection type
bool canTraverse(int targetFloor, int targetRoom, char connType,
                 const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                 int emergencyTripsLeft, bool lift2Operational)
{
    (void)targetFloor; // Tell the compiler we intentionally don't use targetFloor here (prevents compiler warnings)
    (void)targetRoom; // Tell the compiler we intentionally don't use targetRoom here (prevents compiler warnings)

    if (connType == CONN_DOOR || connType == CONN_WINDOW || // Check if the path is a normal unlocked door ('D') or a window ('W')
        connType == 'S' || connType == '1') // Or check if the path is stairs ('S') or Lift 1 ('1')
    {
        return true; // All four of these paths are always open to pass through
    }
    if (connType == CONN_SOLID_WALL || connType == CONN_NONE) // Check if there is a solid wall ('#') or no connection (' ')
    {
        return false; // You can never walk through a wall or empty gap
    }
    if (connType == CONN_LOCKED_DOOR) // Check if the path is a locked door ('L')
    {
        return hasItem(inventory, inventoryCount, ENT_MASTER_KEY); // Allowed only if the player has the Master Key ('<') in their bag
    }
    if (connType == '2') // Check if the player wants to ride Lift 2 ('2')
    {
        return (lift2Operational || emergencyTripsLeft > 0); // Allowed only if Lift 2 is fixed OR the player still has emergency trips left
    }
    return false; // Block movement for any unknown connection symbol
}
// Adds or subtracts Energy and Time while keeping both clamped between 0 and 100
void applyResourceDelta(int& energy, int& time, int deltaEnergy, int deltaTime)
{
    // Adjust energy and time, ensuring they stay within the range of 0 to 100
    // clampInt is made in util.h and used here to make sure energy and time do not exceed the bounds of 0 and 100
    energy = clampInt(energy + deltaEnergy, 0, 100);
    time = clampInt(time + deltaTime, 0, 100);
}
// Adds or subtracts points from the player's score while keeping it between 0 and 520
void applyScoreDelta(int& score, int deltaScore)
{
    // Adjust score, ensuring it stays within the range of 0 to 520
    score = clampInt(score + deltaScore, 0, 520);
}
// Searches the player's bag to check if a specific item symbol is inside
bool hasItem(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount, char itemSymbol)
{
    // Check if the item is present in the inventory
    for (int i = 0; i < inventoryCount; i++) // Loop through every slot currently holding an item in the bag
    {
        if (inventory[i] == itemSymbol) // Check if the item at slot i matches the item we are looking for
        {
            return true; // Found it! Return true immediately
        }
    }
    return false; // Checked the whole bag and did not find the item, so return false
}
bool addItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol)
{
    // Check if the inventory is full
    if (inventoryCount >= MAX_INVENTORY_CAPACITY)
    {
        return false; // Cannot add item, inventory is full
    }

    // Add the item to the inventory
    inventory[inventoryCount] = itemSymbol;
    inventoryCount++;
    return true; // Item added successfully
}
bool removeItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol)
{
    // Find the item in the inventory
    for (int i = 0; i < inventoryCount; i++)
    {
        if (inventory[i] == itemSymbol)
        {
            // Shift items to fill the gap left by the removed item
            for (int j = i; j < inventoryCount - 1; j++)
            {
                inventory[j] = inventory[j + 1];
            }
            inventoryCount--;
            return true; // Item removed successfully
        }
    }
    return false; // Item not found in the inventory
}
