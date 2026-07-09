//mode.c: Contains functions for the three navigation modes m (query grid cell information), c (simulate path with movement commands) and m(checks if path exists to science goal)
#include "mode.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Movement and terrain constants
#define MAX_SCIENCE_GOALS 256      
#define MAX_NEIGHBORS 8            
#define BITS_PER_BYTE 8            
#define MAX_SLOPE_DIFF 1           
#define IMPASSABLE_TERRAIN 3

// Terrain cost multipliers for energy calculation
#define TERRAIN_COST_T0 1        
#define TERRAIN_COST_T1 2       
#define TERRAIN_COST_T2 4       
#define SLOPE_ENERGY_PER_METER 10 

// Direction indices 
#define NORTH_DIR 0                
#define EAST_DIR 1                
#define SOUTH_DIR 2                
#define WEST_DIR 3                
#define NUM_DIRECTIONS 4           

// Turn calculation constant
#define DEGREES_PER_TURN 90        

// Command parsing constants
#define MAX_LINE_LENGTH 265        
#define MAX_COMMAND_LENGTH 20      


// Global science goal tracking
Point science_goals[MAX_SCIENCE_GOALS];
int num_science_goals = 0;

//check_parity: Check if a byte is corrupted or no. Returns 1 if not corrupted
int check_parity(unsigned char byte) {
    int ones = 0;
    for (int i = 0; i < BITS_PER_BYTE; i++) {
        if (byte & (1 << i)) ones++;
    }
    return (ones % 2 == 0);
}

//find_mode: Find most common value in array of 8 neighbouring cells
unsigned char find_mode(unsigned char *values, int count){
    if (count == 0){
        return 0;
    }

    int frequency[MAX_NEIGHBORS] = {0};
    for (int i = 0; i < count; i++){
        frequency[values[i]]++;
    }

    int max_frequency = 0;
    unsigned char mode_value = 0;

    for (int i = 0; i < MAX_NEIGHBORS; i++) {
        if (frequency[i] > max_frequency) {
            max_frequency = frequency[i];
            mode_value = i;
        }
    }
    return mode_value;
}

//move_valid: Check of next move is valid
int move_valid(int current_rover_x, int current_rover_y, int next_x, int next_y){
    if (next_x < 0 || next_x >= W || next_y < 0 || next_y >= H){
        return 0;
    }
    //Check terrain
    if (terrain[next_x][next_y] == IMPASSABLE_TERRAIN){
        return 0;
    }
    //Check slope
    int height_diff = abs(height[next_x][next_y] - height[current_rover_x][current_rover_y]);
    if (height_diff > MAX_SLOPE_DIFF){
    return 0;
    }
    return 1;
}

//calculate_energy: Calculate Energy needed
int calculate_energy(int next_x, int next_y, int current_x, int current_y){
    //calculate energy 
    //terrain cost: type0 = 1, type1 = 2, type2 = 4
    int terrain_cost = TERRAIN_COST_T0;
    if (terrain[next_x][next_y] == 1) {
        terrain_cost = TERRAIN_COST_T1;
    } else if (terrain[next_x][next_y] == 2) {
        terrain_cost = TERRAIN_COST_T2;
    }
    // Slope cost
    int height_diff = abs(height[next_x][next_y] - height[current_x][current_y]);
    int slope_cost = height_diff * SLOPE_ENERGY_PER_METER;

    return terrain_cost + slope_cost;
}

//dfs: Depth First Search to find a path exists to science goal
int dfs(int row, int col, int goal_x, int goal_y, unsigned char **visited) {

    if (visited[row][col] == 1){
        return 0;
    }
    visited[row][col] = 1;
    
    if (row == goal_x && col == goal_y){
        return 1;  //path found
    }  
    if (row+1 < H && visited[row+1][col] == 0 && move_valid(row, col, row+1, col)){
        if (dfs(row+1, col, goal_x, goal_y, visited) == 1){
            return 1;
        }
    }
    if (row-1 >= 0 && visited[row-1][col] == 0 && move_valid(row, col, row-1, col)){
        if (dfs(row-1, col, goal_x, goal_y, visited) == 1){
            return 1;
        }
    }
    if (col-1 >= 0 && visited[row][col-1] == 0 && move_valid(row, col, row, col-1)){
        if (dfs(row, col-1, goal_x, goal_y, visited) == 1){
            return 1;
        }
    }
    if (col+1 < W && visited[row][col+1] == 0 && move_valid(row, col, row, col+1)){
        if (dfs(row, col+1, goal_x, goal_y, visited) == 1){
            return 1;
        }
    }
    return 0;
}

