#define pr_fmt(fmt) "%s - " fmt, __func__

#include <linux/gpio/driver.h>
#include <linux/i2c.h>
#include <linux/init.h>
#include <linux/mod_devicetable.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/slab.h>

#define DEVICE_NAME "mcp23008"

#define MCP23008_IODIR    0x00
#define MCP23008_IPOL     0x01
#define MCP23008_GPINTEN  0x02
#define MCP23008_DEFVAL   0x03
#define MCP23008_INTCON   0x04
#define MCP23008_IOCON    0x05
#define MCP23008_GPPU     0x06
#define MCP23008_INTF     0x07
#define MCP23008_INTCAP   0x08
#define MCP23008_GPIO     0x09
#define MCP23008_OLAT     0x0a


struct mcp23008_dev {
    struct i2c_client *client;
    struct gpio_chip gpio_chip;
    struct mutex i2c_lock;
};


static int mcp23008_get_multiple(struct gpio_chip *gc, unsigned long *mask, unsigned long *bits) {
    s32 ret;
    struct mcp23008_dev *device = (struct mcp23008_dev *)gpiochip_get_data(gc);

    mutex_lock(&device->i2c_lock);
    ret = i2c_smbus_read_byte_data(device->client, MCP23008_GPIO);
    mutex_unlock(&device->i2c_lock);

    if (ret < 0) {
        dev_err(&device->client->dev, "Failed to read from register 0x%02x: %d\n", MCP23008_GPIO, ret);
        return ret;
    }

    *bits = ((unsigned long)ret & *mask);
    return 0;
}


static int mcp23008_get(struct gpio_chip *gc, unsigned int offset) {
    s32 ret;
    unsigned long mask = 0, bits = 0;
    struct mcp23008_dev *device = (struct mcp23008_dev *)gpiochip_get_data(gc);

    mask = (1U << offset);
    ret = mcp23008_get_multiple(gc, &mask, &bits);
    if (ret < 0) {
        dev_err(&device->client->dev, "Failed to get value for offset %u: %d\n", offset, ret);
        return ret;
    }

    return (bits >> offset) & 0x1;
}


static int mcp23008_set_multiple(struct gpio_chip *gc, unsigned long *mask, unsigned long *bits) {
    s32 ret;
    struct mcp23008_dev *device = (struct mcp23008_dev *)gpiochip_get_data(gc);

    mutex_lock(&device->i2c_lock);
    ret = i2c_smbus_read_byte_data(device->client, MCP23008_OLAT);

    if (ret < 0) {
        mutex_unlock(&device->i2c_lock);
        dev_err(&device->client->dev, "Failed to read from register 0x%02x: %d\n", MCP23008_OLAT, ret);
        return ret;
    }

    u8 val = (u8)(((unsigned long)ret & ~(*mask)) | *bits);
    ret = i2c_smbus_write_byte_data(device->client, MCP23008_OLAT, val);
    if (ret < 0) {
        mutex_unlock(&device->i2c_lock);
        dev_err(&device->client->dev, "Failed to write to register 0x%02x: %d\n", MCP23008_OLAT, ret);
        return ret;
    }

    mutex_unlock(&device->i2c_lock);
    return 0;
}


static int mcp23008_set(struct gpio_chip *gc, unsigned int offset, int value) {
    unsigned long mask = 0, bits = 0;
    mask = 1U << offset;
    bits = (value << offset);
    return mcp23008_set_multiple(gc, &mask, &bits);
}


static int mcp23008_get_direction(struct gpio_chip *gc, unsigned int offset) {
    s32 ret;
    struct mcp23008_dev *device = (struct mcp23008_dev *)gpiochip_get_data(gc);

    mutex_lock(&device->i2c_lock);
    ret = i2c_smbus_read_byte_data(device->client, MCP23008_IODIR);
    mutex_unlock(&device->i2c_lock);

    if (ret < 0) {
        dev_err(&device->client->dev, "Failed to read from register 0x%02x: %d\n", MCP23008_IODIR, ret);
        return ret;
    }

    u8 val = (u8)ret;
    return ((val >> offset) & 0x1) ? GPIO_LINE_DIRECTION_IN : GPIO_LINE_DIRECTION_OUT;
}


static int mcp23008_direction_input(struct gpio_chip *gc, unsigned int offset) {
    s32 ret;
    struct mcp23008_dev *device = (struct mcp23008_dev *)gpiochip_get_data(gc);

    mutex_lock(&device->i2c_lock);
    ret = i2c_smbus_read_byte_data(device->client, MCP23008_IODIR);

    if (ret < 0) {
        mutex_unlock(&device->i2c_lock);
        dev_err(&device->client->dev, "Failed to read from register 0x%02x: %d\n", MCP23008_IODIR, ret);
        return ret;
    }

    u8 val = (u8)ret;
    val |= (1U << offset);

    ret = i2c_smbus_write_byte_data(device->client, MCP23008_IODIR, val);
    if (ret < 0) {
        mutex_unlock(&device->i2c_lock);
        dev_err(&device->client->dev, "Failed to write to register 0x%02x: %d\n", MCP23008_IODIR, ret);
        return ret;
    }

    mutex_unlock(&device->i2c_lock);
    return 0;
}


