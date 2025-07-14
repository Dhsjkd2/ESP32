#include "statemachine.h"

state_machine_t* fsm_init(state_t* pStartingState, state_machine_config_t* pStateMachineConfig){
    // Note: starting state can be null, and there should be a handler for that in the code in case there is no prefered starting state
    state_machine_t* pStateMachine = calloc(1, sizeof(state_machine_t));
    fifo_config_t stateHistoryConfig = {
        max_size = FSM_MAP_DEPTH
    }
    fifo_init(&stateHistoryConfig, pStateMachine->stateHistory);
    pStateMachine->pCurrentState = pStartingState;
    pStateMachine->name = (char*) calloc(1, pStateMachineConfig->name_size);
    strcpy(pStateMachine->name, pStateMachineConfig->name, pStateMachineConfig->name_size); // stcpy is preferred for strings
    pStateMachine->semaphore = pStateMachineConfig->sem;
}

void fsm_update(state_machine_t* pStateMachine){

}

inline char* fsm_get_state(state_machine_t* pStateMachine){
    return pStateMachine->pCurrentState->name;
}

bool fsm_in_state(state_machine_t* pStateMachine, char* pStateName){

}

void fsm_to_string(state_machine_t* pStateMachine){

}

void fsm_clear_search_history(state_machine_t* pStateMachine){
    pStateMachine->stateHistory
}

void fsm_free(state_machine_t* pStateMachine){
    // probably don't need to free both the name and the full struct seperately, will be done just in case tho
    free(pStateMachine->name);
    free(pStateMachine)
}

static void xStateMachineTask(void * pParameters){
    // read sensors, update, execute
}