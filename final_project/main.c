
// Alex Niedan-Olsen
/**
 * main.c
 */

#include <stdint.h>
#include <stddef.h>

#include "uart_extra_help.h"
#include "Timer.h"
#include "open_interface.h"
#include "movement.h"
#include "scan.h"
#include "servo.h"
#include "adc.h"
#include "lcd.h"

volatile char uart_data = 0;
volatile char flag = 0;

// Lot of sensor flags so we use a 16 bit value to represent them
// We only use 6 bits
// 5   4   3  2  1  0
// CL CFL CFR CR BL BR
static uint16_t get_sensor_flags(MoveResult result) {
    uint16_t flags = 0;

    if (result.bumper == BUMPER_RIGHT || result.bumper == BUMPER_BOTH) {
        flags |= (1u << 0);
    }

    if (result.bumper == BUMPER_LEFT || result.bumper == BUMPER_BOTH){
        flags |= (1u << 1);
    }

    if (result.cliff_sensor == CLIFF_RIGHT_HOLE || result.cliff_sensor == CLIFF_RIGHT_WHITE) {
        flags |= (1u << 2);
    } else if (result.cliff_sensor == CLIFF_FRONT_RIGHT_HOLE || result.cliff_sensor == CLIFF_FRONT_RIGHT_WHITE) {
        flags |= (1u << 3);
    } else if (result.cliff_sensor == CLIFF_FRONT_LEFT_HOLE || result.cliff_sensor == CLIFF_FRONT_LEFT_WHITE) {
        flags |= (1u << 4);
    } else if (result.cliff_sensor == CLIFF_LEFT_HOLE || result.cliff_sensor == CLIFF_LEFT_WHITE) {
        flags |= (1u << 5);
    }

    return flags;
}

// Need to send how far we went
static void send_move_result(MoveResult result) {

    // If the move was not interrupted
    if (result.status == MOVE_COMPLETE) {
        uart_sendChar('k');
    } else { // If the bot bumped into something

        // There are 6 possible sensors that could have been triggered
        uint16_t flags = get_sensor_flags(result);
        // We want to send each byte individually
        // Easiest way is to point to first byte and increment by one byte each time
        uint8_t *distance_bytes = (uint8_t *)&result.distance_m;

        // GUI expects and l if the movement was interrupted
        uart_sendChar('l');
        int i;
        for (i = 0; i < 4; i++)
        {
            uart_sendChar((char)distance_bytes[i]);
        }
        // GUI expects 2 bytes to be send for the flags
        uart_sendChar((char)(flags & 0xFF));
        uart_sendChar((char)((flags >> 8) & 0xFF));
    }
}

// Helper function that makes main a little cleaner
static void send_scan_marker(char marker) {
    uart_sendChar(marker);
    uart_sendChar('\n');
}

// Most of the data being sent is being sent from here but some of the data is being sent from the movement file, heading is being sent to the
// GUI from the movement file
int main(void) {
    timer_init();
    lcd_init();
    uart_init(115200);

    adc_init();
    servo_init();

    oi_t *sensor_data = oi_alloc();
    oi_init(sensor_data);

    while (1) {
        char command = uart_receive();

        MoveResult result;

        if (command == 'w') {
            result = move_forward(sensor_data, 0.1f);
            send_move_result(result);
        } else if (command == 'W') {
            result = move_forward(sensor_data, 0.2f);
            send_move_result(result);
        } else if (command == 'a') {
            turn_left_degrees(sensor_data, 15);
            uart_sendChar('k');
        } else if (command == 'A') {
            turn_left_degrees(sensor_data, 30);
            uart_sendChar('k');
        } else if (command == 'd') {
            turn_right_degrees(sensor_data, 15);
            uart_sendChar('k');
        } else if (command == 'D') {
            turn_right_degrees(sensor_data, 30);
            uart_sendChar('k');
        } else if (command == 's') {
            // We don't need to send k if moving back because we can assume that we only move backward
            // when we know what is behind us
            move_back_distance(sensor_data, 0.1f);
        } else if (command == 'S') {
            move_back_distance(sensor_data, 0.2f);
        } else if (command == 'E') {
            // GUI expects scan command to start with X and end with Z
            send_scan_marker('X');
            // We will always be in manual mode
            scan(NULL, 'M');
            send_scan_marker('Z');
        }
    }
}
