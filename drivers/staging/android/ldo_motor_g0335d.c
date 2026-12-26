/*
 * ldo_motor_g0335d.c - timed_output vibrator driver for G0335D
 *
 * The G0335D motor is controlled by a GPIO-switched LDO enable line
 * (GPIO 119, "ldo_motorEnable"), not by the PMI8994 haptic block.
 * This driver registers a timed_output device named "vibrator", which
 * exposes /sys/class/timed_output/vibrator/enable used by the stock
 * Android vibrator HAL.
 */

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/slab.h>
#include <linux/gpio.h>
#include <linux/hrtimer.h>
#include <linux/spinlock.h>
#include <linux/time.h>

#include "timed_output.h"

#define LDO_MOTOR_GPIO		119
#define LDO_MOTOR_GPIO_LABEL	"ldo_motorEnable"
#define LDO_MOTOR_NAME		"vibrator"
#define LDO_MOTOR_MAX_TIMEOUT	60000

struct ldo_motor_data {
	struct timed_output_dev dev;
	struct hrtimer timer;
	spinlock_t lock;
	int gpio;
	int max_timeout;
};

static enum hrtimer_restart motor_timer_func(struct hrtimer *timer)
{
	struct ldo_motor_data *data =
		container_of(timer, struct ldo_motor_data, timer);

	gpio_set_value(data->gpio, 0);
	return HRTIMER_NORESTART;
}

static int motor_get_time(struct timed_output_dev *dev)
{
	struct ldo_motor_data *data =
		container_of(dev, struct ldo_motor_data, dev);
	struct timeval t;

	if (!hrtimer_active(&data->timer))
		return 0;

	t = ktime_to_timeval(hrtimer_get_remaining(&data->timer));
	return t.tv_sec * 1000 + t.tv_usec / 1000;
}

static void motor_enable(struct timed_output_dev *dev, int value)
{
	struct ldo_motor_data *data =
		container_of(dev, struct ldo_motor_data, dev);
	unsigned long flags;

	spin_lock_irqsave(&data->lock, flags);

	hrtimer_cancel(&data->timer);
	if (value > 0) {
		if (value > data->max_timeout)
			value = data->max_timeout;
		gpio_set_value(data->gpio, 1);
		hrtimer_start(&data->timer,
			ktime_set(value / 1000, (value % 1000) * 1000000),
			HRTIMER_MODE_REL);
	} else {
		gpio_set_value(data->gpio, 0);
	}

	spin_unlock_irqrestore(&data->lock, flags);
}

static int __init ldo_motor_init(void)
{
	struct ldo_motor_data *data;
	int ret;

	data = kzalloc(sizeof(*data), GFP_KERNEL);
	if (!data)
		return -ENOMEM;

	data->gpio = LDO_MOTOR_GPIO;
	data->max_timeout = LDO_MOTOR_MAX_TIMEOUT;

	ret = gpio_request(data->gpio, LDO_MOTOR_GPIO_LABEL);
	if (ret) {
		pr_err("ldo_motor: gpio %d request failed: %d\n",
			data->gpio, ret);
		kfree(data);
		return ret;
	}

	ret = gpio_direction_output(data->gpio, 0);
	if (ret) {
		pr_err("ldo_motor: gpio %d direction failed: %d\n",
			data->gpio, ret);
		gpio_free(data->gpio);
		kfree(data);
		return ret;
	}

	hrtimer_init(&data->timer, CLOCK_MONOTONIC, HRTIMER_MODE_REL);
	data->timer.function = motor_timer_func;
	spin_lock_init(&data->lock);

	data->dev.name = LDO_MOTOR_NAME;
	data->dev.get_time = motor_get_time;
	data->dev.enable = motor_enable;

	ret = timed_output_dev_register(&data->dev);
	if (ret) {
		pr_err("ldo_motor: timed_output register failed: %d\n", ret);
		gpio_free(data->gpio);
		kfree(data);
		return ret;
	}

	pr_info("ldo_motor: registered timed_output vibrator on gpio %d\n",
		data->gpio);
	return 0;
}
late_initcall(ldo_motor_init);
