// custom FIFO data structure implementation
// NOT a ring buffer
#ifndef FIFO_H
#define FIFO_H
    // includes
    #include <inttypes.h>
    #include <stdlib.h>
    #include <stdbool.h>
    #include <string.h>
    #include "esp_log.h"

    // typedefs
    typedef struct{
        // avoid using int for head and tail because too large for no reason
        // I guess there is theoretically a max size, should be known
        uint32_t size;
        uint32_t current_size;
        uint32_t head;
        uint32_t tail;
        void** pData;
    }fifo_t;

    typedef struct{
        size_t max_size;
    }fifo_config_t;
    
    // Macros
    // ERROR CODES 
    // 0x00 -> Fifo OK
    #define FIFO_OK 0x00
    #define MALLOC_FAILED 0x01
    #define FIFO_UNDERFLOW 0x02
    #define FIFO_OVERFLOW 0x03
    #define FIFO_ELEMENT_NOT_EXIST 0x04
    #define FIFO_FREE_OK FIFO_OK
    
    // functions
    uint8_t fifo_init(fifo_config_t* pFifoConfig, fifo_t* pFifo);
    uint8_t fifo_push(fifo_t* pFifo, void* pLocation, size_t bytes);
    uint8_t fifo_pop(fifo_t* pFifo, void* pLocation, size_t bytes);
    uint8_t fifo_get(fifo_t* pFifo, void* pLocation, int32_t pos, size_t bytes); // allows you to fetch any value (not really a fifo anymore)
    uint8_t fifo_free(fifo_t* pFifo); // frees all memory used by the Fifo. This also will delete the name and all the data
    uint8_t fifo_clear(fifo_t* pFifo);
    // could be inlined, should be a quick ternary operator
    // could be inlined, should be a quick ternary operator
    inline bool fifo_is_empty(fifo_t* pFifo){ // empty is head == tail
        return (pFifo->head == pFifo->tail) ? true : false;
    }
    inline bool fifo_is_full(fifo_t* pFifo){
        return (pFifo->current_size == pFifo->size) ? true : false;
    }



#endif