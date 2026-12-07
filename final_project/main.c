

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

static uint16_t get_sensor_flags(MoveResult result)
{
    uint16_t flags = 0;

    if (result.bumper == BUMPER_RIGHT || result.bumper == BUMPER_BOTH)
    {
        flags |= (1u << 0);
    }

    if (result.bumper == BUMPER_LEFT || result.bumper == BUMPER_BOTH)
    {
        flags |= (1u << 1);
    }

    if (result.cliff_sensor == CLIFF_RIGHT_HOLE ||
        result.cliff_sensor == CLIFF_RIGHT_WHITE)
    {
        flags |= (1u << 2);
    }
    else if (result.cliff_sensor == CLIFF_FRONT_RIGHT_HOLE ||
             result.cliff_sensor == CLIFF_FRONT_RIGHT_WHITE)
    {
        flags |= (1u << 3);
    }
    else if (result.cliff_sensor == CLIFF_FRONT_LEFT_HOLE ||
             result.cliff_sensor == CLIFF_FRONT_LEFT_WHITE)
    {
        flags |= (1u << 4);
    }
    else if (result.cliff_sensor == CLIFF_LEFT_HOLE ||
             result.cliff_sensor == CLIFF_LEFT_WHITE)
    {
        flags |= (1u << 5);
    }

    return flags;
}

static void send_move_result(MoveResult result)
{
    if (result.status == MOVE_COMPLETE)
    {
        uart_sendChar('k');
    }
    else
    {
        uint16_t flags = get_sensor_flags(result);
        uint8_t *distance_bytes = (uint8_t *)&result.distance_m;

        uart_sendChar('l');
        int i;
        for (i = 0; i < 4; i++)
        {
            uart_sendChar((char)distance_bytes[i]);
        }

        uart_sendChar((char)(flags & 0xFF));
        uart_sendChar((char)((flags >> 8) & 0xFF));
    }
}

static void send_scan_marker(char marker)
{
    uart_sendChar(marker);
    uart_sendChar('\n');
}

int main(void)
{
    timer_init();
    lcd_init();
    uart_init(115200);

    adc_init();
    servo_init();

    oi_t *sensor_data = oi_alloc();
    oi_init(sensor_data);

    while (1)
    {
        char command = uart_receive();
        MoveResult result;

        if (command == 'w')
        {
            result = move_forward(sensor_data, 0.1f);
            send_move_result(result);
        }
        else if (command == 'W')
        {
            result = move_forward(sensor_data, 0.2f);
            send_move_result(result);
        }
        else if (command == 'a')
        {
            turn_left_degrees(sensor_data, 15);
            uart_sendChar('k');
        }
        else if (command == 'A')
        {
            turn_left_degrees(sensor_data, 30);
            uart_sendChar('k');
        }
        else if (command == 'd')
        {
            turn_right_degrees(sensor_data, 15);
            uart_sendChar('k');
        }
        else if (command == 'D')
        {
            turn_right_degrees(sensor_data, 30);
            uart_sendChar('k');
        }
        else if (command == 's')
        {
            move_back_distance(sensor_data, 0.1f);
        }
        else if (command == 'S')
        {
            move_back_distance(sensor_data, 0.2f);
        }
        else if (command == 'E')
        {
            send_scan_marker('X');
            scan(NULL, 'M');
            send_scan_marker('Z');
        }
    }
}
