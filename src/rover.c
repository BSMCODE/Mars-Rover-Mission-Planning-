/*
rover.c: processes binary map data from satellite communications and performs three types of operations:
  Mode M: Query grid cell information
  Mode C: Simulate rover path with movement commands
  Mode F: Check if feasible path exists to science goal
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bitmap.h"
#include "map.h"
#include "mode.h"

int main(int argc, char **argv) {
    
    //Validate number of min arguments
    if (argc < 3) {
        printf("Input error: unable to process data/commands.");
    }

    char mode = argv[1][0];
    char *mapfile = argv[2];

    if (mode == 'm' && argc < 5) {
        printf("Input error: unable to process data/commands.\n");
        return 1;
    }

    if (mode == 'f' && argc < 4) {
        printf("Input error: unable to process data/commands.\n");
        return 1;
    }

    //Allocate 2D arrays on teh heap
    allocate_map_arrays();

    //Check if memory has been allocated succesfully
    if (!height || !terrain || !corrupted || !science_goal || !rover_position) {
    printf("Memory allocation failed\n");
    free_map_arrays();
    return 1;
    }

    //Read map binary file into memory
    unsigned char *map_data = read_mapfile(mapfile);
    if (!map_data) {
        free_map_arrays();
        return 1; 
    }

    //Parse binary data into grid array and find rove x and y coordinates
    int rover_x, rover_y;
    parse_map_data(map_data, &rover_x, &rover_y);
    //Apply filetr
    apply_error_correction();

    if (mode == 'm') {    
        int x_loc = atoi(argv[3]);
        int y_loc = atoi(argv[4]);
        mode_m(rover_x, rover_y, x_loc, y_loc);
    }

    if (mode == 'c'){
        mode_c(rover_x, rover_y);
    }

    if (mode == 'f'){
        int sg_index = atoi(argv[3]);
        mode_f(rover_x, rover_y, sg_index);
    }
    //Free all dynamic memory
    free(map_data);
    free_map_arrays();
    return 0;
}



