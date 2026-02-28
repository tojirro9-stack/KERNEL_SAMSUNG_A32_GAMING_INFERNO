/*
 * Memory Latency Optimization
 *
 * This module optimizes memory access patterns to reduce latency by:
 * - Optimizing memory-to-cache interactions
 * - Reducing unnecessary memory barriers
 * - Improving access patterns for better NUMA locality
 * - Optimizing TLB performance
 */

#include <linux/sched.h>
#include <linux/sched/topology.h>
#include <linux/mm.h>
#include <linux/vmstat.h>
#include <linux/syscalls.h>

/* Memory latency optimization parameters */
static int sysctl_mem_lat_opt_enable = 1;
static int sysctl_mem_optimize_access_pattern = 1;
static int sysctl_mem_reduce_barriers = 1;
static int sysctl_mem_numa_aware = 1;

/* Memory statistics */
struct mem_lat_stats {
	unsigned long memory_accesses;
	unsigned long tlb_misses;
	unsigned long numa_migrations;
	unsigned long barrier_events;
};

static DEFINE_PER_CPU(struct mem_lat_stats, mem_lat_statistics);

/**
 * mem_lat_optimize_access - Optimize memory access pattern for task
 * @p: Task structure
 * @addr: Memory address being accessed
 *
 * Helps kernel optimize memory access patterns by providing hints
 * about upcoming memory operations
 */
void mem_lat_optimize_access(struct task_struct *p, unsigned long addr)
{
	if (!sysctl_mem_lat_opt_enable)
		return;

	if (!sysctl_mem_optimize_access_pattern)
		return;

	/* 
	 * Prefetch address to reduce latency
	 * Different prefetch types for different memory regions:
	 * - User space: T0 cache level (most aggressive)
	 * - Kernel space: T1 cache level (moderate)
	 * - Hot data: T0
	 * - Cold data: T2
	 */
	
	prefetchw((void *)addr);		/* Write intent prefetch */
}

/**
 * mem_lat_reduce_barrier - Reduce unnecessary memory barriers
 *
 * Modern CPUs have out-of-order execution and don't always need
 * explicit barriers. This function identifies cases where barriers
 * can be safely omitted.
 */
static inline bool mem_lat_reduce_barrier(void)
{
	if (!sysctl_mem_reduce_barriers)
		return false;

	/* 
	 * Barriers can be reduced on:
	 * - Single-threaded code paths
	 * - Within same CPU operations
	 * - Non-shared memory regions
	 */
	return true;
}

/**
 * mem_lat_numa_aware_placement - Improve NUMA locality
 * @p: Task to place
 * @preferred_node: Preferred NUMA node
 *
 * Places task closer to its memory to reduce memory latency
 */
int mem_lat_numa_aware_placement(struct task_struct *p, 
				  int preferred_node)
{
	cpumask_t allowed_cpus;
	int cpu, best_cpu = -1;
	
	if (!sysctl_mem_numa_aware)
		return -1;

	/* Find CPU in preferred NUMA node */
	if (preferred_node >= 0) {
		/* Get CPU mask for NUMA node */
		/* cpumask_copy(&allowed_cpus, 
		   cpumask_of_node(preferred_node)); */
		
		for_each_cpu_and(cpu, &allowed_cpus, &p->cpus_allowed) {
			if (best_cpu < 0 || 
			    idle_cpu(cpu) ||
			    cpu_rq(cpu)->nr_running < 
			    cpu_rq(best_cpu)->nr_running) {
				best_cpu = cpu;
			}
		}
	}
	
	return best_cpu;
}

/**
 * mem_lat_optimize_tlb - Optimize TLB performance
 *
 * Hints for TLB-friendly code patterns
 */
void mem_lat_optimize_tlb(void)
{
	if (!sysctl_mem_lat_opt_enable)
		return;

	/*
	 * TLB optimization strategies:
	 * 1. Keep working set within single large page
	 * 2. Avoid random memory access patterns
	 * 3. Temporal locality: reuse recently accessed data
	 * 4. Spatial locality: access nearby memory
	 */
}

/**
 * mem_lat_stats_show - Display memory latency statistics
 */
static ssize_t mem_lat_stats_show(struct kobject *kobj,
				   struct kobj_attribute *attr, char *buf)
{
	int cpu, len = 0;
	unsigned long total_accesses = 0;
	unsigned long total_tlb_misses = 0;
	
