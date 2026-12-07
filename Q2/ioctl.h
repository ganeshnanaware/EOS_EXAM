#ifndef COUNTER_IOCTL_H
#define COUNTER_IOCTL_H

#include <linux/ioctl.h>

#define COUNTER_MAGIC	'c'
#define COUNTER_SET	_IOW(COUNTER_MAGIC, 1, int)
#define COUNTER_GET	_IOR(COUNTER_MAGIC, 2, int)
#define COUNTER_RESET	_IO(COUNTER_MAGIC, 3)
#define COUNTER_MAX_NR	3

#endif
