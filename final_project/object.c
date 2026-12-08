/*
*object.c
*
*Crreated November 18, 2026
*Author: Kai Gasparovich
*/

#include "object.h"
#include "uart_extra_help.h"

#include <stdint.h>
#include <string.h>

#define MAX_OBJECTS 15 
#define SCAN_VALUES 91

static object_data object_memory[MAX_OBJECTS];
static int object_count;

/* Sends bytes through UART. */
static void uart_send_bytes(const unsigned char *data, unsigned int length) {
    unsigned int i;

    for (i = 0; i < length; i++) {
        uart_sendChar((char)data[i]);
    }
}
//Cleares stored objects and resets the counter
void reset_object_memory(void) {
    object_count = 0;
}

//Adds object distance, angle and width to the array
void add_object_data(float distance, unsigned char angle, float width) {
    if (object_count < MAX_OBJECTS) {
        object_memory[object_count].distance = distance;
        object_memory[object_count].angle = angle;
        object_memory[object_count].width = width;
        object_count++;
    }
}
//Sends distance values from the scan to the GUI
void send_scan_data(float scan_data[SCAN_VALUES]) {
    unsigned char command = 'X';
    unsigned char end_command = 'Z';

    uart_send_bytes((const unsigned char *)"180", 3);
    uart_send_bytes(&command, 1);
    //Sends all of the distance readings
    uart_send_bytes((const unsigned char *)scan_data, SCAN_VALUES * sizeof(float));
    //Sends char to show readings are done
    uart_send_bytes(&end_command, 1);
}

//Sends object info to the GUI
void send_object_data(void) {
    unsigned char separator = '\n';
    int i;

    //Sends the command, number of objects and a seperator
    uart_sendChar('O');
    uart_sendChar((char)object_count);
    uart_sendChar((char)separator);

    for (i = 0; i < object_count; i++) {
        float distance_m = object_memory[i].distance / 100.0f;
        float width_m = object_memory[i].width / 100.0f;
        //Sends distance of object
        uart_send_bytes((const unsigned char *)&distance_m, sizeof(float));
        //Sends anmgle
        uart_sendChar((char)object_memory[i].angle);
        //Sends width
        uart_send_bytes((const unsigned char *)&width_m, sizeof(float));
        //Seperator between objects
        uart_sendChar((char)separator);
    }
}

//Determines whether or not an object was hit
void send_movement_status(int hit_object, unsigned char extra_six_bits) {
    unsigned char command;

    
    if (hit_object) {
        //Sends l if object was hit
        command = 'l';
        uart_send_bytes(&command, 1);
        //Sends number of objects detected
        command = (unsigned char)object_count;
        uart_send_bytes(&command, 1);
        //Keeps the last 6 bits
        extra_six_bits &= 0x3F;
        uart_send_bytes(&extra_six_bits, 1);
    } else {
        //Sends k if no object was hit
        command = 'k';
        uart_sendChar((char)command);
    }
}

//Sends total distance traveled
void send_distance_traveled(float distance) {
    unsigned char command = 'D';

    uart_sendChar((char)command);
    uart_send_bytes((const unsigned char *)&distance, sizeof(float));
}
