#ifndef STATEMACHINE_H
#define STATEMACHINE_H
    // includes
    #include <string.h>
    #include "esp_log.h"
    #include "freertos/FreeRTOS.h"
    #include "freertos/semphr.h"
    #include "fifo.h"
    #include <assert.h>

    // macros
    #define FSM_MAP_DEPTH 0 // define how long the FIFO of the FSM be (the history essentially)

    // NOTE, all the memory allocation stuff is written in the fifo library so the FSM won't need to do much except use the functions as a wrapper
    // fsm_free() must be called at the end of the life cycle

    // sm function signatures
    typedef void (*statefunc_t) ();
    typedef bool (*statefunc_guard_t) ();
    typedef void (*statefunc_exit_t) ();
    typedef void (*statefunc_entry_t) ();
    // typedefs

    // can be used for a more comprehensive state
    typedef struct{
        const char* name;
        statefunc_t pStateFunction;
        statefunc_guard_t pStateGuardFunction;
        statefunc_exit_t pStateExitFunction;
        statefunc_entry_t pStateEntryFunction;
    }state_t;

    // actual statemachine type
    typedef struct {
        const char* name;
        void* pInstance; // may not be needed
        state_t* pCurrentState;
        void* pEventData;
        SemaphoreHandle_t semaphore;
        fifo_t stateHistory;
    }state_machine_t;

    typedef struct {
        char* name;
        uint32_t name_size; // should be equal to strlen(name);
        SemaphoreHandle_t sem;
    }state_machine_config_t;

    // functions

    state_machine_t* fsm_init(state_t* pStartingState);
    void fsm_update(state_machine_t* pStateMachine);
    char* fsm_get_state(state_machine_t* pStateMachine);
    bool fsm_in_state(state_machine_t* pStateMachine, char* pStateName);
    void fsm_to_string(state_machine_t* pStateMachine); // prints the data to console
    void fsm_clear_search_history(state_machine_t* pStateMachine); // clears the history (wink)
    void fsm_free(state_machine_t* pStateMachine); // clears the Fifo data (including its name :o)


    
#endif