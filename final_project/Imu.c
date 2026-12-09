#include "imu.h"
#include <inc/tm4c123gh6pm.h>
#include "Timer.h"
#include <stdbool.h>

// BNO055 register addresse/mode
#define BNO055_EULER_H_LSB      0x1A
#define BNO055_UNIT_SEL_ADDR    0x3B
#define BNO055_OPR_MODE_ADDR    0x3D
#define BNO055_PWR_MODE_ADDR    0x3E
#define BNO055_MODE_CONFIG      0x00
#define BNO055_MODE_NDOF        0x0C
#define I2C_TIMEOUT             50000

// wait for I2C1 finish,false if times out or errors
static bool i2c1_wait_idle(void) {
    uint32_t timeout = I2C_TIMEOUT;
    while (I2C1_MCS_R & 0x01) {          // wait I2C is busy
        if (--timeout == 0) {
            return false;
        }
    }
    if (I2C1_MCS_R & 0x02) {             // check error bit
        I2C1_MCS_R = 0x04;               // send stop bit
        return false;
    }
    return true;
}

// write 1 byte to IMU reg
static bool i2c1_write_byte(uint8_t reg_addr, uint8_t data) {
    I2C1_MSA_R = (Imu_I2C_ADDR << 1) & 0xFE; // set slave addr & write mode
    I2C1_MDR_R = reg_addr;                   // load reg address
    I2C1_MCS_R = 0x03;                       // start & run
    if (!i2c1_wait_idle()) return false;

    I2C1_MDR_R = data;                       // load data 
    I2C1_MCS_R = 0x05;                       // run & stop
    return i2c1_wait_idle();
}

// read multiple bytes starting at reg_addr
static bool i2c1_read_bytes(uint8_t reg_addr, uint8_t *buf, uint8_t len) {
    if (len == 0) return false;

    // send register address to read from
    I2C1_MSA_R = (Imu_I2C_ADDR << 1) & 0xFE; // slave addr & write mode
    I2C1_MDR_R = reg_addr;                   // load reg add
    I2C1_MCS_R = 0x03;                       // start run
    if (!i2c1_wait_idle()) return false;

    // switch to read mode
    I2C1_MSA_R = (Imu_I2C_ADDR << 1) | 0x01; // slave addr & read mode

    if (len == 1) {
        I2C1_MCS_R = 0x07;                   // start run & stop
        if (!i2c1_wait_idle()) return false;
        buf[0] = (uint8_t)(I2C1_MDR_R & 0xFF);
        return true;
    }

    //first byte
    I2C1_MCS_R = 0x0B;                       // start run & ack
    if (!i2c1_wait_idle()) return false;
    buf[0] = (uint8_t)(I2C1_MDR_R & 0xFF);

    // middle bytes
    uint8_t i;
    for (i = 1; i < len - 1; i++) {
        I2C1_MCS_R = 0x09;                   // run & ack
        if (!i2c1_wait_idle()) return false;
        buf[i] = (uint8_t)(I2C1_MDR_R & 0xFF);
    }

    //last byte
    I2C1_MCS_R = 0x05;                       // run & stop NO ACK
    if (!i2c1_wait_idle()) return false;
    buf[len - 1] = (uint8_t)(I2C1_MDR_R & 0xFF);

    return true;
}

// init I2C1 & GPIO pins & BNO055
void Imu_init(void) {
    SYSCTL_RCGCI2C_R |= 0x02;            // enb clock for I2C1
    SYSCTL_RCGCGPIO_R |= 0x03;           // enb clock for A and B
    while ((SYSCTL_PRI2C_R & 0x02) == 0) {}  // wait for I2C1 ready
    while ((SYSCTL_PRGPIO_R & 0x03) == 0) {} // wait for Port A&B ready

    // setup SCL and SDA
    GPIO_PORTA_AFSEL_R |= 0xC0;          // alt func PA6 & PA7
    GPIO_PORTA_ODR_R |= 0x80;            // PA7/SDA to open drain
    GPIO_PORTA_DEN_R |= 0xC0;            // digital enb PA6 & PA7
    GPIO_PORTA_PCTL_R = (GPIO_PORTA_PCTL_R & 0x00FFFFFF) | 0x33000000; // PA6 & PA7 to I2C1

    // setup PB6 (reset) and PB7 (addr) as GPIO
    GPIO_PORTB_AFSEL_R &= ~0xC0;         // disable alt func on PB6 & PB7
    GPIO_PORTB_DIR_R |= 0xC0;            // PB6 & PB7 to output
    GPIO_PORTB_DEN_R |= 0xC0;            // digital enb PB6 & PB7
    GPIO_PORTB_DATA_R &= ~0x80;          // PB7 low
    GPIO_PORTB_DATA_R |= 0x40;           // PB6 high

    // setup I2C1
    I2C1_MCR_R = 0x10;                   // enb I2C1 master 
    I2C1_MTPR_R = 0x07;                  // set I2C 100 kbps

    // reset BNO055 and wait
    GPIO_PORTB_DATA_R &= ~0x40;          // reset low
    timer_waitMillis(10);
    GPIO_PORTB_DATA_R |= 0x40;           // reset high
    timer_waitMillis(650);               // wait for IMU

    // configure BNO055 into NDOF
    i2c1_write_byte(BNO055_OPR_MODE_ADDR, BNO055_MODE_CONFIG); //config mode
    timer_waitMillis(25);
    i2c1_write_byte(BNO055_PWR_MODE_ADDR, 0x00);               // normal power mode
    timer_waitMillis(10);
    i2c1_write_byte(BNO055_UNIT_SEL_ADDR, 0x00);               // degrees for unit
    timer_waitMillis(10);
    i2c1_write_byte(BNO055_OPR_MODE_ADDR, BNO055_MODE_NDOF);   // NDOF mode
    timer_waitMillis(25);
}

// read heading degrees
void Imu_read_euler(Imu_euler_t *euler_data) {
    uint8_t raw[2] = {0};

    if (!i2c1_read_bytes(BNO055_EULER_H_LSB, raw, 2)) { // read heading 2 bytes 
        return;
    }

    // combine LSB and MSB/16 for degrees
    uint16_t h = (uint16_t)((raw[1] << 8) | raw[0]);

    euler_data->heading = h / 16.0f; // angle
}
