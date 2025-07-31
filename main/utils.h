#ifndef UTILS_H
#define UTILS_H

    #include <stdlib.h>
    #include <inttypes.h>
    #include <math.h>
    // useful constants for orbit
    #define ORBIT_RADIUS_CM 
    #define DIRECTION_SCALE 1.5

    // useful functions
    float max_in_arr(float* pX, size_t size);
    float orbit(int ball_dir, int radius, int ball_dist); // left constants as a pointer because havent decided them yet
#endif