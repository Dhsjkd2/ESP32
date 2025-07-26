#include "statemachine.h"

state_machine_t* fsm_init(state_t* pStartingState){
    // Note: starting state can be null, and there should be a handler for that in the code in case there is no prefered starting state
    state_machine_t* pStateMachine = calloc(1, sizeof(state_machine_t));
    fifo_config_t stateHistoryConfig = {
        .max_size = FSM_MAP_DEPTH
    };
    fifo_init(&stateHistoryConfig, &(pStateMachine->stateHistory));
    pStateMachine->pCurrentState = pStartingState;
    pStateMachine->semaphore = xSemaphoreCreateMutex();
    return pStateMachine;
}

void fsm_update(state_machine_t* pStateMachine){
    if(xSemaphoreTake(pStateMachine->semaphore, pdMS_TO_TICKS(100))){
        pStateMachine->pCurrentState->pUpdate(pStateMachine, NULL);
        xSemaphoreGive(pStateMachine->semaphore);
    }else{
        ESP_LOGE("FSM", "Failed to take semaphore for state machine update");
    }
}

void fsm_clear_search_history(state_machine_t* pStateMachine){
    memset(pStateMachine->stateHistory.pData, 0, pStateMachine->stateHistory.size * sizeof(void*));
}

void fsm_change_state(state_machine_t* pStateMachine, state_t* pNewState){
    if(xSemaphoreTake(pStateMachine->semaphore, pdMS_TO_TICKS(100))){
        fifo_push(&pStateMachine->stateHistory, pStateMachine->pCurrentState, sizeof(state_t*)); // push the current state to the history
        if(pStateMachine->pCurrentState->pStateGuardFunction == NULL){
            // Not all states have a guard function. If it doesn't exist, do this
            if(pStateMachine->pCurrentState->pStateExitFunction == NULL){
                // Some states don't need an exit function as they don't have a preferred next state
                pStateMachine->pCurrentState = pNewState; // change the current state
                pStateMachine->pCurrentState->pStateEntryFunction(pStateMachine, NULL);
            }else{
                pStateMachine->pCurrentState->pStateExitFunction(pStateMachine, NULL); // call the exit function of the current state
                pStateMachine->pCurrentState = pNewState; // change the current state
                pStateMachine->pCurrentState->pStateEntryFunction(pStateMachine, NULL); // call the entry function of the new state
            }
        }else{
            if(pStateMachine->pCurrentState->pStateGuardFunction(pStateMachine, NULL)){
                // allow change to next state
                pStateMachine->pCurrentState->pStateExitFunction(pStateMachine, NULL); // call the exit function of the current state
                pStateMachine->pCurrentState = pNewState; // change the current state
                pStateMachine->pCurrentState->pStateEntryFunction(pStateMachine, NULL); // call the entry function of the new state
            }else{
                ESP_LOGE("FSM", "Unable to change state. Rejected by guard function");
            }
        }
        xSemaphoreGive(pStateMachine->semaphore);
    }else{
        ESP_LOGE("FSM", "Failed to take semaphore for state change");
    }
}

void fsm_reset(state_machine_t* pStateMachine){
    // change it so that it will go to a neutral state
    if(xSemaphoreTake(pStateMachine->semaphore, pdMS_TO_TICKS(100))){
        state_t* pLastState = NULL;
        if(fifo_get(&(pStateMachine->stateHistory), pLastState, pStateMachine->stateHistory.head, sizeof(state_t)) != FIFO_OK){
            ESP_LOGE("FSM", "Failed to get first state from history");
            xSemaphoreGive(pStateMachine->semaphore);
            return;
        }  
        pStateMachine->pCurrentState = pLastState;

        fsm_change_state(pStateMachine, pLastState); // change to the last state

        // clear the state history
        fsm_clear_search_history(pStateMachine);

        ESP_LOGI("FSM", "State machine reset to first state: %s", pLastState->name);
    }else{
        ESP_LOGE("FSM", "Failed to take semaphore for state reset");
    }
}

void fsm_revert_state(state_machine_t* pStateMachine){
    if(xSemaphoreTake(pStateMachine->semaphore, pdMS_TO_TICKS(150))){
        state_t* pLastState = NULL;
        if(fifo_get(&(pStateMachine->stateHistory), pLastState, pStateMachine->stateHistory.head, sizeof(state_t)) != FIFO_OK){
            ESP_LOGE("FSM", "Failed to get previous state from history");
            fsm_reset(pStateMachine);
            return;
        }
        pStateMachine->pCurrentState->pStateExitFunction(pStateMachine, NULL);
        pStateMachine->pCurrentState = pLastState;
        pStateMachine->pCurrentState->pStateEntryFunction(pStateMachine, NULL);
        ESP_LOGI("FSM", "Reverted FSM to last state: %s", pLastState->name);
    }else{
        ESP_LOGE("FSM", "Failed to acquire semaphore to revert state");
    }
}

char* fsm_get_state(state_machine_t* pStateMachine){
    return pStateMachine->pCurrentState->name;
}

bool fsm_in_state(state_machine_t* pStateMachine, char* pStateName){
    // if semaphore cannot be acquired, will return false
    bool inState = false;
    if(xSemaphoreTake(pStateMachine->semaphore, pdMS_TO_TICKS(50))){
        inState = strcmp(pStateMachine->pCurrentState->name, pStateName) == 0 ? true : false;
        xSemaphoreGive(pStateMachine->semaphore);
    }else{
        ESP_LOGE("FSM", "Cannot acruiqre semaphore to check current state");
    }
    ESP_LOGI("FSM", "Current state name: %s", pStateMachine->pCurrentState->name);
    return inState;
}

void fsm_to_string(state_machine_t* pStateMachine){
    // print all past states
    for(uint8_t i = 0; i < pStateMachine->stateHistory.size; i++){
        ESP_LOGI("FSM", "");
    }
}



void fsm_free(state_machine_t* pStateMachine){
    // probably don't need to free both the name and the full struct seperately, will be done just in case tho
    vSemaphoreDelete(pStateMachine->semaphore);
    free(pStateMachine->stateHistory.pData);
    free(pStateMachine);
}
