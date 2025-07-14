#include "fifo.h"

uint8_t fifo_init(fifo_config_t* pFifoConfig, fifo_t* pFifo){
    pFifo->size = pFifoConfig->max_size;
    pFifo->head = 0;
    pFifo->tail = 0;
    pFifo->pData = calloc(pFifo->size, sizeof(void*));
    return FIFO_OK;
}
uint8_t fifo_push(fifo_t* pFifo, void* pLocation, size_t bytes){
    if(fifo_is_full(pFifo)){
        return FIFO_OVERFLOW;
    }
    pFifo->pData[pFifo->head] = pLocation;
    pFifo->head = (pFifo->head + 1) % pFifo->size;
    pFifo->current_size++;
    return FIFO_OK;
}
uint8_t fifo_pop(fifo_t* pFifo, void* pLocation, size_t bytes){
    if(fifo_is_empty(pFifo)){
        return FIFO_UNDERFLOW;
    }
    void* pTemp = pFifo->pData[pFifo->tail];
    pFifo->pData[pFifo->tail] = 0;
    pFifo->tail = (pFifo->tail + 1) % pFifo->size; // ring buffer as the modulo will cause it to loop back to 0 if overflow. Shouldn't be
    pFifo->current_size--;
    if(pLocation == NULL){
        // don't want the value from the pop
        return FIFO_OK;
    }
    memcpy(pLocation, pTemp, sizeof(bytes));
    return FIFO_OK;
}
uint8_t fifo_get(fifo_t* pFifo, void* pLocation, int32_t pos, size_t bytes){
    // need to check if the element to be fetched exists, or is just blank
    
    if(pos > pFifo->current_size){
        return FIFO_ELEMENT_NOT_EXIST;
    }
    memcpy(pLocation, pFifo->pData[pos], sizeof(void*));
    return FIFO_OK;
}

uint8_t fifo_free(fifo_t* pFifo){
    free(pFifo->pData);
    return FIFO_FREE_OK;
    /*
    Because if FIFO_FREE_OK is 0x00 (0), the following should be used the free is successful:
    if(!fifo_free(fifoA)){
        // error handle
    }
    */
}

uint8_t fifo_clear(fifo_t* pFifo){
    // Funny trick. By freeing and reallocating it, it basically does the same thing as clearing it
    free(pFifo->pData);
    realloc(pFifo->pData, pFifo->size);
    return FIFO_OK;
}





