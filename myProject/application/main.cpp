#include <cstdio>
#include "FreeRTOS.h"
#include "task.h"
#include "test_osapi.h"

extern "C" void exit(int status) {
    while(1) { ; }
}

int main(void) {
    std::printf("Running tests\n");
    xTaskCreate(taskOSAPI_TEST, "test", configMINIMAL_STACK_SIZE + 1024, NULL, 3, NULL);
    vTaskStartScheduler();
}



// This function will be called when FreeRTOS detects stack overflow
void vApplicationStackOverflowHook( TaskHandle_t xTask, char *pcTaskName ) {
    std::printf("Stack overflow in task: %s\n", pcTaskName);
    while(1) {
        ;
    }    
}