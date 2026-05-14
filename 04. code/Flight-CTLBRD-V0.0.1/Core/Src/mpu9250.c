/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : mpu9250.c
  * @brief          : MPU9250 9-axis IMU driver (SPI mode) for STM32F407
  ******************************************************************************
  */
/* USER CODE END Header */

#include "mpu9250.h"
#include <string.h>

/* ===== Gyroscope sensitivity (LSB per °/s) ===== */
static const float gyro_sensitivity[4] = {
    131.0f,   /* ±250 °/s */
    65.5f,    /* ±500 °/s */
    32.8f,    /* ±1000 °/s */
    16.4f     /* ±2000 °/s */
};

/* ===== Accelerometer sensitivity (LSB per g) ===== */
static const uint16_t accel_sensitivity[4] = {
    16384,  /* ±2g */
    8192,   /* ±4g */
    4096,   /* ±8g */
    2048    /* ±16g */
};

/* ===== Private: SPI CS control ===== */
static void cs_low(mpu9250_handle_t *dev)
{
    HAL_GPIO_WritePin(dev->cs_port, dev->cs_pin, GPIO_PIN_RESET);
}

static void cs_high(mpu9250_handle_t *dev)
{
    HAL_GPIO_WritePin(dev->cs_port, dev->cs_pin, GPIO_PIN_SET);
}

/* ===== Low-level SPI read/write ===== */

uint8_t mpu9250_read_byte(mpu9250_handle_t *dev, uint8_t reg)
{
    uint8_t tx_data = reg | 0x80;  /* Read: MSB = 1 */
    uint8_t rx_data = 0;

    cs_low(dev);
    HAL_SPI_TransmitReceive(dev->hspi, &tx_data, &rx_data, 1, HAL_MAX_DELAY);
    /* Dummy byte to receive data */
    HAL_SPI_TransmitReceive(dev->hspi, &tx_data, &rx_data, 1, HAL_MAX_DELAY);
    cs_high(dev);

    return rx_data;
}

void mpu9250_read_bytes(mpu9250_handle_t *dev, uint8_t reg,
                        uint8_t *buf, uint8_t len)
{
    uint8_t tx_data = reg | 0x80;
    uint8_t rx_dummy = 0;

    cs_low(dev);
    HAL_SPI_TransmitReceive(dev->hspi, &tx_data, &rx_dummy, 1, HAL_MAX_DELAY);
    HAL_SPI_Receive(dev->hspi, buf, len, HAL_MAX_DELAY);
    cs_high(dev);
}

void mpu9250_write_byte(mpu9250_handle_t *dev, uint8_t reg, uint8_t val)
{
    uint8_t tx_data = reg & 0x7F;  /* Write: MSB = 0 */
    uint8_t rx_dummy = 0;

    cs_low(dev);
    HAL_SPI_TransmitReceive(dev->hspi, &tx_data, &rx_dummy, 1, HAL_MAX_DELAY);
    HAL_SPI_TransmitReceive(dev->hspi, &val, &rx_dummy, 1, HAL_MAX_DELAY);
    cs_high(dev);
}

/* ===== High-level API ===== */

