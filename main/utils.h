#ifndef UTILS_H
#define UTILS_H

    #include <stdlib.h>
    #include <inttypes.h>
    #include <math.h>
    // useful constants

    // useful functions
    float max_in_arr(float* pX, size_t size);
    int16_t orbit(void* pConstants); // left constants as a pointer because havent decided them yet
#endif