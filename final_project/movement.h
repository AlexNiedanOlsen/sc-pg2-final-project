/*
 * movement.h
 *
 *  Created on: Sep 1, 2026
 */

#ifndef MOVEMENT_H_
#define MOVEMENT_H_

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include "Timer.h"
#include <inc/tm4c123gh6pm.h>
#include "lcd.h"
#include "open_interface.h"

// Return the bumper that was hit
typedef enum {
    BUMPER_RIGHT,
    BUMPER_LEFT,
    BUMPER_BOTH,
    BUMPER_NONE
} Bumper;

// Return the cliff sensor and whether it detected a hole or white tape
typedef enum {
    CLIFF_RIGHT_HOLE,
    CLIFF_FRONT_RIGHT_HOLE,
    CLIFF_LEFT_HOLE,
    CLIFF_FRONT_LEFT_HOLE,
    CLIFF_RIGHT_WHITE,
    CLIFF_FRONT_RIGHT_WHITE,
    CLIFF_LEFT_WHITE,
    CLIFF_FRONT_LEFT_WHITE,
    CLIFF_NONE
} CliffSensor;

// Return the type of object that was hit
typedef enum {
    MOVE_COMPLETE,
    MOVE_HIT_OBJECT,
    MOVE_HIT_WHITE_BOUNDARY,
    MOVE_HIT_BLACK_HOLE
} MoveStatus;

// Need to return a lot of data so return struct from function
typedef struct {
    MoveStatus status;
    float distance_m;
    Bumper bumper;
    CliffSensor cliff_sensor;
} MoveResult;

MoveResult move_forward(oi_t *sensor_data, float distance_m);
void move_back_distance(oi_t *sensor_data, float distance_m);
void turn_left_degrees(oi_t *sensor_data, int degrees);
void turn_right_degrees(oi_t *sensor_data, int degrees);
float ramp_up(oi_t *sensor_data, float distance_m, int speed, MoveResult *result);
float ramp_down(oi_t *sensor_data, float distance_m, int speed, MoveResult *result);
Bumper detect_collision(oi_t *sensor_data);
CliffSensor detect_cliff(oi_t *sensor_data);
/*
void ramp_down_left(oi_t *sensor_data, float degrees, int speed);
void ramp_down_right(oi_t *sensor_data, float distance_m, int speed);
*/

#endif /* MOVEMENT_H_ */
