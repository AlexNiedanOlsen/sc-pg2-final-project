#include "object.h"
#include "uart_extra_help.h"
#include <stdio.h>
#include <string.h>
#include <stdint.h>

#define MAX_OBJECTS 15
#define SCAN_VALUES 90

static object_data object_memory[MAX_OBJECTS];
static int object_count;

void reset_object_memory(void) {
    // Resets object memory and count
    object_count = 0;
}

void add_object_data(float distance, unsigned char angle, float width){
    // Adds object data if there is space
    if (object_count < MAX_OBJECTS){
        object_memory[object_count].distance = distance;
        object_memory[object_count].angle = angle;
        object_memory[object_count].width = width;
        object_count++;
    }
}

void send_scan_data(float scan_data[SCAN_VALUES]) {
    unsigned char command = 'X';
    unsigned char end_command = 'Z';

    // Sends the scan
    uart_send_bytes((unsigned char *)"180", 3);
    uart_send_bytes(&command, 1);
    uart_send_bytes((unsigned char *)scan_data, SCAN_VALUES * sizeof(float));
    uart_send_bytes(&end_command, 1);
}
// Sends object data
void send_object_Data(void) {
    unsigned char buffer[1 + (MAX_OBJECTS * 12)];
    unsigned char object_command = '0';
    uart_send_bytes(&object_command, 1);
    buffer[0] = object_count;
    int index = 1;

    for (int i = 0; i < object_count; i++){
        memcpy(&buffer[index], &object_memory[i].distance, sizeof((float)));
        index += sizeof(float);

        uint32_t angle = object_memory[i].angle;
        memcpy(&buffer[index], &angle, sizeof(uint32_t));
        index += sizeof(uint32_t);

        memcpy(&buffer[index], &object_memory[i].width, sizeof((float)));
        index += sizeof(float);
    }
    uart_send_bytes(buffer, index);
    unsigned char end_command = 'o';
    uart_send_bytes(&end_command, 1);
}
// Sends movement status
void send_movement_status(int hit_object, unsigned char extra_six_bits) {
    unsigned char command;
    if (hit_object)
    {
        command = 'l';
        // Collision
        uart_send_bytes(&command, 1);
        // Sends object count
        unsigned char count = object_count;
        uart_send_bytes(&count, 1);
        // Sends the extra 6 bits for Braden
        extra_six_bits &= 0x3F;
        uart_send_bytes(&extra_six_bits, 1);
    }else {
        command = 'k';
        uart_send_bytes(&command, 1);
    }
}

// Sends dostance traveled
void send_distance_traveled(float distance) {
    unsigned char command = 'D';
    uart_send_bytes(&command, 1);
    uart_send_bytes((unsigned char *)&distance, sizeof(float));
}
