//mode.h: Functions to navigate modes m, c and f
#ifndef MODE_H
#define MODE_H

#include "map.h"

//Struct to store position of science goal
typedef struct {
    int x;
    int y;
} Point;

//Global science goal tracking 
extern Point science_goals[256];
extern int num_science_goals;

//check_parity: Check if a byte is corrupted or no
int check_parity(unsigned char byte);
//find_mode: Find most common value in array of 8 neighbouring cells
unsigned char find_mode(unsigned char *values, int count);
//move_valid: Check of next move is valid
int move_valid(int x, int y, int next_x, int next_y);
//calculate_energy: Calculate Energy needed
int calculate_energy(int next_x, int next_y, int current_x, int current_y);
//dfs: Depth First Search to find a path exists to science goal
int dfs(int row, int col, int goal_x, int goal_y, unsigned char **visited);
//mode_m: Query and display grid cell information
void mode_m(int rover_x, int rover_y, int x_loc, int y_loc);
//mode_c: Process movement commands from stdin
void mode_c(int rover_x, int rover_y);
//mode_f: Check if path exist to science goal
void mode_f(int rover_x, int rover_y, int sg_index);

#endif 
