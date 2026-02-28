#!/system/bin/sh

# Cache Optimization - Reset to Defaults
# Disables all cache optimization features and returns to stock settings
#
# Use this if:
# - You want to test performance without optimizations
# - You're experiencing issues and want to troubleshoot
# - You want to revert to original kernel behavior

echo "=================================================="
echo "  Cache-Aware Scheduler - Resetting to Defaults"
echo "=================================================="
echo ""

if [ ! -w /proc/sys/kernel ]; then
    echo "ERROR: Need root/su access"
    exit 1
fi

echo "Disabling all cache optimizations..."
echo ""

echo "[1/8] Disabling cache-aware placement..."
echo 0 > /proc/sys/kernel/sched_cache_aware_placement

echo "[2/8] Disabling task migration reduction..."
echo 0 > /proc/sys/kernel/sched_reduce_task_migration

echo "[3/8] Resetting cache affinity weight to 0..."
echo 0 > /proc/sys/kernel/sched_cache_affinity_weight

echo "[4/8] Disabling cluster-aware scheduling..."
echo 0 > /proc/sys/kernel/sched_cluster_aware

echo "[5/8] Disabling L1 data cache prefetch..."
echo 0 > /proc/sys/kernel/prefetch_l1_dcache

echo "[6/8] Disabling L2 cache prefetch..."
echo 0 > /proc/sys/kernel/prefetch_l2_cache

echo "[7/8] Disabling stride prefetch..."
echo 0 > /proc/sys/kernel/prefetch_stride

echo "[8/8] Disabling memory latency optimization..."
echo 0 > /proc/sys/kernel/mem_lat_opt_enable

echo ""
echo "=================================================="
echo "  ✓ Reset Complete - Using Stock Settings"
echo "=================================================="
echo ""
echo "All optimizations have been disabled."
echo "System is now using default kernel scheduling."
echo ""
echo "To re-enable optimizations:"
echo "  ./apply_cache_gaming_profile.sh      # For gaming"
echo "  ./apply_cache_cpu_profile.sh         # For performance"
echo "  ./apply_cache_battery_profile.sh     # For battery saving"
echo ""
