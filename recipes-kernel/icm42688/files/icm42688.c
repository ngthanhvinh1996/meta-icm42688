// SPDX-License-Identifier: GPL-2.0-only
/*
 * icm42688.c - InvenSense ICM-42688 6-axis IMU I2C driver
 *
 * Copyright (C) 2026
 *
 * This driver uses the Regmap API for register access and
 * exposes sensor data via the Linux IIO subsystem.
 */

#include <linux/module.h>
#include <linux/i2c.h>
#include <linux/delay.h>
#include <linux/regmap.h>
#include <linux/pm.h>
#include <linux/iio/iio.h>
#include <linux/iio/sysfs.h>

#include "icm42688.h"

/* ----------------------------------------------------------------
 * Regmap configuration
 * ---------------------------------------------------------------- */

static const struct regmap_config icm42688_regmap_config = {
	.reg_bits  = 8,
	.val_bits  = 8,
	.max_register = ICM42688_REG_BANK_SEL,
};

/* ----------------------------------------------------------------
 * Hardware initialization
 * ---------------------------------------------------------------- */

static int icm42688_chip_init(struct icm42688_data *data)
{
	unsigned int who_am_i;
	int ret;

	/* Soft reset */
	ret = regmap_write(data->regmap, ICM42688_REG_DEVICE_CONFIG,
			   ICM42688_DEVICE_CONFIG_SOFT_RESET_EN);
	if (ret)
		return ret;

	msleep(10);

	/* Select register bank 0 */
	ret = regmap_write(data->regmap, ICM42688_REG_BANK_SEL,
			   ICM42688_BANK_SEL_0);
	if (ret)
		return ret;

	/* Verify chip identity */
	ret = regmap_read(data->regmap, ICM42688_REG_WHO_AM_I, &who_am_i);
	if (ret)
		return ret;

	if (who_am_i != ICM42688_WHO_AM_I_VAL) {
		dev_err(data->dev,
			"Unexpected WHO_AM_I: 0x%02x (expected 0x%02x)\n",
			who_am_i, ICM42688_WHO_AM_I_VAL);
		return -ENODEV;
	}

	dev_info(data->dev, "ICM-42688 detected (WHO_AM_I=0x%02x)\n",
		 who_am_i);

	/* Set clock source to PLL (auto-selects best available) */
	ret = regmap_write(data->regmap, ICM42688_REG_INTF_CONFIG1,
			   ICM42688_INTF_CONFIG1_CLK_SEL_PLL);
	if (ret)
		return ret;

	/* Enable Accel + Gyro in Low Noise mode */
	ret = regmap_write(data->regmap, ICM42688_REG_PWR_MGMT0,
			   ICM42688_PWR_ACCEL_MODE_LN |
			   ICM42688_PWR_GYRO_MODE_LN);
	if (ret)
		return ret;

	/* Datasheet: wait 200us after changing accel mode, 45ms for gyro startup */
	msleep(45);

	/* Configure Gyro: ±250 dps, 1 kHz ODR */
	ret = regmap_write(data->regmap, ICM42688_REG_GYRO_CONFIG0,
			   ICM42688_GYRO_FS_SEL_250DPS |
			   ICM42688_GYRO_ODR_1KHZ);
	if (ret)
		return ret;

	usleep_range(15000, 20000);

	/* Configure Accel: ±2g, 1 kHz ODR */
	ret = regmap_write(data->regmap, ICM42688_REG_ACCEL_CONFIG0,
			   ICM42688_ACCEL_FS_SEL_2G |
			   ICM42688_ACCEL_ODR_1KHZ);
	if (ret)
		return ret;

	usleep_range(15000, 20000);

	return 0;
}

/* ----------------------------------------------------------------
 * IIO channel definitions
 * ---------------------------------------------------------------- */

#define ICM42688_ACCEL_CHAN(_axis, _index, _addr_h)		\
{								\
	.type           = IIO_ACCEL,				\
	.modified       = 1,					\
	.channel2       = IIO_MOD_##_axis,			\
	.info_mask_separate  = BIT(IIO_CHAN_INFO_RAW),		\
	.info_mask_shared_by_type = BIT(IIO_CHAN_INFO_SCALE),	\
	.scan_index     = _index,				\
	.address        = _addr_h,				\
	.scan_type = {						\
		.sign       = 's',				\
		.realbits   = 16,				\
		.storagebits = 16,				\
		.endianness = IIO_BE,				\
	},							\
}

