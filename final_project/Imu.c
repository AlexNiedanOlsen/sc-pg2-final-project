#include "Imu.h"
#include "timer.h" 
#include <inc/tm4c123gh6pm.h>
int i;
// Internal I2C Helper Functions
static void i2c1_write(uint8_t addr, uint8_t reg, uint8_t data){
I2C1_MSA_R = (addr << 1) & 0xFE;
I2C1_MDR_R = reg; 
I2C1_MCS_R = 0x03; 
while (I2C1_MCS_R & 0x01); 


I2C1_MDR_R = data;
I2C1_MCS_R = 0x05; 
while (I2C1_MCS_R & 0x01);
}

static void i2c1_read_multiple(uint8_t addr, uint8_t reg, uint8_t *data, int count) {

I2C1_MSA_R = (addr << 1) & 0xFE;
I2C1_MDR_R = reg;
I2C1_MCS_R = 0x03; 
while (I2C1_MCS_R & 0x01);


I2C1_MSA_R = (addr << 1) | 0x01;

for (i = 0; i < count; i++) {
if (i == 0 && count == 1) {
I2C1_MCS_R = 0x07; 
} else if (i == 0) {
I2C1_MCS_R = 0x0B; 
} else if (i == count - 1) {
I2C1_MCS_R = 0x05; 
} else {
I2C1_MCS_R = 0x09; 
}

while (I2C1_MCS_R & 0x01); 
data[i] = I2C1_MDR_R; // Read byte
}
}

void Imu_init(void) {
//Initialize I2C1 
SYSCTL_RCGCI2C_R |= 0x02; // clock for I2C1
SYSCTL_RCGCGPIO_R |= 0x02; // clock for Port B
while ((SYSCTL_PRGPIO_R & 0x02) == 0); // Wait

GPIO_PORTB_AFSEL_R |= 0x0C; // Enable alternate functions 
GPIO_PORTB_ODR_R |= 0x08; // PB3 SDA
GPIO_PORTB_DEN_R |= 0x0C; // digital I/O 

// Configure PB2 and PB3
GPIO_PORTB_PCTL_R = (GPIO_PORTB_PCTL_R & 0xFFFF00FF) | 0x00003300;

I2C1_MCR_R = 0x10; // Initialize I2C function
I2C1_MTPR_R = 0x07; // Set 100kbps

// Imu Configuration
timer_waitMillis(100); 


i2c1_write(Imu_I2C_ADDR, 0x3D, 0x00);
timer_waitMillis(25);

// Set to Nine Degrees of Freedom Mode (0x0C)
i2c1_write(Imu_I2C_ADDR, 0x3D, 0x0C);
timer_waitMillis(25);
}

void Imu_read_euler(Imu_euler_t *euler_data) {
uint8_t buffer[6];

// Start reading 6 bytes from the Euler Heading LSB 
// 0x1A/0x1B Heading, 0x1C/0x1D Roll, 0x1E/0x1F Pitch
i2c1_read_multiple(Imu_I2C_ADDR, 0x1A, buffer, 6);

//devide by 16
int16_t raw_heading = (buffer[1] << 8) | buffer[0];
int16_t raw_roll = (buffer[3] << 8) | buffer[2];
int16_t raw_pitch = (buffer[5] << 8) | buffer[4];

euler_data->heading = raw_heading / 16.0f;
euler_data->roll = raw_roll / 16.0f;
euler_data->pitch = raw_pitch / 16.0f;
}
