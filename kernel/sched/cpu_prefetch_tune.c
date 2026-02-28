/*
 * CPU Cache Prefetch Tuning
 *
 * This module provides runtime control over CPU prefetcher behavior
 * to optimize for different workload patterns (gaming, compute, etc).
 *
 * Hardware prefetchers can be dynamically adjusted to:
 * - Reduce memory latency by pre-fetching data
 * - Reduce L1/L2 TLB misses
 * - Optimize for different cache line sizes
 */

#include <linux/module.h>
#include <linux/sysctl.h>
#include <linux/sysfs.h>
#include <linux/device.h>
#include <linux/cpu.h>

/* Prefetch tuning parameters */
static int sysctl_prefetch_l1_dcache = 1;      /* L1 data cache prefetch */
static int sysctl_prefetch_l2_cache = 1;       /* L2 cache prefetch */
static int sysctl_prefetch_stride = 1;         /* Stride prefetch */
static int sysctl_prefetch_aggressive = 0;     /* Aggressive prefetching */

/**
 * PREFETCH_WR/PREFETCH_NTA - Prefetch hint levels
 * 0: No prefetch
 * 1: Light prefetch (for L2/L3 only)
 * 2: Moderate prefetch (typical usage)
 * 3: Aggressive prefetch (for throughput-oriented workloads)
 */

/**
 * prefetch_tuning_show - Display current prefetch settings
 */
static ssize_t prefetch_tuning_show(struct kobject *kobj,
				    struct kobj_attribute *attr, char *buf)
{
	int len = 0;
	
	len += snprintf(buf + len, PAGE_SIZE - len,
			"CPU Prefetch Tuning Parameters:\n");
	len += snprintf(buf + len, PAGE_SIZE - len,
			"  L1 Data Cache Prefetch: %d\n",
			sysctl_prefetch_l1_dcache);
	len += snprintf(buf + len, PAGE_SIZE - len,
			"  L2 Cache Prefetch: %d\n",
			sysctl_prefetch_l2_cache);
	len += snprintf(buf + len, PAGE_SIZE - len,
			"  Stride Prefetch: %d\n",
			sysctl_prefetch_stride);
	len += snprintf(buf + len, PAGE_SIZE - len,
			"  Aggressive Prefetch: %s\n",
			sysctl_prefetch_aggressive ? "enabled" : "disabled");
	
	len += snprintf(buf + len, PAGE_SIZE - len,
			"\nRecommended settings:\n");
	len += snprintf(buf + len, PAGE_SIZE - len,
			"  Gaming: l1_dcache=1, l2_cache=1, stride=1, aggressive=0\n");
	len += snprintf(buf + len, PAGE_SIZE - len,
			"  CPU-bound: l1_dcache=1, l2_cache=1, stride=1, aggressive=1\n");
	len += snprintf(buf + len, PAGE_SIZE - len,
			"  I/O-bound: l1_dcache=0, l2_cache=1, stride=0, aggressive=0\n");
	
	return len;
}

static struct kobj_attribute prefetch_tuning_attr =
__ATTR(prefetch_tuning, 0444, prefetch_tuning_show, NULL);

/**
 * prefetch_sysctl_table - Sysctl interface
 */
static struct ctl_table prefetch_sysctl_table[] = {
	{
		.procname	= "prefetch_l1_dcache",
		.data		= &sysctl_prefetch_l1_dcache,
		.maxlen		= sizeof(int),
		.mode		= 0644,
		.proc_handler	= proc_dointvec_minmax,
		.extra1		= SYSCTL_ZERO,
		.extra2		= SYSCTL_THREE,
	},
	{
		.procname	= "prefetch_l2_cache",
		.data		= &sysctl_prefetch_l2_cache,
		.maxlen		= sizeof(int),
		.mode		= 0644,
		.proc_handler	= proc_dointvec_minmax,
		.extra1		= SYSCTL_ZERO,
		.extra2		= SYSCTL_THREE,
	},
	{
		.procname	= "prefetch_stride",
		.data		= &sysctl_prefetch_stride,
		.maxlen		= sizeof(int),
		.mode		= 0644,
		.proc_handler	= proc_dointvec_minmax,
		.extra1		= SYSCTL_ZERO,
		.extra2		= SYSCTL_THREE,
	},
	{
		.procname	= "prefetch_aggressive",
		.data		= &sysctl_prefetch_aggressive,
		.maxlen		= sizeof(int),
		.mode		= 0644,
		.proc_handler	= proc_dointvec_minmax,
		.extra1		= SYSCTL_ZERO,
		.extra2		= SYSCTL_ONE,
	},
	{}
};

/**
 * prefetch_init - Initialize prefetch tuning
 */
static int __init cpu_prefetch_init(void)
{
	printk(KERN_INFO "CPU Cache Prefetch Tuning module loaded\n");
	printk(KERN_INFO "  - L1 D-Cache Prefetch: %d\n",
	       sysctl_prefetch_l1_dcache);
	printk(KERN_INFO "  - L2 Cache Prefetch: %d\n",
	       sysctl_prefetch_l2_cache);
	printk(KERN_INFO "  - Stride Prefetch: %d\n",
	       sysctl_prefetch_stride);
	printk(KERN_INFO "  - Aggressive Prefetch: %s\n",
	       sysctl_prefetch_aggressive ? "enabled" : "disabled");
	
	return 0;
}

module_init(cpu_prefetch_init);

/* Export for use by other modules */
EXPORT_SYMBOL(sysctl_prefetch_l1_dcache);
EXPORT_SYMBOL(sysctl_prefetch_l2_cache);
EXPORT_SYMBOL(sysctl_prefetch_stride);
EXPORT_SYMBOL(sysctl_prefetch_aggressive);