static int mcp23008_direction_output(struct gpio_chip *gc, unsigned int offset, int value) {
    s32 ret;
    struct mcp23008_dev *device = (struct mcp23008_dev *)gpiochip_get_data(gc);

    mutex_lock(&device->i2c_lock);
    ret = i2c_smbus_read_byte_data(device->client, MCP23008_IODIR);

    if (ret < 0) {
        mutex_unlock(&device->i2c_lock);
        dev_err(&device->client->dev, "Failed to read from register 0x%02x: %d\n", MCP23008_IODIR, ret);
        return ret;
    }

    u8 val = (u8)ret;
    val &= ~(1U << offset);

    ret = i2c_smbus_write_byte_data(device->client, MCP23008_IODIR, val);
    if (ret < 0) {
        mutex_unlock(&device->i2c_lock);
        dev_err(&device->client->dev, "Failed to write to register 0x%02x: %d\n", MCP23008_IODIR, ret);
        return ret;
    }

    mutex_unlock(&device->i2c_lock);
    return mcp23008_set(gc, offset, value);
}


static void mcp23008_setup_gpiochip(struct mcp23008_dev *device) {
    struct gpio_chip *gc = &device->gpio_chip;

    gc->direction_input = mcp23008_direction_input;
    gc->direction_output = mcp23008_direction_output;
    gc->get = mcp23008_get;
    gc->set = mcp23008_set;
    gc->get_direction = mcp23008_get_direction;
    gc->get_multiple = mcp23008_get_multiple;
    gc->set_multiple = mcp23008_set_multiple;
    gc->can_sleep = true;

    gc->base = -1;
    gc->ngpio = 8;
    gc->label = dev_name(&device->client->dev);
    gc->parent = &device->client->dev;
    gc->owner = THIS_MODULE;
}


/**
 * mcp23008_probe - Called when an I2C device matches this driver
 * @client: Pointer to the corresponding i2c_client struct
 */
static int mcp23008_probe(struct i2c_client *client)
{
    s32 ret;
    struct mcp23008_dev *device;

    dev_info(&client->dev, "Probing I2C device at address 0x%02x\n", client->addr);

    /* Verify that the underlying I2C adapter supports basic SMBus read operations */
    if (!i2c_check_functionality(client->adapter, I2C_FUNC_SMBUS_READ_BYTE_DATA)) {
        dev_err(&client->dev, "I2C adapter does not support required functionality\n");
        return -EIO;
    }

    /* Allocate private state container using managed kernel allocation (devm_*) */
    device = devm_kzalloc(&client->dev, sizeof(struct mcp23008_dev), GFP_KERNEL);
    if (!device)
        return -ENOMEM;

    device->client = client;
    i2c_set_clientdata(client, device);

    mcp23008_setup_gpiochip(device);

    mutex_init(&device->i2c_lock);

    /* Read from IO direction register */
    ret = i2c_smbus_read_byte_data(client, MCP23008_IODIR);
    if (ret < 0) {
        dev_err(&client->dev, "Failed to read from register 0x%02x: %d\n", MCP23008_IODIR, ret);
        return ret;
    }

    dev_info(&client->dev, "Successfully initialized device. Reg 0x%02x value: 0x%02x\n", MCP23008_IODIR, (u8)ret);

    return devm_gpiochip_add_data(&client->dev, &device->gpio_chip, device);
}


/**
 * mcp23008_remove - Called when the I2C device is unregistered or module is removed
 * @client: Pointer to the i2c_client struct
 */
static void mcp23008_remove(struct i2c_client *client)
{
    struct mcp23008_dev *device = i2c_get_clientdata(client);

    dev_info(&client->dev, "Removing I2C device from address 0x%02x\n", client->addr);
    
    /* Clean up routines (devm_ allocated structures are freed automatically) */
    (void)device; 
}


/* Device Tree matching table */
static const struct of_device_id mcp23008_match_table[] = {
    { .compatible = "org,mcp23008" },
    { }
};
MODULE_DEVICE_TABLE(of, mcp23008_match_table);


/* Legacy/Sysfs ID matching table */
static const struct i2c_device_id mcp23008_device_id_table[] = {
    { DEVICE_NAME, 0 },
    { }
};
MODULE_DEVICE_TABLE(i2c, mcp23008_device_id_table);


/* Driver Structure Definitions */
static struct i2c_driver mcp23008_i2c_driver = {
    .driver = {
        .name = DEVICE_NAME,
        .of_match_table = mcp23008_match_table,
    },
    .probe = mcp23008_probe,
    .remove = mcp23008_remove,
    .id_table = mcp23008_device_id_table,
};

/* Macro expanding into boilerplate module init and exit handling */
module_i2c_driver(mcp23008_i2c_driver);

/* Define driver metadata */
MODULE_LICENSE("GPL");
MODULE_AUTHOR("Jacob Zarnstorff");
MODULE_DESCRIPTION("A Linux Kernel Driver for a MCP23008 I2C GPIO Expander");
MODULE_VERSION("1.0");
