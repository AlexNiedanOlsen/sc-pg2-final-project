/*
*object.h
*
*Created November 18, 2026
*Author: Kai Gus
*/

#ifndef OBJECT_H
#define OBJECT_H

typedef struct
{
    float distance;
    unsigned char angle;
    float width;

} object_data;
// Function declarations
void reset_object_memory(void);
void add_object_data(float distance, unsigned char angle, float width);
void send_scan_data(float scan_data[90]);
void send_object_data(void);
void send_movement_status(int hit_object, unsigned char extra_six_bits);
void send_distance_traveled(float distance);

#endif
