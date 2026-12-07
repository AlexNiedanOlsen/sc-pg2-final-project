/*
 * scan.c
 *
 * Created on: Oct 13, 2026
 * Author: alex2168
 */

#include "scan.h"
#include "timer.h"
#include "uart_extra_help.h"
#include "clean_data.h"
#include "count_objects.h"
#include "object.h"
#include "adc.h"
#include "ping.h"
#include "servo.h"

#include <math.h>
#include <stdio.h>

#define SCAN_READING_COUNT 91

// Used by clean_data()
int sensor_data_array[SCAN_READING_COUNT] = {
    150, 150, 150, 150, 150, 150, 150, 150, 150, 150, 150, 150, 150, 150,
    30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30,
    30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30,
    150, 150, 150, 150, 150, 150, 150, 150, 150, 150, 150, 150, 150, 150, 150,
    160, 170, 170, 170, 170, 170, 170, 170, 170, 170, 170, 170, 170, 170, 170,
    190, 60, 60, 60, 60, 60, 60, 60, 60, 60, 60, 60, 60, 60, 60
};

int scan(float *smallest_distance, char mode)
{
    int i;
    int j;
    int smallest_angle = 0;

    // Give the servo time to reach 0 degrees.
    turn_to(0);
    timer_waitMillis(1000);

    // Collect readings from 0 through 180 degrees, every 2 degrees.
    for (i = 0; i <= 180; i += 2) {
        int distance;

        timer_waitMillis(10);
        turn_to(i);

        distance = scan_IR(i);
        sensor_data_array[i / 2] = distance;

        timer_waitMillis(100);
    }

    clean_data(sensor_data_array);

    if (mode == 'M') {
        // Send each cleaned distance in centimeters, one per line.
        for (i = 0; i <= 180; i += 2) {
            char line[20];

            snprintf(line, sizeof(line), "%d\r\n", sensor_data_array[i / 2]);

            for (j = 0; line[j] != '\0'; j++) {
                uart_sendChar(line[j]);
            }
        }

        // Detect objects from the readings already collected, then send them.
        {
            float smallest_distance = 0.0f;

            get_num_objects(sensor_data_array, &smallest_distance);
            send_object_data();
        }
    }
    else if (mode == 'T') {
        smallest_angle = get_num_objects(sensor_data_array, smallest_distance);
    }

    return smallest_angle;
}

int scan_IR(int angle)
{
    int z;
    int j;
    int k;
    float values[5];
    float sorted[5];
    float value;
    float IR_scaled;
    float average;
    float temp;

    // Take five readings at this angle.
    for (z = 0; z < 5; z++) {
        turn_to(angle);
        value = adc_read();

        if (value < 1460) {
            IR_scaled = 0.00006067f * pow(value, 2.0)
                      - 0.21196f * value + 208.041f;
        } else {
            IR_scaled = 112.8276f * pow(M_E, -0.00108f * value)
                      + 3.831f;
        }

        values[z] = IR_scaled;
        sorted[z] = IR_scaled;
    }

    // Sort the five readings from smallest to largest.
    for (j = 0; j < 4; j++) {
        for (k = j + 1; k < 5; k++) {
            if (sorted[k] < sorted[j]) {
                temp = sorted[j];
                sorted[j] = sorted[k];
                sorted[k] = temp;
            }
        }
    }

    // Average the middle three readings, excluding the highest and lowest.
    average = (sorted[1] + sorted[2] + sorted[3]) / 3.0f;

    if (average < 10.0f) {
        average += 2.0f;
    }

    if (average > 37.0f) {
        average -= 1.0f;
    }

    return (int)average;
}