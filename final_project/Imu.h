#include <stdint.h>

// I2C addr for IMU from CyBOT
#define Imu_I2C_ADDR 0x28

//hold heading
typedef struct {
    float heading; // 0-360 deg
} Imu_euler_t;

// init I2C and IMU
void Imu_init(void);

// read heading
void Imu_read_euler(Imu_euler_t *euler_data);