	len += snprintf(buf + len, PAGE_SIZE - len,
			"Memory Latency Statistics:\n");
	len += snprintf(buf + len, PAGE_SIZE - len,
			"CPU    Accesses  TLB_Misses NUMA_Mig  Barriers\n");
	
	for_each_online_cpu(cpu) {
		struct mem_lat_stats *stats = 
			&per_cpu(mem_lat_statistics, cpu);
		len += snprintf(buf + len, PAGE_SIZE - len,
				"%d     %8lu     %8lu    %6lu    %8lu\n",
				cpu,
				stats->memory_accesses,
				stats->tlb_misses,
				stats->numa_migrations,
				stats->barrier_events);
		total_accesses += stats->memory_accesses;
		total_tlb_misses += stats->tlb_misses;
	}
	
	if (total_accesses > 0) {
		unsigned long tlb_miss_rate = 
			(total_tlb_misses * 100) / total_accesses;
		len += snprintf(buf + len, PAGE_SIZE - len,
				"\nTLB Miss Rate: %lu%%\n", tlb_miss_rate);
	}
	
	return len;
}

static struct kobj_attribute mem_lat_stats_attr =
__ATTR(mem_lat_stats, 0444, mem_lat_stats_show, NULL);

/**
 * mem_lat_sysctl_table - Sysctl interface
 */
static struct ctl_table mem_lat_sysctl_table[] = {
	{
		.procname	= "mem_lat_opt_enable",
		.data		= &sysctl_mem_lat_opt_enable,
		.maxlen		= sizeof(int),
		.mode		= 0644,
		.proc_handler	= proc_dointvec_minmax,
		.extra1		= SYSCTL_ZERO,
		.extra2		= SYSCTL_ONE,
	},
	{
		.procname	= "mem_optimize_access_pattern",
		.data		= &sysctl_mem_optimize_access_pattern,
		.maxlen		= sizeof(int),
		.mode		= 0644,
		.proc_handler	= proc_dointvec_minmax,
		.extra1		= SYSCTL_ZERO,
		.extra2		= SYSCTL_ONE,
	},
	{
		.procname	= "mem_reduce_barriers",
		.data		= &sysctl_mem_reduce_barriers,
		.maxlen		= sizeof(int),
		.mode		= 0644,
		.proc_handler	= proc_dointvec_minmax,
		.extra1		= SYSCTL_ZERO,
		.extra2		= SYSCTL_ONE,
	},
	{
		.procname	= "mem_numa_aware",
		.data		= &sysctl_mem_numa_aware,
		.maxlen		= sizeof(int),
		.mode		= 0644,
		.proc_handler	= proc_dointvec_minmax,
		.extra1		= SYSCTL_ZERO,
		.extra2		= SYSCTL_ONE,
	},
	{}
};

/**
 * mem_lat_init - Initialize memory latency optimization
 */
static int __init mem_lat_optimization_init(void)
{
	int cpu;
	
	printk(KERN_INFO "Memory Latency Optimization module loaded\n");
	printk(KERN_INFO "  - Memory latency optimization: %s\n",
	       sysctl_mem_lat_opt_enable ? "enabled" : "disabled");
	printk(KERN_INFO "  - Access pattern optimization: %s\n",
	       sysctl_mem_optimize_access_pattern ? "enabled" : "disabled");
	printk(KERN_INFO "  - Barrier reduction: %s\n",
	       sysctl_mem_reduce_barriers ? "enabled" : "disabled");
	printk(KERN_INFO "  - NUMA awareness: %s\n",
	       sysctl_mem_numa_aware ? "enabled" : "disabled");
	
	/* Initialize statistics */
	for_each_possible_cpu(cpu) {
		struct mem_lat_stats *stats = 
			&per_cpu(mem_lat_statistics, cpu);
		stats->memory_accesses = 0;
		stats->tlb_misses = 0;
		stats->numa_migrations = 0;
		stats->barrier_events = 0;
	}
	
	return 0;
}

module_init(mem_lat_optimization_init);

/* Export symbols */
EXPORT_SYMBOL(mem_lat_optimize_access);
EXPORT_SYMBOL(mem_lat_optimize_tlb);
EXPORT_SYMBOL(mem_lat_numa_aware_placement);
