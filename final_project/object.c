#include "object.h"
#include "uart_extra_help.h"

#include <stdint.h>
#include <string.h>

#define MAX_OBJECTS 15
#define SCAN_VALUES 91

static object_data object_memory[MAX_OBJECTS];
static int object_count;

/* Send a sequence of bytes through the UART. */
static void uart_send_bytes(const unsigned char *data, unsigned int length)
{
    unsigned int i;

    for (i = 0; i < length; i++) {
        uart_sendChar((char)data[i]);
    }
}

void reset_object_memory(void)
{
    object_count = 0;
}

void add_object_data(float distance, unsigned char angle, float width)
{
    if (object_count < MAX_OBJECTS) {
        object_memory[object_count].distance = distance;
        object_memory[object_count].angle = angle;
        object_memory[object_count].width = width;
        object_count++;
    }
}

void send_scan_data(float scan_data[SCAN_VALUES])
{
    unsigned char command = 'X';
    unsigned char end_command = 'Z';

    uart_send_bytes((const unsigned char *)"180", 3);
    uart_send_bytes(&command, 1);
    uart_send_bytes((const unsigned char *)scan_data,
                    SCAN_VALUES * sizeof(float));
    uart_send_bytes(&end_command, 1);
}

/*
 * GUI packet format:
 *   'O'
 *   one-byte object count
 *   newline separator
 *   For each object:
 *       float distance in meters
 *       one-byte angle in degrees
 *       float width in meters
 *       newline separator
 */
void send_object_data(void)
{
    unsigned char separator = '\n';
    int i;

    uart_sendChar('O');
    uart_sendChar((char)object_count);
    uart_sendChar((char)separator);

    for (i = 0; i < object_count; i++) {
        float distance_m = object_memory[i].distance / 100.0f;
        float width_m = object_memory[i].width / 100.0f;

        uart_send_bytes((const unsigned char *)&distance_m, sizeof(float));
        uart_sendChar((char)object_memory[i].angle);
        uart_send_bytes((const unsigned char *)&width_m, sizeof(float));
        uart_sendChar((char)separator);
    }
}

void send_movement_status(int hit_object, unsigned char extra_six_bits)
{
    unsigned char command;

    if (hit_object) {
        command = 'l';
        uart_send_bytes(&command, 1);

        command = (unsigned char)object_count;
        uart_send_bytes(&command, 1);

        extra_six_bits &= 0x3F;
        uart_send_bytes(&extra_six_bits, 1);
    } else {
        command = 'k';
        uart_sendChar((char)command);
    }
}

void send_distance_traveled(float distance)
{
    unsigned char command = 'D';

    uart_sendChar((char)command);
    uart_send_bytes((const unsigned char *)&distance, sizeof(float));
}