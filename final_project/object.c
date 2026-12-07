#include "object.h"
#include "uart_extra_help.h"
#include <string.h>
#include <stdint.h>

#define MAX_OBJECTS 15
#define SCAN_VALUES 90

static object_data object_memory[MAX_OBJECTS];
static int object_count;

/* Send a sequence of bytes through the existing UART character function. */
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

void send_object_data(void)
{
    unsigned char buffer[1 + (MAX_OBJECTS * 12)];
    unsigned char object_command = '0';
    unsigned char end_command = 'o';
    int index = 1;
    int i;
    uint32_t angle;

    uart_send_bytes(&object_command, 1);

    buffer[0] = (unsigned char)object_count;

    for (i = 0; i < object_count; i++) {
        memcpy(&buffer[index], &object_memory[i].distance, sizeof(float));
        index += sizeof(float);

        angle = (uint32_t)object_memory[i].angle;
        memcpy(&buffer[index], &angle, sizeof(uint32_t));
        index += sizeof(uint32_t);

        memcpy(&buffer[index], &object_memory[i].width, sizeof(float));
        index += sizeof(float);
    }

    uart_send_bytes(buffer, (unsigned int)index);
    uart_send_bytes(&end_command, 1);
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
        uart_send_bytes(&command, 1);
    }
}

void send_distance_traveled(float distance)
{
    unsigned char command = 'D';

    uart_send_bytes(&command, 1);
    uart_send_bytes((const unsigned char *)&distance, sizeof(float));
}
