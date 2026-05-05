// SPDX-License-Identifier: GPL-2.0-only
/*
 * icm42688.h - InvenSense ICM-42688 IMU driver (I2C)
 *
 * Copyright (C) 2026
 *
 * Register definitions, data structures, and constants for the
 * ICM-42688 6-axis IMU sensor.
 */

#ifndef _ICM42688_H_
#define _ICM42688_H_

#include <linux/i2c.h>
#include <linux/regmap.h>
#include <linux/iio/iio.h>
#include <linux/mutex.h>

/* ----------------------------------------------------------------
 * I2C Address
 * ICM-42688 supports 2 addresses depending on the AD0 pin level:
 *   AD0 = LOW  -> 0x68
 *   AD0 = HIGH -> 0x69
 * ---------------------------------------------------------------- */
#define ICM42688_I2C_ADDR_LOW		0x68
#define ICM42688_I2C_ADDR_HIGH		0x69

/* ----------------------------------------------------------------
 * Register Map (Bank 0 - default)
 * ---------------------------------------------------------------- */

/* Device configuration */
#define ICM42688_REG_DEVICE_CONFIG	0x11

/* Sensor data output registers (big-endian, high byte first) */
#define ICM42688_REG_TEMP_DATA1		0x1D  /* Temperature [15:8] */
#define ICM42688_REG_TEMP_DATA0		0x1E  /* Temperature [7:0]  */

#define ICM42688_REG_ACCEL_DATA_X1	0x1F  /* Accel X [15:8] */
#define ICM42688_REG_ACCEL_DATA_X0	0x20  /* Accel X [7:0]  */
#define ICM42688_REG_ACCEL_DATA_Y1	0x21  /* Accel Y [15:8] */
#define ICM42688_REG_ACCEL_DATA_Y0	0x22  /* Accel Y [7:0]  */
#define ICM42688_REG_ACCEL_DATA_Z1	0x23  /* Accel Z [15:8] */
#define ICM42688_REG_ACCEL_DATA_Z0	0x24  /* Accel Z [7:0]  */

#define ICM42688_REG_GYRO_DATA_X1	0x25  /* Gyro X [15:8] */
#define ICM42688_REG_GYRO_DATA_X0	0x26  /* Gyro X [7:0]  */
#define ICM42688_REG_GYRO_DATA_Y1	0x27  /* Gyro Y [15:8] */
#define ICM42688_REG_GYRO_DATA_Y0	0x28  /* Gyro Y [7:0]  */
#define ICM42688_REG_GYRO_DATA_Z1	0x29  /* Gyro Z [15:8] */
#define ICM42688_REG_GYRO_DATA_Z0	0x2A  /* Gyro Z [7:0]  */

/* Interface & power configuration */
#define ICM42688_REG_INTF_CONFIG1	0x4D
#define ICM42688_REG_PWR_MGMT0		0x4E

/* Sensor configuration */
#define ICM42688_REG_GYRO_CONFIG0	0x4F
#define ICM42688_REG_ACCEL_CONFIG0	0x50

/* Identification */
#define ICM42688_REG_WHO_AM_I		0x75

/* Bank selection */
#define ICM42688_REG_BANK_SEL		0x76

/* ----------------------------------------------------------------
 * Register Values & Bit-field Definitions
 * ---------------------------------------------------------------- */

/* WHO_AM_I expected value */
#define ICM42688_WHO_AM_I_VAL		0x47

/* DEVICE_CONFIG (0x11) */
#define ICM42688_DEVICE_CONFIG_SOFT_RESET_EN	BIT(0)

/* INTF_CONFIG1 (0x4D) - Clock source selection [1:0] */
#define ICM42688_INTF_CONFIG1_CLK_SEL_RC	0x00  /* Internal RC oscillator */
#define ICM42688_INTF_CONFIG1_CLK_SEL_PLL	0x01  /* PLL or RC if not ready */

/* PWR_MGMT0 (0x4E) */
#define ICM42688_PWR_ACCEL_MODE_OFF		(0x00 << 0)
#define ICM42688_PWR_ACCEL_MODE_LP		(0x02 << 0)
#define ICM42688_PWR_ACCEL_MODE_LN		(0x03 << 0)
#define ICM42688_PWR_GYRO_MODE_OFF		(0x00 << 2)
#define ICM42688_PWR_GYRO_MODE_STANDBY		(0x01 << 2)
#define ICM42688_PWR_GYRO_MODE_LN		(0x03 << 2)