#define ICM42688_GYRO_CHAN(_axis, _index, _addr_h)		\
{								\
	.type           = IIO_ANGL_VEL,				\
	.modified       = 1,					\
	.channel2       = IIO_MOD_##_axis,			\
	.info_mask_separate  = BIT(IIO_CHAN_INFO_RAW),		\
	.info_mask_shared_by_type = BIT(IIO_CHAN_INFO_SCALE),	\
	.scan_index     = _index,				\
	.address        = _addr_h,				\
	.scan_type = {						\
		.sign       = 's',				\
		.realbits   = 16,				\
		.storagebits = 16,				\
		.endianness = IIO_BE,				\
	},							\
}

#define ICM42688_TEMP_CHAN(_index)				\
{								\
	.type           = IIO_TEMP,				\
	.info_mask_separate  = BIT(IIO_CHAN_INFO_RAW) |		\
			       BIT(IIO_CHAN_INFO_SCALE) |	\
			       BIT(IIO_CHAN_INFO_OFFSET),	\
	.scan_index     = _index,				\
	.address        = ICM42688_REG_TEMP_DATA1,		\
	.scan_type = {						\
		.sign       = 's',				\
		.realbits   = 16,				\
		.storagebits = 16,				\
		.endianness = IIO_BE,				\
	},							\
}

static const struct iio_chan_spec icm42688_channels[] = {
	ICM42688_ACCEL_CHAN(X, 0, ICM42688_REG_ACCEL_DATA_X1),
	ICM42688_ACCEL_CHAN(Y, 1, ICM42688_REG_ACCEL_DATA_Y1),
	ICM42688_ACCEL_CHAN(Z, 2, ICM42688_REG_ACCEL_DATA_Z1),
	ICM42688_GYRO_CHAN(X, 3, ICM42688_REG_GYRO_DATA_X1),
	ICM42688_GYRO_CHAN(Y, 4, ICM42688_REG_GYRO_DATA_Y1),
	ICM42688_GYRO_CHAN(Z, 5, ICM42688_REG_GYRO_DATA_Z1),
	ICM42688_TEMP_CHAN(6),
};

/* ----------------------------------------------------------------
 * IIO read/write callbacks
 * ---------------------------------------------------------------- */

static int icm42688_read_raw(struct iio_dev *indio_dev,
			     struct iio_chan_spec const *chan,
			     int *val, int *val2, long mask)
{
	struct icm42688_data *data = iio_priv(indio_dev);
	u8 buf[2];
	int ret;

	switch (mask) {
	case IIO_CHAN_INFO_RAW:
		mutex_lock(&data->lock);
		ret = regmap_bulk_read(data->regmap, chan->address,
				       buf, sizeof(buf));
		mutex_unlock(&data->lock);
		if (ret)
			return ret;

		/* Data is big-endian signed 16-bit */
		*val = (s16)((buf[0] << 8) | buf[1]);
		return IIO_VAL_INT;

	case IIO_CHAN_INFO_SCALE:
		switch (chan->type) {
		case IIO_ACCEL:
			/*
			 * ±2g: 16384 LSB/g
			 * IIO expects m/s^2, scale = (9.80665 / 16384)
			 *   = 0.000598 m/s^2 per LSB
			 */
			*val = 0;
			*val2 = ICM42688_ACCEL_SCALE_2G_UG;
			return IIO_VAL_INT_PLUS_MICRO;
		case IIO_ANGL_VEL:
			/*
			 * ±250 dps: 131.072 LSB/dps
			 * IIO expects rad/s, scale = (dps_per_lsb * pi/180)
			 *   ≈ 0.000133 rad/s per LSB
			 */
			*val = 0;
			*val2 = ICM42688_GYRO_SCALE_250DPS_UDPS;
			return IIO_VAL_INT_PLUS_MICRO;
		default:
			return -EINVAL;
		}

	case IIO_CHAN_INFO_OFFSET:
		if (chan->type == IIO_TEMP) {
			/*
			 * Temperature: T = (raw / 132.48) + 25
			 * IIO convention: value = (raw + offset) * scale
			 * offset = 25 * 132.48 = 3312
			 */
			*val = 3312;
			return IIO_VAL_INT;
		}
		return -EINVAL;

	default:
		return -EINVAL;
	}
}