uint8_t mpu9250_init(mpu9250_handle_t *dev, SPI_HandleTypeDef *hspi,
                     GPIO_TypeDef *cs_port, uint16_t cs_pin)
{
    uint8_t who_am_i;

    /* Store handle params */
    memset(dev, 0, sizeof(mpu9250_handle_t));
    dev->hspi    = hspi;
    dev->cs_port = cs_port;
    dev->cs_pin  = cs_pin;

    /* Default ranges */
    dev->gyro_range  = GYRO_RANGE_500DPS;
    dev->accel_range = ACCEL_RANGE_4G;
    dev->gyro_scale  = gyro_sensitivity[GYRO_RANGE_500DPS];
    dev->accel_scale = (float)accel_sensitivity[ACCEL_RANGE_4G];

    /* CS high (inactive) by default */
    cs_high(dev);

    HAL_Delay(100);  /* Wait for MPU9250 internal regulator to settle */

    /* Verify device */
    who_am_i = mpu9250_read_byte(dev, MPU9250_REG_WHO_AM_I);
    if (who_am_i != MPU9250_WHO_AM_I_VAL) {
        return 1;  /* Device not found */
    }

    /* Reset */
    mpu9250_write_byte(dev, MPU9250_REG_PWR_MGMT_1, 0x80);
    HAL_Delay(100);

    /* Wake up and set clock source to PLL with X-axis gyro reference */
    mpu9250_write_byte(dev, MPU9250_REG_PWR_MGMT_1, 0x01);
    HAL_Delay(10);

    /* Configure gyroscope range */
    mpu9250_set_gyro_range(dev, dev->gyro_range);

    /* Configure accelerometer range */
    mpu9250_set_accel_range(dev, dev->accel_range);

    /* Configure DLPF: BW 41Hz */
    mpu9250_write_byte(dev, MPU9250_REG_CONFIG, 0x03);

    /* Set sample rate divider: 1kHz / (1+4) = 200Hz */
    mpu9250_write_byte(dev, MPU9250_REG_SMPLRT_DIV, 0x04);

    /* Enable data-ready interrupt */
    mpu9250_write_byte(dev, MPU9250_REG_INT_ENABLE, 0x01);

    return 0;  /* Success */
}

void mpu9250_set_gyro_range(mpu9250_handle_t *dev, gyro_range_t range)
{
    uint8_t config_val = (uint8_t)(range << 3);

    mpu9250_write_byte(dev, MPU9250_REG_GYRO_CONFIG, config_val);
    dev->gyro_range = range;
    dev->gyro_scale = gyro_sensitivity[range];
}

void mpu9250_set_accel_range(mpu9250_handle_t *dev, accel_range_t range)
{
    uint8_t config_val = (uint8_t)(range << 3);

    mpu9250_write_byte(dev, MPU9250_REG_ACCEL_CONFIG, config_val);
    dev->accel_range = range;
    dev->accel_scale = (float)accel_sensitivity[range];
}

uint8_t mpu9250_read_all(mpu9250_handle_t *dev, mpu9250_data_t *data)
{
    uint8_t raw[14];
    int16_t ax, ay, az, tmp;
    int16_t gx, gy, gz;

    /* Burst read accel (6) + temperature (2) + gyro (6) = 14 bytes */
    mpu9250_read_bytes(dev, MPU9250_REG_ACCEL_XOUT_H, raw, 14);

    ax = (int16_t)((raw[0] << 8) | raw[1]);
    ay = (int16_t)((raw[2] << 8) | raw[3]);
    az = (int16_t)((raw[4] << 8) | raw[5]);
    tmp = (int16_t)((raw[6] << 8) | raw[7]);
    gx = (int16_t)((raw[8] << 8) | raw[9]);
    gy = (int16_t)((raw[10] << 8) | raw[11]);
    gz = (int16_t)((raw[12] << 8) | raw[13]);

    /* Convert to physical units */
    data->accel_x = (float)ax / dev->accel_scale;
    data->accel_y = (float)ay / dev->accel_scale;
    data->accel_z = (float)az / dev->accel_scale;

    data->gyro_x = (float)gx / dev->gyro_scale;
    data->gyro_y = (float)gy / dev->gyro_scale;
    data->gyro_z = (float)gz / dev->gyro_scale;

    /* Temperature: T°C = (TEMP_OUT / 333.87) + 21.0 */
    data->temperature = ((float)tmp / 333.87f) + 21.0f;

    data->mag_x = 0.0f;  /* Magnetometer reads require AK8963 access */
    data->mag_y = 0.0f;
    data->mag_z = 0.0f;

    return 0;
}

uint8_t mpu9250_self_test(mpu9250_handle_t *dev)
{
    uint8_t who_am_i;

    who_am_i = mpu9250_read_byte(dev, MPU9250_REG_WHO_AM_I);
    return (who_am_i == MPU9250_WHO_AM_I_VAL) ? 0 : 1;
}
