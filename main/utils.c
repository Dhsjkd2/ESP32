#include "utils.h"

// unfortunately, the c max() function only gives the max of two inputs, meaning we need to implement our own
// pretty easy fortunately
float max_in_arr(float* pX, size_t size){
    float max = 0;
    for(int i = 0; i < size; i++){
        if(*(pX+i) > max){
            max = *(pX + i);
        }
    }
    return max;
}

void orbit(void* pConstants){
    // implement!
    // should honestly have a return value, but whatever ig
    // purely mathematical, so inlining should be okay
}