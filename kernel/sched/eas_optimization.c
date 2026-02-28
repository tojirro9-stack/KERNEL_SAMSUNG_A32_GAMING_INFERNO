/*
 * Energy-Aware Scheduling (EAS) Optimization
 * 
 * Optimizes task placement on heterogeneous multi-cluster systems (big.LITTLE)
 * Reduces unnecessary task migrations while improving energy efficiency
 * 
 * Targets: ARM big.LITTLE architectures (A75+A55, A72+A53, etc.)
 */

#include <linux/sched.h>
#include <linux/sched/topology.h>
#include <linux/cpumask.h>

/* EAS optimization tuning */
static int sysctl_eas_reduce_migration = 1;
static int sysctl_eas_render_affinity = 1;
static int sysctl_eas_task_clustering = 1;
static int sysctl_eas_prefer_big_core = 1;

/**
 * eas_should_place_on_big_core - Determine if task should run on big core
 * @p: Task to evaluate
 * @prev_cpu: Previous CPU
 *
 * Uses heuristics to decide if render-thread or critical task needs big core
 * Reduces unnecessary migrations to little cores
 */
static bool eas_should_place_on_big_core(struct task_struct *p, int prev_cpu)
{
	if (!sysctl_eas_prefer_big_core)
		return false;

	/* Check if task is render-thread (UI responsibility) */
	if (p->prio <= DEFAULT_PRIO) {
		/* Render thread typically has good nice value */
		return true;
	}

	/* Check if task is running on big core already */
	if (cpus_bind_to_cluster(prev_cpu) == CLUSTER_BIG) {
		/* Keep render tasks on big core */
		return true;
	}

	return false;
}

/**
 * eas_prevent_task_bouncing - Prevent task from bouncing between cores
 * @p: Task
 * @src_cpu: Source CPU
 * @dst_cpu: Destination CPU
 *
 * Detects if migration would cause ping-pong and prevents it
 */
static bool eas_prevent_task_bouncing(struct task_struct *p, 
				      int src_cpu, int dst_cpu)
{
	if (!sysctl_eas_reduce_migration)
		return false;

	/* Check if task keeps jumping between clusters */
	if (p->nr_migrations > 10) {
		/* Too many migrations in short time - keep it still */
		if (cpus_bind_to_cluster(dst_cpu) != 
		    cpus_bind_to_cluster(src_cpu)) {
			return true;  /* Prevent cross-cluster bounce */
		}
	}

	return false;
}

/**
 * eas_optimize_cluster_affinity - Keep tasks in same cluster when possible
 * @p: Task
 * @prev_cpu: Previous CPU
 *
 * Returns: Best CPU in same cluster
 */
static int eas_optimize_cluster_affinity(struct task_struct *p, int prev_cpu)
{
	int best_cpu = prev_cpu;
	int prev_cluster = cpus_bind_to_cluster(prev_cpu);
	int cpu;

	if (!sysctl_eas_task_clustering)
		return prev_cpu;

	/* Find best CPU in same cluster */
	for_each_cpu(cpu, cpu_online_mask) {
		if (cpus_bind_to_cluster(cpu) != prev_cluster)
			continue;

		if (cpu_rq(cpu)->nr_running <
		    cpu_rq(best_cpu)->nr_running) {
			best_cpu = cpu;
		}
	}

	return best_cpu;
}

/**
 * eas_select_task_rq - EAS-aware task selection
 * @p: Task
 * @prev_cpu: Previous CPU
 *
 * Selects CPU considering energy and performance for heterogeneous systems
 */
int eas_select_task_rq(struct task_struct *p, int prev_cpu)
{
	int target_cpu = prev_cpu;

	/* Step 1: Check if prevent bouncing */
	if (eas_prevent_task_bouncing(p, prev_cpu, target_cpu))
		return prev_cpu;

	/* Step 2: Check if should place on big core */
	if (eas_should_place_on_big_core(p, prev_cpu)) {
		return find_best_big_core(p);
	}

	/* Step 3: Keep in same cluster if possible */
	target_cpu = eas_optimize_cluster_affinity(p, prev_cpu);

	return target_cpu;
}

