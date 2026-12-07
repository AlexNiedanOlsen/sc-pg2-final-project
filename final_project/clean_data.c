/*
 * clean_data.c
 *
 *  Created on: Sep 23, 2026
 *      Author: alex2168
 */

#include "Timer.h"
#include "lcd.h"
#include "scan.h"
#include "adc.h"
#include "ping.h"
#include "object.h"
#include "count_objects.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "uart_extra_help.h"
#include "servo.h"

#define SMALL_OBJ_THRESHOLD 8.5f  // < 8.5 cm = Small Object (mine), >= 8.5 cm = Large Object

// Helper to rescan the center of a detected object, compute width, and save to object.c
static void record_detected_object(int angle, int current_obj_width,
                                   float *smallest, int *smallest_angle, float *smallest_distance) {
    int center_angle = angle - (current_obj_width / 2);

    // Re-scan object center 5 times for accurate distance
    turn_to(center_angle);
    timer_waitMillis(250);
    float rescan_sum = 0.0f;
    int j;
    for (j = 0; j < 5; j++) {
        timer_waitMillis(50);
        // Swap scan_IR(center_angle) with ping_getDistance() if PING is calibrated
        rescan_sum += scan_IR(center_angle);
    }
    float refined_distance = rescan_sum / 5.0f;

    double radians = current_obj_width * (3.14159 / 180.0);
    float linear_width = 2.0f * refined_distance * sin(radians / 2.0);

    // Classify as small vs. large and save to object_memory
    bool is_small = (linear_width < SMALL_OBJ_THRESHOLD);
    add_object_data(refined_distance, (unsigned char)center_angle, linear_width);

    // Track smallest object for return value
    if (linear_width < *smallest) {
        *smallest = linear_width;
        *smallest_angle = center_angle;
        *smallest_distance = refined_distance;
    }

    // Print object classification over UART for debugging
    char obj_line[64];
    snprintf(obj_line, sizeof(obj_line), "%s Object -> Angle: %d, Dist: %.1f cm, Width: %.1f cm\n\r",
             is_small ? "SMALL" : "LARGE", center_angle, refined_distance, linear_width);
    for (j = 0; obj_line[j] != '\0'; j++) {
        uart_sendChar(obj_line[j]);
    }
}

int get_num_objects(int data[], float *smallest_distance) {
    reset_object_memory(); // Clear previous scan's objects before starting a new sweep

    int smallest_angle = -1;
    int angle = 0;
    int distance;
    float last_distance = -1;
    int current_obj_width = 0;
    int object_count = 0;
    int i = 0;
    int new_obj_flag = 0;
    float smallest = 10000.0f;

    while (angle <= 180) {
        distance = data[i];

        if (distance > 0 && distance < 60) {
            if (current_obj_width == 0) {
                current_obj_width = 2;
                last_distance = distance;
            } else {
                if (fabs(last_distance - distance) < 15) {
                    current_obj_width += 2;
                    last_distance = distance;
                } else {
                    new_obj_flag = 1;
                }
            }
        } else {
            if (current_obj_width > 0) {
                new_obj_flag = 1;
            }
        }

        if (new_obj_flag) {
            // Ignore single-point noise spikes (width <= 2 degrees)
            if (current_obj_width > 2) {
                object_count++;
                record_detected_object(angle, current_obj_width, &smallest, &smallest_angle, smallest_distance);
            }

            // Reset state cleanly for next object
            if (distance > 0 && distance < 60) {
                current_obj_width = 2;
                last_distance = distance;
            } else {
                current_obj_width = 0;
            }

            new_obj_flag = 0;
        }

        angle += 2;
        i++;
    }

    // Handle object cut off at the 180-degree boundary
    if (current_obj_width > 2) {
        object_count++;
        record_detected_object(angle, current_obj_width, &smallest, &smallest_angle, smallest_distance);
    }

    char line2[35] = "";
    snprintf(line2, sizeof(line2), "Total: %d | Smallest: %.1f\n\r",
             object_count, (object_count > 0) ? smallest : 0.0f);
    int j;
    for (j = 0; line2[j] != '\0'; j++) {
        uart_sendChar(line2[j]);
    }

    return smallest_angle;
}

static float THRESHOLD = 10;

void clean_data(int *sensor_data_array) {
    int i;

    for(i = 1; i < 90; i++) { // stops at 89 because no next next for i=90
        float last_point = sensor_data_array[i-1];
        float next_point = sensor_data_array[i+1];
        float next_next_point = sensor_data_array[i+2];
        if((fabs(sensor_data_array[i] - last_point) > THRESHOLD) && (fabs(sensor_data_array[i] - next_point) > THRESHOLD)) { // if one bad data point
            sensor_data_array[i] = last_point; // Didn't want to average last and next point
        } else if((fabs(sensor_data_array[i] - last_point) > THRESHOLD) && fabs(next_point - next_next_point) > THRESHOLD) { // if two bad data points in a row
            sensor_data_array[i] = last_point;
            next_point = next_next_point;
        } else{// do nothing
            sensor_data_array[i] = sensor_data_array[i];
        }




    }


}