//mode_m: Query and display grid cell information
void mode_m(int rover_x, int rover_y, int x_loc, int y_loc){
    printf("Grid cell (x=%d, y=%d)\n", x_loc, y_loc);
    printf("Topo height: %dm\n", height[x_loc][y_loc]);
    printf("Terrain type: %d\n", terrain[x_loc][y_loc]);

    if (science_goal[x_loc][y_loc]) {
        printf("Specified location is a science goal\n");
    }

    if (x_loc == rover_x && y_loc == rover_y) {
        printf("Specified location is initial rover position\n");
    }
}

//mode_c: Process movement commands from stdin
void mode_c(int rover_x, int rover_y){

    int dx[NUM_DIRECTIONS] = {0, 1, 0, -1};
    int dy[NUM_DIRECTIONS] = {1, 0, -1, 0};
    
    //Tracking variables
    int current_rover_x = rover_x;
    int current_rover_y = rover_y;
    int heading = NORTH_DIR; //start facing north
    int total_energy = 0;
    int last_valid_x = rover_x;
    int last_valid_y = rover_y;
    int path_feasible = 1;

    char line[MAX_LINE_LENGTH];
    //Process commands from stdin
    while ( fgets(line, sizeof(line), stdin) != NULL ){
        line[strcspn(line, "\n")] = 0;

        if ( (strcmp(line, "end") == 0 ) ){
            break;
        }
        char command[MAX_COMMAND_LENGTH];
        int value;

        if ( sscanf(line, "%s %d", command, &value) == 2 ){
            
            if ( strcmp(command, "forward") == 0 ){
                for (int step = 0; step < value; step++){
                    int next_x = current_rover_x + dx[heading];
                    int next_y = current_rover_y + dy[heading];

                    //check bounds
                    if (!move_valid(current_rover_x, current_rover_y, next_x, next_y)){
                        path_feasible = 0;
                        break;
                    }

                    //update position and eneergy 
                    total_energy += calculate_energy(next_x, next_y, current_rover_x, current_rover_y);
                    current_rover_x = next_x;
                    current_rover_y = next_y;
                    last_valid_x = current_rover_x;
                    last_valid_y = current_rover_y;
                }
                if (!path_feasible) { break; };
            }
            else if( strcmp(command, "backwards") == 0 ){
                for (int step = 0; step < value; step++){
                    int next_x = current_rover_x - dx[heading];
                    int next_y = current_rover_y - dy[heading];

                    //check bounds
                    if (!move_valid(current_rover_x, current_rover_y, next_x, next_y)){
                        path_feasible = 0;
                        break;
                    }

                    //update position and energy 
                    total_energy += calculate_energy(next_x, next_y, current_rover_x, current_rover_y);
                    current_rover_x = next_x;
                    current_rover_y = next_y;
                    last_valid_x = current_rover_x;
                    last_valid_y = current_rover_y;
                }
                if (!path_feasible) { break; };
            }
            else if( strcmp(command, "left") == 0 ){
                int turns = value / DEGREES_PER_TURN;
                heading = (heading + NUM_DIRECTIONS - (turns % NUM_DIRECTIONS)) % NUM_DIRECTIONS;
            }
            else if ( strcmp(command, "right") == 0 ){
                int turns = value / DEGREES_PER_TURN;
                heading = (heading + (turns % NUM_DIRECTIONS)) % NUM_DIRECTIONS;
            }
        }
    }
    //Output
    if (path_feasible) {
        printf("Path is feasible\n");
        printf("Energy required to complete path: %d\n", total_energy);
    } 
    else {
        printf("Path is not feasible\n");
        printf("Last feasible position: (x=%d, y=%d)\n", last_valid_x, last_valid_y);
    }
}

//mode_f: Check if path exist to science goal
void mode_f(int rover_x, int rover_y, int sg_index){
    if (sg_index < 0 || sg_index >= num_science_goals){
        printf("Input error: unable to process data/commands.\n");
        return;
    }

    int goal_x = science_goals[sg_index].x;
    int goal_y = science_goals[sg_index].y;
    
    //create visited array
    unsigned char **visited = allocate_array(W, H);
    if (!visited) {
        printf("Memory allocation failed\n");
        return;
    }
    
    //initialize visited array to 0s
    for (int i = 0; i < W; i++){
        for (int j = 0; j < H; j++){
            visited[i][j] = 0;
        }
    }

    // DFS to check if path exists
    if (dfs(rover_x, rover_y, goal_x, goal_y, visited)){
        printf("Feasible path exists.\n");
    } else {
        printf("There are no feasible paths to this location.\n");
    }
    free_array(visited, W);
}




