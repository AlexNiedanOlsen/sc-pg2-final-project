#include "imu.h"
#include <inc/tm4c123gh6pm.h>
#include "Timer.h"
#include <stdbool.h>

// BNO055 register addresses and modes
#define BNO055_EULER_H_LSB      0x1A
#define BNO055_UNIT_SEL_ADDR    0x3B
#define BNO055_OPR_MODE_ADDR    0x3D
#define BNO055_PWR_MODE_ADDR    0x3E
#define BNO055_MODE_CONFIG      0x00
#define BNO055_MODE_NDOF        0x0C
#define I2C_TIMEOUT             50000

// Wait for I2C1 master to finish with timeout protection
static bool i2c1_wait_idle(void) {
    uint32_t timeout = I2C_TIMEOUT;
    while (I2C1_MCS_R & 0x01) {
        if (--timeout == 0) {
            return false;
        }
    }
    if (I2C1_MCS_R & 0x02) {
        I2C1_MCS_R = 0x04;
        return false;
    }
    return true;
}

// Write a single byte to a BNO055 register
static bool i2c1_write_byte(uint8_t reg_addr, uint8_t data) {
    I2C1_MSA_R = (Imu_I2C_ADDR << 1) & 0xFE;
    I2C1_MDR_R = reg_addr;
    I2C1_MCS_R = 0x03;
    if (!i2c1_wait_idle()) return false;

    I2C1_MDR_R = data;
    I2C1_MCS_R = 0x05;
    return i2c1_wait_idle();
}

// Read multiple consecutive bytes from the BNO055
static bool i2c1_read_bytes(uint8_t reg_addr, uint8_t *buf, uint8_t len) {
    if (len == 0) return false;

    I2C1_MSA_R = (Imu_I2C_ADDR << 1) & 0xFE;
    I2C1_MDR_R = reg_addr;
    I2C1_MCS_R = 0x03;
    if (!i2c1_wait_idle()) return false;

    I2C1_MSA_R = (Imu_I2C_ADDR << 1) | 0x01;

    if (len == 1) {
        I2C1_MCS_R = 0x07;
        if (!i2c1_wait_idle()) return false;
        buf[0] = (uint8_t)(I2C1_MDR_R & 0xFF);
        return true;
    }

    I2C1_MCS_R = 0x0B;
    if (!i2c1_wait_idle()) return false;
    buf[0] = (uint8_t)(I2C1_MDR_R & 0xFF);

    uint8_t i;
    for (i = 1; i < len - 1; i++) {
        I2C1_MCS_R = 0x09;
        if (!i2c1_wait_idle()) return false;
        buf[i] = (uint8_t)(I2C1_MDR_R & 0xFF);
    }

    I2C1_MCS_R = 0x05;
    if (!i2c1_wait_idle()) return false;
    buf[len - 1] = (uint8_t)(I2C1_MDR_R & 0xFF);

    return true;
}

// Initialize I2C1 on PA6/PA7, control pins on PB6/PB7, and configure the BNO055
void Imu_init(void) {
    SYSCTL_RCGCI2C_R |= 0x02;
    SYSCTL_RCGCGPIO_R |= 0x03;
    while ((SYSCTL_PRI2C_R & 0x02) == 0) {}
    while ((SYSCTL_PRGPIO_R & 0x03) == 0) {}

    // Configure PA6 (SCL1) and PA7 (SDA1)
    GPIO_PORTA_AFSEL_R |= 0xC0;
    GPIO_PORTA_ODR_R |= 0x80;
    GPIO_PORTA_DEN_R |= 0xC0;
    GPIO_PORTA_PCTL_R = (GPIO_PORTA_PCTL_R & 0x00FFFFFF) | 0x33000000;

    // Configure PB6 (RSTN) and PB7 (ADDR)
    GPIO_PORTB_AFSEL_R &= ~0xC0;
    GPIO_PORTB_DIR_R |= 0xC0;
    GPIO_PORTB_DEN_R |= 0xC0;
    GPIO_PORTB_DATA_R &= ~0x80;
    GPIO_PORTB_DATA_R |= 0x40;

    // Enable I2C1 master at 100 kbps
    I2C1_MCR_R = 0x10;
    I2C1_MTPR_R = 0x07;

    // Reset and wait for BNO055 boot
    GPIO_PORTB_DATA_R &= ~0x40;
    timer_waitMillis(10);
    GPIO_PORTB_DATA_R |= 0x40;
    timer_waitMillis(650);

    // Configure BNO055 into NDOF mode
    i2c1_write_byte(BNO055_OPR_MODE_ADDR, BNO055_MODE_CONFIG);
    timer_waitMillis(25);
    i2c1_write_byte(BNO055_PWR_MODE_ADDR, 0x00);
    timer_waitMillis(10);
    i2c1_write_byte(BNO055_UNIT_SEL_ADDR, 0x00);
    timer_waitMillis(10);
    i2c1_write_byte(BNO055_OPR_MODE_ADDR, BNO055_MODE_NDOF);
    timer_waitMillis(25);
}

// Read current Euler angles (heading, roll, pitch) in degrees
void Imu_read_euler(Imu_euler_t *euler_data) {
    uint8_t raw[6] = {0};

    if (!i2c1_read_bytes(BNO055_EULER_H_LSB, raw, 6)) {
        return;
    }

    uint16_t h = (uint16_t)((raw[1] << 8) | raw[0]);
    int16_t  r = (int16_t)((raw[3] << 8) | raw[2]);
    int16_t  p = (int16_t)((raw[5] << 8) | raw[4]);

    euler_data->heading = h / 16.0f;
    euler_data->roll    = r / 16.0f;
    euler_data->pitch   = p / 16.0f;
}
