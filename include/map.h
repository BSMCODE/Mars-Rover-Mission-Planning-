//map.h: Functions to read, parse and manage map grid data from binary files
#ifndef MAP_H
#define MAP_H

#include <stdio.h>

//Grid dimensions
#define W 128
#define H 128

//Global map arrays
extern unsigned char **height;
extern unsigned char **terrain;
extern unsigned char **corrupted;
extern unsigned char **science_goal;
extern unsigned char **rover_position;

//allocate_array: Allocate 2D array in the heap
unsigned char **allocate_array(int width, int height);
//free_array: Free the 2D arrays
void free_array(unsigned char **array, int width);
// allocate_map_arrays: Allocates all global map arrays 
void allocate_map_arrays(void);
// free_map_arrays: Free all global map arrays
void free_map_arrays(void);
// read_mapfile: Reads the binary map file into memory
unsigned char *read_mapfile(char *mapfile);
//parse_map_data: Decode map data and creat 2D arrays of heigh, terrain, corrupted cells, science goals.
void parse_map_data(unsigned char *map_data, int *rover_x, int *rover_y);
//correct_corrupted_cells: Correct corrupted cell using neigbouring 8 cells
void correct_corrupted_cells(int x, int y);
//apply_error_correction: Apply filter to corrupted cells
void apply_error_correction(void);

#endif 

