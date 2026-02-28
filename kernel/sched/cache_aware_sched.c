/*
 * Cache-Aware Scheduler Optimizations
 * 
 * This module implements cache-aware scheduling optimizations to improve
 * CPU performance by reducing cache misses and invalidations through:
 * - Cache affinity aware task placement
 * - Reduced task migration between cores
 * - Cluster-aware scheduling for multi-cluster systems
 * - Memory latency optimizations
 *
 * Copyright (C) 2026 Cache Optimization
 */

#include <linux/sched.h>
#include <linux/sched/topology.h>
#include <linux/cpumask.h>
#include <linux/sysctl.h>
#include <linux/module.h>

#include "sched.h"

/* Cache-aware scheduling tuning parameters */
static int sysctl_sched_cache_aware_placement = 1;
static int sysctl_sched_reduce_task_migration = 1;
static int sysctl_sched_cache_affinity_weight = 50;
static int sysctl_sched_cluster_aware = 1;

/* Cache statistics tracking */
struct cache_stats {
	unsigned long cache_hits;
	unsigned long cache_misses;
	unsigned long task_migrations;
	unsigned long migration_cost;
};

static DEFINE_PER_CPU(struct cache_stats, cache_statistics);

/**
 * ca_find_cache_affine_cpu - Find a CPU in the same cache domain
 * @task: The task to place
 * @prev_cpu: The CPU where task ran previously
 * 
 * Returns: CPU ID with best cache affinity within same cache domain
 */
static int ca_find_cache_affine_cpu(struct task_struct *p, int prev_cpu)
{
	struct sched_domain *sd;
	int target_cpu = prev_cpu;
	int cpu;
	
	if (!sysctl_sched_cache_aware_placement)
		return prev_cpu;

	/* Try to keep task on previous CPU or same L2/L3 cache domain */
	rcu_read_lock();
	
	sd = rcu_dereference(per_cpu(sd_llc, prev_cpu));
	if (sd) {
		for_each_cpu_and(cpu, sched_domain_span(sd), 
				  &p->cpus_allowed) {
			if (cpu_rq(cpu)->nr_running == 0) {
				target_cpu = cpu;
				break;
			}
			if (cpu_rq(cpu)->nr_running < 
			    cpu_rq(target_cpu)->nr_running) {
				target_cpu = cpu;
			}
		}
	}
	
	rcu_read_unlock();
	return target_cpu;
}

/**
 * ca_should_migrate_task - Check if task migration is beneficial
 * @p: The task to evaluate
 * @src_cpu: Source CPU
 * @dst_cpu: Destination CPU
 *
 * Returns: true if migration is beneficial, false otherwise
 */
static bool ca_should_migrate_task(struct task_struct *p, 
				   int src_cpu, int dst_cpu)
{
	unsigned long src_load, dst_load;
	unsigned int src_util, dst_util;
	struct rq *src_rq, *dst_rq;
	
	if (!sysctl_sched_reduce_task_migration)
		return true;

	src_rq = cpu_rq(src_cpu);
	dst_rq = cpu_rq(dst_cpu);
	
	src_load = src_rq->load.weight;
	dst_load = dst_rq->load.weight;
	
	/* Check if they share same L3 cache */
	if (cpus_share_cache(src_cpu, dst_cpu)) {
		/* Avoid migration if load difference is small */
		if (abs((long)src_load - (long)dst_load) < 
		    (sysctl_sched_cache_affinity_weight * src_load / 100)) {
			return false;
		}
	}
	
	return true;
}

/**
 * ca_select_task_rq_fair - Cache-aware task selection for CFS
 * @p: The task being enqueued
 * @prev_cpu: CPU where task was previously running
 * @sd_flag: Scheduling domain flag
 * @wake_flags: Wake flags
 *
 * Returns: Best CPU for task placement considering cache
 */
