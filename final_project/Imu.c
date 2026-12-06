#include "imu.h"
#include "tm4c123gh6pm.h"
#include "Timer.h"

#define I2C_TIMEOUT 50000

// Internal I2C Helper Functions
static bool i2c1_wait_idle(void) {
    uint32_t timeout = I2C_TIMEOUT;
    while (I2C1_MCS_R & 0x01) { // wait until not busy
        if (--timeout == 0) {
            return false;
        }
    }
    if (I2C1_MCS_R & 0x02) { // check error
        I2C1_MCS_R = 0x04;   // send STOP
        return false;
    }
    return true;
}

void i2c1_init(void) {
    // Initialize I2C1
    SYSCTL_RCGCI2C_R |= 0x02;  // clock for I2C1
    SYSCTL_RCGCGPIO_R |= 0x03; // clock for Port A and B

    while ((SYSCTL_PRI2C_R & 0x02) == 0) {}  // Wait
    while ((SYSCTL_PRGPIO_R & 0x03) == 0) {} // Wait

    // Configure PA6 and PA7 for I2C1
    GPIO_PORTA_AFSEL_R |= 0xC0; // Enable alternate functions
    GPIO_PORTA_ODR_R |= 0x80;   // PA7 SDA
    GPIO_PORTA_DEN_R |= 0xC0;   // digital I/O
    GPIO_PORTA_PCTL_R = (GPIO_PORTA_PCTL_R & 0x00FFFFFF) | 0x33000000;

    // Configure PB6 (RSTN) and PB7 (ADDR)
    GPIO_PORTB_AFSEL_R &= ~0xC0;
    GPIO_PORTB_DIR_R |= 0xC0;
    GPIO_PORTB_DEN_R |= 0xC0;
    GPIO_PORTB_DATA_R &= ~0x80; // ADDR = 0x28
    GPIO_PORTB_DATA_R |= 0x40;  // Out of reset

    I2C1_MCR_R = 0x10;  // Initialize I2C function
    I2C1_MTPR_R = 0x07; // Set 100kbps
}

bool i2c1_write_byte(uint8_t slave_addr, uint8_t reg_addr, uint8_t data) {
    I2C1_MSA_R = (slave_addr << 1) & 0xFE;
    I2C1_MDR_R = reg_addr;
    I2C1_MCS_R = 0x03;
    if (!i2c1_wait_idle()) return false;

    I2C1_MDR_R = data;
    I2C1_MCS_R = 0x05;
    return i2c1_wait_idle();
}

bool i2c1_read_byte(uint8_t slave_addr, uint8_t reg_addr, uint8_t *data) {
    I2C1_MSA_R = (slave_addr << 1) & 0xFE;
    I2C1_MDR_R = reg_addr;
    I2C1_MCS_R = 0x03;
    if (!i2c1_wait_idle()) return false;

    I2C1_MSA_R = (slave_addr << 1) | 0x01;
    I2C1_MCS_R = 0x07;
    if (!i2c1_wait_idle()) return false;

    *data = (uint8_t)(I2C1_MDR_R & 0xFF); // Read byte
    return true;
}

bool i2c1_read_2bytes(uint8_t slave_addr, uint8_t reg_addr, uint8_t *lsb, uint8_t *msb) {
    I2C1_MSA_R = (slave_addr << 1) & 0xFE;
    I2C1_MDR_R = reg_addr;
    I2C1_MCS_R = 0x03;
    if (!i2c1_wait_idle()) return false;

    I2C1_MSA_R = (slave_addr << 1) | 0x01;
    I2C1_MCS_R = 0x0B;
    if (!i2c1_wait_idle()) return false;
    *lsb = (uint8_t)(I2C1_MDR_R & 0xFF); // Read LSB

    I2C1_MCS_R = 0x05;
    if (!i2c1_wait_idle()) return false;
    *msb = (uint8_t)(I2C1_MDR_R & 0xFF); // Read MSB

    return true;
}

uint8_t imu_get_chip_id(void) {
    uint8_t id = 0;
    if (!i2c1_read_byte(BNO055_ADDR, BNO055_CHIP_ID_ADDR, &id)) {
        return 0x00;
    }
    return id;
}

bool imu_init(void) {
    i2c1_init();

    // Reset IMU on PB6
    GPIO_PORTB_DATA_R &= ~0x40;
    timer_waitMillis(10);
    GPIO_PORTB_DATA_R |= 0x40;
    timer_waitMillis(650);

    // Check chip ID
    if (imu_get_chip_id() != BNO055_ID) {
        return false;
    }

    // Imu Configuration
    if (!i2c1_write_byte(BNO055_ADDR, BNO055_OPR_MODE_ADDR, BNO055_MODE_CONFIG)) return false;
    timer_waitMillis(25);

    // Normal power mode
    if (!i2c1_write_byte(BNO055_ADDR, BNO055_PWR_MODE_ADDR, 0x00)) return false;
    timer_waitMillis(10);

    // Set units to degrees, m/s^2, Celsius
    if (!i2c1_write_byte(BNO055_ADDR, BNO055_UNIT_SEL_ADDR, 0x00)) return false;
    timer_waitMillis(10);

    // Set to Nine Degrees of Freedom Mode
    if (!i2c1_write_byte(BNO055_ADDR, BNO055_OPR_MODE_ADDR, BNO055_MODE_NDOF)) return false;
    timer_waitMillis(25);

    return true;
}

float imu_get_heading(void) {
    uint8_t lsb = 0, msb = 0;
    if (!i2c1_read_2bytes(BNO055_ADDR, BNO055_EULER_H_LSB, &lsb, &msb)) {
        return -1.0f;
    }

    // divide by 16
    uint16_t raw_heading = (uint16_t)((msb << 8) | lsb);
    return raw_heading / 16.0f;
}
