#ifndef __I2C_GENERIC_H
#define __I2C_GENERIC_H
#include "mpu6050.h"
extern int i2c_generic_write_regs(struct i2c_device_info_t *dev, u8 reg, u8 *buf, u8 len);
extern int i2c_generic_read_regs(struct i2c_device_info_t *dev, u8 reg, void *val, int len);
extern u8 i2c_generic_read_reg(struct i2c_device_info_t *dev, u8 reg);
extern u8 i2c_generic_write_reg(struct i2c_device_info_t *dev, u8 reg, u8 data);
#endif