#include "statedefs.h"
#include "statemachine.h"

current_data_robot_t current_robot = {0};

#ifdef KICKER_ENABLED
    init_kicker();
#endif
// This file contains state definitions for the state machine.

/*
How to write a state function:

generic state function:

    void state_function_name(state_machine_t* pStateMachine, void* pData){
        if(pData != NULL){
            // If state data is actually passed in, use it
            
        }
        // body of the state function
    }

Notes:

1. Exit function must call the guard function (only for the orbit states and state where there is an "objective")
*/

/* -- NEUTRAL STATES -- */


/* -- ATTACK STATES -- */


/* -- DEFENCE STATES -- */


/* -- DEFAULT NOTHING STATE FUNCTIONS -- */

void null_state_enter(state_machine_t* pStateMachine){
    
}
void null_state_exit(state_machine_t* pStateMachine){
    
}
void null_state_update(state_machine_t* pStateMachine){
    ESP_LOGE(FSM_TAG, "Error in code. Shouldn't be here...");
}