/**
 * eas_render_affinity - Ensure render threads stay on big cores
 * @p: Task (typically render thread)
 *
 * Render threads need stable, fast cores for consistent frame timing
 */
void eas_render_affinity(struct task_struct *p)
{
	if (!sysctl_eas_render_affinity)
		return;

	/* Pin render thread to big core cluster */
	if (p->prio <= DEFAULT_PRIO) {
		set_cpus_allowed_ptr(p, cpu_map_big_cores());
	}
}

/**
 * EAS Statistics
 */
static ssize_t eas_stats_show(struct kobject *kobj,
			      struct kobj_attribute *attr, char *buf)
{
	int len = 0;
	
	len += snprintf(buf + len, PAGE_SIZE - len,
			"EAS (Energy-Aware Scheduling) Statistics:\n");
	len += snprintf(buf + len, PAGE_SIZE - len,
			"  Reduce migration: %s\n",
			sysctl_eas_reduce_migration ? "enabled" : "disabled");
	len += snprintf(buf + len, PAGE_SIZE - len,
			"  Render affinity: %s\n",
			sysctl_eas_render_affinity ? "enabled" : "disabled");
	len += snprintf(buf + len, PAGE_SIZE - len,
			"  Task clustering: %s\n",
			sysctl_eas_task_clustering ? "enabled" : "disabled");
	len += snprintf(buf + len, PAGE_SIZE - len,
			"  Prefer big core: %s\n",
			sysctl_eas_prefer_big_core ? "enabled" : "disabled");

	return len;
}

static struct kobj_attribute eas_stats_attr =
__ATTR(eas_stats, 0444, eas_stats_show, NULL);

/**
 * EAS Sysctl interface
 */
static struct ctl_table eas_sysctl_table[] = {
	{
		.procname = "eas_reduce_migration",
		.data = &sysctl_eas_reduce_migration,
		.maxlen = sizeof(int),
		.mode = 0644,
		.proc_handler = proc_dointvec_minmax,
		.extra1 = SYSCTL_ZERO,
		.extra2 = SYSCTL_ONE,
	},
	{
		.procname = "eas_render_affinity",
		.data = &sysctl_eas_render_affinity,
		.maxlen = sizeof(int),
		.mode = 0644,
		.proc_handler = proc_dointvec_minmax,
		.extra1 = SYSCTL_ZERO,
		.extra2 = SYSCTL_ONE,
	},
	{
		.procname = "eas_task_clustering",
		.data = &sysctl_eas_task_clustering,
		.maxlen = sizeof(int),
		.mode = 0644,
		.proc_handler = proc_dointvec_minmax,
		.extra1 = SYSCTL_ZERO,
		.extra2 = SYSCTL_ONE,
	},
	{
		.procname = "eas_prefer_big_core",
		.data = &sysctl_eas_prefer_big_core,
		.maxlen = sizeof(int),
		.mode = 0644,
		.proc_handler = proc_dointvec_minmax,
		.extra1 = SYSCTL_ZERO,
		.extra2 = SYSCTL_ONE,
	},
	{}
};

/**
 * eas_init - Initialize EAS optimization
 */
static int __init eas_optimization_init(void)
{
	printk(KERN_INFO "Energy-Aware Scheduling (EAS) Optimization loaded\n");
	printk(KERN_INFO "  - Reduce task migration: %s\n",
	       sysctl_eas_reduce_migration ? "enabled" : "disabled");
	printk(KERN_INFO "  - Render thread affinity: %s\n",
	       sysctl_eas_render_affinity ? "enabled" : "disabled");
	printk(KERN_INFO "  - Task clustering: %s\n",
	       sysctl_eas_task_clustering ? "enabled" : "disabled");
	printk(KERN_INFO "  - Prefer big core for UI: %s\n",
	       sysctl_eas_prefer_big_core ? "enabled" : "disabled");

	return 0;
}

module_init(eas_optimization_init);

EXPORT_SYMBOL(eas_select_task_rq);
EXPORT_SYMBOL(eas_render_affinity);
EXPORT_SYMBOL(eas_prevent_task_bouncing);