static const struct iio_info icm42688_iio_info = {
	.read_raw = icm42688_read_raw,
};

/* ----------------------------------------------------------------
 * Power Management
 * ---------------------------------------------------------------- */

static int icm42688_set_power(struct icm42688_data *data, bool on)
{
	u8 val;

	if (on)
		val = ICM42688_PWR_ACCEL_MODE_LN |
		      ICM42688_PWR_GYRO_MODE_LN;
	else
		val = ICM42688_PWR_ACCEL_MODE_OFF |
		      ICM42688_PWR_GYRO_MODE_OFF;

	return regmap_write(data->regmap, ICM42688_REG_PWR_MGMT0, val);
}

static int icm42688_suspend(struct device *dev)
{
	struct iio_dev *indio_dev = dev_get_drvdata(dev);
	struct icm42688_data *data = iio_priv(indio_dev);

	return icm42688_set_power(data, false);
}

static int icm42688_resume(struct device *dev)
{
	struct iio_dev *indio_dev = dev_get_drvdata(dev);
	struct icm42688_data *data = iio_priv(indio_dev);
	int ret;

	ret = icm42688_set_power(data, true);
	if (ret)
		return ret;

	/* Wait for gyro startup after exiting sleep */
	msleep(45);

	return 0;
}

static SIMPLE_DEV_PM_OPS(icm42688_pm_ops,
			  icm42688_suspend, icm42688_resume);

/* ----------------------------------------------------------------
 * Probe & Remove
 * ---------------------------------------------------------------- */

static int icm42688_probe(struct i2c_client *client)
{
	struct iio_dev *indio_dev;
	struct icm42688_data *data;
	int ret;

	indio_dev = devm_iio_device_alloc(&client->dev, sizeof(*data));
	if (!indio_dev)
		return -ENOMEM;

	data = iio_priv(indio_dev);
	data->dev = &client->dev;
	mutex_init(&data->lock);

	data->regmap = devm_regmap_init_i2c(client, &icm42688_regmap_config);
	if (IS_ERR(data->regmap)) {
		dev_err(&client->dev, "Failed to initialize regmap\n");
		return PTR_ERR(data->regmap);
	}

	i2c_set_clientdata(client, indio_dev);

	ret = icm42688_chip_init(data);
	if (ret)
		return ret;

	indio_dev->name = "icm42688";
	indio_dev->info = &icm42688_iio_info;
	indio_dev->modes = INDIO_DIRECT_MODE;
	indio_dev->channels = icm42688_channels;
	indio_dev->num_channels = ARRAY_SIZE(icm42688_channels);

	ret = devm_iio_device_register(&client->dev, indio_dev);
	if (ret) {
		dev_err(&client->dev, "Failed to register IIO device: %d\n",
			ret);
		return ret;
	}

	dev_info(&client->dev, "ICM-42688 IIO driver registered\n");
	return 0;
}

static void icm42688_remove(struct i2c_client *client)
{
	struct iio_dev *indio_dev = i2c_get_clientdata(client);
	struct icm42688_data *data = iio_priv(indio_dev);

	/* Put sensor to sleep mode before removing */
	icm42688_set_power(data, false);

	dev_info(&client->dev, "ICM-42688 driver removed\n");
}

/* ----------------------------------------------------------------
 * Device matching
 * ---------------------------------------------------------------- */

static const struct of_device_id icm42688_of_match[] = {
	{ .compatible = "invensense,icm42688" },
	{ /* sentinel */ }
};
MODULE_DEVICE_TABLE(of, icm42688_of_match);

static const struct i2c_device_id icm42688_id[] = {
	{ "icm42688", 0 },
	{ /* sentinel */ }
};
MODULE_DEVICE_TABLE(i2c, icm42688_id);

/* ----------------------------------------------------------------
 * I2C driver structure
 * ---------------------------------------------------------------- */

static struct i2c_driver icm42688_driver = {
	.driver = {
		.name           = "icm42688",
		.of_match_table = icm42688_of_match,
		.pm             = &icm42688_pm_ops,
	},
	.probe    = icm42688_probe,
	.remove   = icm42688_remove,
	.id_table = icm42688_id,
};

module_i2c_driver(icm42688_driver);

MODULE_AUTHOR("Your Name <your.email@example.com>");
MODULE_DESCRIPTION("InvenSense ICM-42688 6-axis IMU I2C driver (IIO)");
MODULE_LICENSE("GPL");
