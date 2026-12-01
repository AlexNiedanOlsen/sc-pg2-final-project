#ifndef Imu_H_
#define Imu_H_

#include <stdint.h>

// I2C Address for the Imu on the CyBOT
#define Imu_I2C_ADDR 0x28

// Structure to hold Euler angles
typedef struct {
float heading; // Yaw (0 to 360 degrees)
float roll; // (-90 to 90 degrees)
float pitch; // (-180 to 180 degrees)
} Imu_euler_t;

// Initialize the I2C interface and configure the Imu IMU
void Imu_init(void);

// Read the current Euler angles from the IMU
void Imu_read_euler(Imu_euler_t *euler_data);



