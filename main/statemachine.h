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

    typedef struct state_machine_t state_machine_t;
    typedef struct state_t state_t;

    extern const char* FSM_TAG;
    
    
    // sm function signatures
    typedef void (*statefunc_t) (state_machine_t*, void* pData);
    typedef bool (*statefunc_guard_t) (state_machine_t*, void* pData);
    typedef void (*statefunc_exit_t) (state_machine_t*, void* pData);
    typedef void (*statefunc_entry_t) (state_machine_t*, void* pData);
    typedef statefunc_t (*statefunc_update_t) (state_machine_t*, void* pData);
    // typedefs

    // can be used for a more comprehensive state
    struct state_t {
        const char* name;
        statefunc_update_t pUpdate;
        statefunc_guard_t pStateGuardFunction;
        statefunc_exit_t pStateExitFunction;
        statefunc_entry_t pStateEntryFunction;
    };

    // actual statemachine type
    struct state_machine_t {
        state_t* pCurrentState;
        SemaphoreHandle_t semaphore;
        fifo_t stateHistory;
    };


    


    // functions

    state_machine_t* fsm_init(state_t* pStartingState);
    void fsm_update(state_machine_t* pStateMachine);
    void fsm_change_state(state_machine_t* pStateMachine, state_t* pNewState);
    void fsm_reset(state_machine_t* pStateMachine); // switch to neutral state
    void fsm_revert_state(state_machine_t* pStateMachine);
    char* fsm_get_state(state_machine_t* pStateMachine);
    bool fsm_in_state(state_machine_t* pStateMachine, char* pStateName);
    void fsm_to_string(state_machine_t* pStateMachine); // prints the data to console
    void fsm_clear_search_history(state_machine_t* pStateMachine); // clears the history (wink)
    void fsm_free(state_machine_t* pStateMachine); // clears the Fifo data (including its name :o)


    
#endif