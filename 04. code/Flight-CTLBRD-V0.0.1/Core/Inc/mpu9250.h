/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : mpu9250.h
  * @brief          : MPU9250 9-axis IMU driver (SPI mode) for STM32F407
  ******************************************************************************
  */
/* USER CODE END Header */

#ifndef __MPU9250_H
#define __MPU9250_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

/* MPU9250 I2C address (used for AK8963 bypass) */
#define MPU9250_I2C_ADDR        0x68

/* WHO_AM_I expected value */
#define MPU9250_WHO_AM_I_VAL    0x71

/* ===== Register Map ===== */
#define MPU9250_REG_WHO_AM_I    0x75
#define MPU9250_REG_PWR_MGMT_1  0x6B
#define MPU9250_REG_PWR_MGMT_2  0x6C
#define MPU9250_REG_CONFIG      0x1A
#define MPU9250_REG_SMPLRT_DIV  0x19
#define MPU9250_REG_GYRO_CONFIG 0x1B
#define MPU9250_REG_ACCEL_CONFIG 0x1C
#define MPU9250_REG_INT_PIN_CFG 0x37
#define MPU9250_REG_INT_ENABLE  0x38
#define MPU9250_REG_INT_STATUS  0x3A
#define MPU9250_REG_ACCEL_XOUT_H 0x3B
#define MPU9250_REG_TEMP_OUT_H  0x41
#define MPU9250_REG_GYRO_XOUT_H 0x43

/* AK8963 (magnetometer) registers (via I2C bypass) */
#define AK8963_I2C_ADDR         0x0C
#define AK8963_WIA              0x00
#define AK8963_CNTL1            0x0A
#define AK8963_HXL              0x03

/* Gyroscope full-scale ranges */
typedef enum {
    GYRO_RANGE_250DPS  = 0,
    GYRO_RANGE_500DPS  = 1,
    GYRO_RANGE_1000DPS = 2,
    GYRO_RANGE_2000DPS = 3,
} gyro_range_t;

/* Accelerometer full-scale ranges */
typedef enum {
    ACCEL_RANGE_2G  = 0,
    ACCEL_RANGE_4G  = 1,
    ACCEL_RANGE_8G  = 2,
    ACCEL_RANGE_16G = 3,
} accel_range_t;

/* MPU9250 data output structure */
typedef struct {
    float accel_x;
    float accel_y;
    float accel_z;
    float gyro_x;
    float gyro_y;
    float gyro_z;
    float temperature;
    float mag_x;
    float mag_y;
    float mag_z;
} mpu9250_data_t;

/* MPU9250 handle structure */
typedef struct {
    SPI_HandleTypeDef *hspi;
    GPIO_TypeDef      *cs_port;
    uint16_t           cs_pin;
    gyro_range_t       gyro_range;
    accel_range_t      accel_range;
    float              gyro_scale;
    float              accel_scale;
} mpu9250_handle_t;

/* ===== API Functions ===== */

uint8_t mpu9250_init(mpu9250_handle_t *dev, SPI_HandleTypeDef *hspi,
                     GPIO_TypeDef *cs_port, uint16_t cs_pin);
uint8_t mpu9250_read_all(mpu9250_handle_t *dev, mpu9250_data_t *data);
void    mpu9250_set_gyro_range(mpu9250_handle_t *dev, gyro_range_t range);
void    mpu9250_set_accel_range(mpu9250_handle_t *dev, accel_range_t range);
uint8_t mpu9250_self_test(mpu9250_handle_t *dev);

/* Low-level SPI access */
uint8_t  mpu9250_read_byte(mpu9250_handle_t *dev, uint8_t reg);
void     mpu9250_read_bytes(mpu9250_handle_t *dev, uint8_t reg,
                            uint8_t *buf, uint8_t len);
void     mpu9250_write_byte(mpu9250_handle_t *dev, uint8_t reg, uint8_t val);

#ifdef __cplusplus
}
#endif

#endif /* __MPU9250_H */