/* GYRO_CONFIG0 (0x4F) */
/* Full-scale select [7:5] */
#define ICM42688_GYRO_FS_SEL_2000DPS		(0x00 << 5)
#define ICM42688_GYRO_FS_SEL_1000DPS		(0x01 << 5)
#define ICM42688_GYRO_FS_SEL_500DPS		(0x02 << 5)
#define ICM42688_GYRO_FS_SEL_250DPS		(0x03 << 5)
#define ICM42688_GYRO_FS_SEL_125DPS		(0x04 << 5)
#define ICM42688_GYRO_FS_SEL_62_5DPS		(0x05 << 5)
#define ICM42688_GYRO_FS_SEL_31_25DPS		(0x06 << 5)
#define ICM42688_GYRO_FS_SEL_15_625DPS		(0x07 << 5)
/* ODR select [3:0] */
#define ICM42688_GYRO_ODR_32KHZ			0x01
#define ICM42688_GYRO_ODR_16KHZ			0x02
#define ICM42688_GYRO_ODR_8KHZ			0x03
#define ICM42688_GYRO_ODR_4KHZ			0x04
#define ICM42688_GYRO_ODR_2KHZ			0x05
#define ICM42688_GYRO_ODR_1KHZ			0x06
#define ICM42688_GYRO_ODR_200HZ			0x07
#define ICM42688_GYRO_ODR_100HZ			0x08
#define ICM42688_GYRO_ODR_50HZ			0x09
#define ICM42688_GYRO_ODR_25HZ			0x0A
#define ICM42688_GYRO_ODR_12_5HZ		0x0B
#define ICM42688_GYRO_ODR_500HZ			0x0F

/* ACCEL_CONFIG0 (0x50) */
/* Full-scale select [7:5] */
#define ICM42688_ACCEL_FS_SEL_16G		(0x00 << 5)
#define ICM42688_ACCEL_FS_SEL_8G		(0x01 << 5)
#define ICM42688_ACCEL_FS_SEL_4G		(0x02 << 5)
#define ICM42688_ACCEL_FS_SEL_2G		(0x03 << 5)
/* ODR select [3:0] */
#define ICM42688_ACCEL_ODR_32KHZ		0x01
#define ICM42688_ACCEL_ODR_16KHZ		0x02
#define ICM42688_ACCEL_ODR_8KHZ			0x03
#define ICM42688_ACCEL_ODR_4KHZ			0x04
#define ICM42688_ACCEL_ODR_2KHZ			0x05
#define ICM42688_ACCEL_ODR_1KHZ			0x06
#define ICM42688_ACCEL_ODR_200HZ		0x07
#define ICM42688_ACCEL_ODR_100HZ		0x08
#define ICM42688_ACCEL_ODR_50HZ			0x09
#define ICM42688_ACCEL_ODR_25HZ			0x0A
#define ICM42688_ACCEL_ODR_12_5HZ		0x0B
#define ICM42688_ACCEL_ODR_500HZ		0x0F

/* BANK_SEL (0x76) */
#define ICM42688_BANK_SEL_0			0x00
#define ICM42688_BANK_SEL_1			0x01
#define ICM42688_BANK_SEL_2			0x02
#define ICM42688_BANK_SEL_3			0x03
#define ICM42688_BANK_SEL_4			0x04

/* ----------------------------------------------------------------
 * Sensitivity scale factors (from datasheet)
 * Values are in LSB per unit; used to convert raw data.
 *
 * Temperature: T_degC = (TEMP_DATA / 132.48) + 25
 *   -> scale  = 1/132.48 ~ 0.007549 degC/LSB
 *   -> offset = 25 degC
 * ---------------------------------------------------------------- */

/* Accel sensitivity in micro-g per LSB (IIO uses micro units) */
#define ICM42688_ACCEL_SCALE_2G_UG	598
#define ICM42688_ACCEL_SCALE_4G_UG	1196
#define ICM42688_ACCEL_SCALE_8G_UG	2392
#define ICM42688_ACCEL_SCALE_16G_UG	4785

/* Gyro sensitivity in micro-dps per LSB */
#define ICM42688_GYRO_SCALE_250DPS_UDPS		7630
#define ICM42688_GYRO_SCALE_500DPS_UDPS		15259
#define ICM42688_GYRO_SCALE_1000DPS_UDPS	30518
#define ICM42688_GYRO_SCALE_2000DPS_UDPS	61035

/* ----------------------------------------------------------------
 * Data structures
 * ---------------------------------------------------------------- */
struct icm42688_data {
	struct device *dev;
	struct regmap *regmap;
	struct mutex lock;   /* Protects concurrent access to device */
};

#endif /* _ICM42688_H_ */