int ca_select_task_rq_fair(struct task_struct *p, int prev_cpu, 
			    int sd_flag, int wake_flags)
{
	int target_cpu = prev_cpu;
	struct sched_domain *sd;
	
	if (!sysctl_sched_cache_aware_placement) {
		/* Fallback to original logic */
		return prev_cpu;
	}

	/* First try to keep in same cache domain */
	target_cpu = ca_find_cache_affine_cpu(p, prev_cpu);
	
	/* If not the same cluster, check cluster-aware placement */
	if (sysctl_sched_cluster_aware && 
	    !cpus_share_cache(prev_cpu, target_cpu)) {
		struct sched_domain *sd_cluster;
		
		rcu_read_lock();
		sd_cluster = rcu_dereference(per_cpu(sd_mc, prev_cpu));
		if (sd_cluster) {
			/* Try to stay within cluster */
			target_cpu = prev_cpu;
		}
		rcu_read_unlock();
	}
	
	return target_cpu;
}

/**
 * ca_sysctl_handler - Handle sysctl interface for cache parameters
 */
static struct ctl_table ca_sched_table[] = {
	{
		.procname	= "sched_cache_aware_placement",
		.data		= &sysctl_sched_cache_aware_placement,
		.maxlen		= sizeof(int),
		.mode		= 0644,
		.proc_handler	= proc_dointvec_minmax,
		.extra1		= SYSCTL_ZERO,
		.extra2		= SYSCTL_ONE,
	},
	{
		.procname	= "sched_reduce_task_migration",
		.data		= &sysctl_sched_reduce_task_migration,
		.maxlen		= sizeof(int),
		.mode		= 0644,
		.proc_handler	= proc_dointvec_minmax,
		.extra1		= SYSCTL_ZERO,
		.extra2		= SYSCTL_ONE,
	},
	{
		.procname	= "sched_cache_affinity_weight",
		.data		= &sysctl_sched_cache_affinity_weight,
		.maxlen		= sizeof(int),
		.mode		= 0644,
		.proc_handler	= proc_dointvec_minmax,
		.extra1		= SYSCTL_ZERO,
		.extra2		= &sysctl_one_hundred,
	},
	{
		.procname	= "sched_cluster_aware",
		.data		= &sysctl_sched_cluster_aware,
		.maxlen		= sizeof(int),
		.mode		= 0644,
		.proc_handler	= proc_dointvec_minmax,
		.extra1		= SYSCTL_ZERO,
		.extra2		= SYSCTL_ONE,
	},
	{}
};

/**
 * ca_stat_show - Show cache statistics
 */
static ssize_t cache_stats_show(struct kobject *kobj,
				 struct kobj_attribute *attr, char *buf)
{
	int cpu;
	int len = 0;
	
	len += snprintf(buf + len, PAGE_SIZE - len,
			"CPU    Hits      Misses   Migrations  Cost\n");
	
	for_each_online_cpu(cpu) {
		struct cache_stats *stats = &per_cpu(cache_statistics, cpu);
		len += snprintf(buf + len, PAGE_SIZE - len,
				"%d     %lu      %lu       %lu         %lu\n",
				cpu, stats->cache_hits, stats->cache_misses,
				stats->task_migrations, stats->migration_cost);
	}
	
	return len;
}

static struct kobj_attribute cache_stats_attr = 
__ATTR(cache_stats, 0444, cache_stats_show, NULL);

/**
 * ca_init - Initialize cache-aware scheduling
 */
static int __init cache_aware_sched_init(void)
{
	int cpu;
	
	printk(KERN_INFO "Cache-Aware Scheduler module loaded\n");
	printk(KERN_INFO "  - Cache affinity placement: %s\n",
	       sysctl_sched_cache_aware_placement ? "enabled" : "disabled");
	printk(KERN_INFO "  - Reduce task migration: %s\n",
	       sysctl_sched_reduce_task_migration ? "enabled" : "disabled");
	printk(KERN_INFO "  - Cluster-aware scheduling: %s\n",
	       sysctl_sched_cluster_aware ? "enabled" : "disabled");
	
	/* Initialize per-CPU statistics */
	for_each_possible_cpu(cpu) {
		struct cache_stats *stats = &per_cpu(cache_statistics, cpu);
		stats->cache_hits = 0;
		stats->cache_misses = 0;
		stats->task_migrations = 0;
		stats->migration_cost = 0;
	}
	
	return 0;
}

module_init(cache_aware_sched_init);

/* Export symbols for use by scheduler */
EXPORT_SYMBOL(ca_find_cache_affine_cpu);
EXPORT_SYMBOL(ca_should_migrate_task);
EXPORT_SYMBOL(ca_select_task_rq_fair);
EXPORT_SYMBOL(sysctl_sched_cache_aware_placement);
