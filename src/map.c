// Reads, parses and error handles of map data from binary files. 

#include "map.h"
#include "mode.h" 
#include <stdlib.h>
#include <stdio.h>

//Map file constants 
#define MAP_HEADER_SIZE 2                
#define MAP_FILE_SIZE 16386        

//Bit extraction constants from map map_data
#define HEIGHT_SHIFT 5             
#define HEIGHT_MASK 0x07           
#define TERRAIN_SHIFT 3
#define TERRAIN_MASK 0x03          
#define SCIENCE_GOAL_SHIFT 2      
#define ROVER_POSITION_SHIFT 1     
#define BIT_MASK 1                 

// Global 2D arrays storing map grid data
unsigned char **height;
unsigned char **terrain;
unsigned char **corrupted;
unsigned char **science_goal;
unsigned char **rover_position;

//allocate_array: Allocate 2D array in the heap
unsigned char **allocate_array(int width, int height){
    unsigned char **array = malloc(width * sizeof(unsigned char *));
    if (!array) {
        return NULL;
    }
    for (int i = 0; i < width; i++) {
        array[i] = malloc(height * sizeof(unsigned char));
        if (!array[i]) { 
            for (int j = 0; j < i; j++) {
                free(array[j]);
            }
            free(array);
            return NULL;
        }
    }
    return array;
}

//free_array: Free the 2D arrays
void free_array(unsigned char **array, int width){
    if (!array) return; 
    for (int i = 0; i < width; i++) {
        free(array[i]);
    }
    free(array);
}

// allocate_map_arrays: Allocates all global map arrays 
void allocate_map_arrays(void) {
    height = allocate_array(W,H);
    terrain = allocate_array(W,H);
    corrupted = allocate_array(W,H);
    science_goal = allocate_array(W,H);
    rover_position = allocate_array(W,H);
}

// free_map_arrays: Free all global map arrays
void free_map_arrays(void) {
    free_array(height, W);
    free_array(terrain, W);
    free_array(corrupted, W);
    free_array(science_goal, W);
    free_array(rover_position, W);
}

// read_mapfile: Reads the binary map file into memory
unsigned char *read_mapfile(char *mapfile){
    FILE *fp = fopen(mapfile, "rb");
    if (fp == NULL){
        printf("Did not open the file\n");
        return NULL;
    }
    unsigned char *data = malloc(MAP_FILE_SIZE);
    if(!data) {
        printf("Memory alllocation failed\n");
        fclose(fp);
        return NULL;
    }

    size_t n  = fread(data, 1, MAP_FILE_SIZE, fp);

    if (n != MAP_FILE_SIZE){
        printf("Did not read all the bytes");
        free(data);
        fclose(fp);
        return NULL;
    }
    fclose(fp);
    return data;
}

//parse_map_data: Decode map data and creat 2D arrays of heigh, terrain, corrupted cells, science goals.
void parse_map_data(unsigned char *map_data, int *rover_x, int *rover_y){
    int rover_found = 0;
    *rover_x = map_data[0];
    *rover_y = map_data[1]; 

    for (int i = 0;i < W*H; i++){
        int x = i % W;
        int y = i / W;
        unsigned char b = map_data[2+i];

        if (check_parity(b)){

            corrupted[x][y] = 0;
            height[x][y] = (b >> HEIGHT_SHIFT) & HEIGHT_MASK;
            terrain[x][y] = (b >> TERRAIN_SHIFT) & TERRAIN_MASK;
            science_goal[x][y]= (b >>SCIENCE_GOAL_SHIFT) & BIT_MASK;
            rover_position[x][y] = (b >>BIT_MASK) & BIT_MASK;

            if (science_goal[x][y] == 1) {
            science_goals[num_science_goals].x = x;
            science_goals[num_science_goals].y = y;
            num_science_goals++;
            }

            if (rover_position[x][y] && !rover_found){
                *rover_x = x;
                *rover_y = y;
                rover_found = 1;
            }
        }
        else {
            corrupted[x][y] = 1;
            height[x][y] = 0; //arbitary
            terrain[x][y] = 0; //arbitary
        }
    }
}

//correct_corrupted_cells: Correct corrupted cell using neigbouring 8 cells
void correct_corrupted_cells(int x, int y){
    //Store valid neigbouoring values
    unsigned char height_values[8] = {0};
    unsigned char terrain_values[8] = {0};
    int count = 0;

    for (int dy = -1; dy <=1; dy++){
        for (int dx = -1; dx <=1; dx++){
            //skip if selected cell
            if (dx == 0 && dy == 0){
                continue;
            }
            //Neigbouoring cell coordinate
            int nx = dx + x;
            int ny = dy + y;

            //check if neigbouoring cells are within grid boundary
            if (nx >=0 && nx < W && ny >= 0 && ny < H){
                if (corrupted[nx][ny] == 0){
                    height_values[count] = height[nx][ny];
                    terrain_values[count] = terrain[nx][ny];
                    count++;
                }
            }
        }
    }
    //find the most common occuring terrain/height
    height[x][y] = find_mode(height_values, count);
    terrain[x][y] = find_mode(terrain_values, count);  
}

//apply_error_correction: Apply filter to corrupted cells
void apply_error_correction(){
    for (int y = 0; y < H; y++){
        for (int x = 0; x < W; x++){
            if (corrupted[x][y] == 1){
                correct_corrupted_cells(x,y);
            }
        }
    }
}
