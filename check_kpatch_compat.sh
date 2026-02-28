#!/bin/bash

# KPatch Compatibility Checker Script
# Verifies that your kernel configuration is compatible with KPatch-Next

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

# Color codes
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m'

print_header() {
    echo -e "${BLUE}╔════════════════════════════════════╗${NC}"
    echo -e "${BLUE}║  KPatch Compatibility Check        ║${NC}"
    echo -e "${BLUE}╚════════════════════════════════════╝${NC}"
    echo ""
}

print_check() {
    echo -e "${BLUE}[*]${NC} $1"
}

print_pass() {
    echo -e "${GREEN}[✓]${NC} $1"
}

print_fail() {
    echo -e "${RED}[✗]${NC} $1"
}

print_warn() {
    echo -e "${YELLOW}[!]${NC} $1"
}

check_kallsyms_config() {
    print_check "Checking CONFIG_KALLSYMS configuration..."
    
    if [ ! -f .config ]; then
        print_fail "No .config file found in current directory"
        return 1
    fi
    
    # Check CONFIG_KALLSYMS
    if grep -q "^CONFIG_KALLSYMS=y" .config; then
        print_pass "CONFIG_KALLSYMS=y (REQUIRED) - Enabled"
        
        # Check CONFIG_KALLSYMS_ALL
        if grep -q "^CONFIG_KALLSYMS_ALL=y" .config; then
            print_pass "CONFIG_KALLSYMS_ALL=y (OPTIMAL) - Enabled"
            echo "         This provides comprehensive symbol information"
        elif grep -q "^CONFIG_KALLSYMS_ALL=n" .config; then
            print_warn "CONFIG_KALLSYMS_ALL=n (BASIC MODE)"
            echo "         Only exported symbols will be available"
            echo "         Consider enabling CONFIG_KALLSYMS_ALL=y for better coverage"
        else
            print_warn "CONFIG_KALLSYMS_ALL not set"
            echo "         Will default to exported symbols only"
        fi
        return 0
    elif grep -q "^# CONFIG_KALLSYMS is not set" .config; then
        print_fail "CONFIG_KALLSYMS is disabled (REQUIRED)"
        echo "         KPatch-Next requires CONFIG_KALLSYMS=y"
        return 1
    else
        print_fail "CONFIG_KALLSYMS setting not found"
        return 1
    fi
}

check_architecture() {
    print_check "Checking architecture..."
    
    if grep -q "^CONFIG_ARM64=y" .config; then
        print_pass "ARM64 architecture detected"
        echo "         KPatch-Next supports arm64 (Primary target)"
        return 0
    elif grep -q "^CONFIG_ARM=y" .config; then
        print_warn "ARM 32-bit detected"
        echo "         KPatch-Next primarily targets arm64"
        echo "         ARM 32-bit support may be limited"
        return 0
    elif grep -q "^CONFIG_X86_64=y" .config; then
        print_fail "x86_64 detected"
        echo "         KPatch-Next currently does not support x86_64"
        echo "         Only arm64 architecture is supported"
        return 1
    else
        print_warn "Architecture could not be determined"
        return 1
    fi
}

check_kernel_version() {
    print_check "Checking kernel version compatibility..."
    
    local kversion=$(grep "^CONFIG_LOCALVERSION=" .config || echo "unknown")
    
    # Check for VERSION file if present
    if [ -f version.txt ] || [ -f VERSION ]; then
        local version=$(cat version.txt 2>/dev/null || cat VERSION 2>/dev/null)
        print_pass "Kernel version: $version"
    fi
    
    # KPatch supports Linux 3.18 - 6.12
    # We can't always determine exact version from .config alone
    print_warn "Manual verification recommended: KPatch supports Linux 3.18 - 6.12"
    echo "         Check your kernel source: grep '^VERSION' Makefile"
    
    return 0
}

check_other_configs() {
    print_check "Checking other recommended configurations..."
    
    local issues=0
    
    # Check for DEBUG configs that might interfere
    if grep -q "^CONFIG_DEBUG_INFO=y" .config; then
        print_warn "CONFIG_DEBUG_INFO=y detected (optional, increases image size)"
    fi
    
    # Check for SELinux (usually compatible but worth noting)
    if grep -q "^CONFIG_SECURITY_SELINUX=y" .config; then
        print_warn "CONFIG_SECURITY_SELINUX=y detected (may be incompatible with some patches)"
    fi
    
    # Check for runtime verification
    if grep -q "^CONFIG_DEBUG_KMEMLEAK=y" .config; then
        print_warn "CONFIG_DEBUG_KMEMLEAK=y detected (may cause issues with dynamic patching)"
    fi
    
    return $issues
}

check_build_files() {
    print_check "Checking build infrastructure..."
    
    local files_ok=0
    
    if [ -f "$SCRIPT_DIR/build_with_kpatch.sh" ]; then
        print_pass "build_with_kpatch.sh found"
    else
        print_fail "build_with_kpatch.sh not found"
        files_ok=1
    fi
    
    if [ -f "$SCRIPT_DIR/KPATCH_INTEGRATION.md" ]; then
        print_pass "KPATCH_INTEGRATION.md found"
    else
        print_fail "KPATCH_INTEGRATION.md not found"
        files_ok=1
    fi
    
    if [ -d "$SCRIPT_DIR/kpatch-next" ]; then
        print_pass "kpatch-next directory found"
    else
        print_fail "kpatch-next directory not found"
        print_warn "Clone it: git clone https://github.com/KernelSU-Next/KPatch-Next.git kpatch-next"
        files_ok=1
    fi
    
    return $files_ok
}

generate_report() {
    print_check "Generating compatibility report..."
    echo ""
    
    local config_ok=0
    local arch_ok=0
    local version_ok=0
    local files_ok=0
    
    check_kallsyms_config
    config_ok=$?
    echo ""
    
    check_architecture
    arch_ok=$?
    echo ""
    
    check_kernel_version
    version_ok=$?
    echo ""
    
    check_other_configs
    echo ""
    
    check_build_files
    files_ok=$?
    echo ""
    
    # Summary
    echo -e "${BLUE}╔════════════════════════════════════╗${NC}"
    echo -e "${BLUE}║  Compatibility Summary             ║${NC}"
    echo -e "${BLUE}╚════════════════════════════════════╝${NC}"
    
    if [ $config_ok -eq 0 ] && [ $arch_ok -eq 0 ]; then
        print_pass "Your kernel appears to be KPatch-compatible!"
        echo ""
        echo "Next steps:"
        echo "1. Build your kernel: ./build_kernel.sh"
        echo "2. Build and patch: ./build_with_kpatch.sh"
        echo ""
        return 0
    else
        print_fail "Your kernel is NOT KPatch-compatible"
        echo ""
        echo "Required fixes:"
        if [ $config_ok -ne 0 ]; then
            echo "- Enable CONFIG_KALLSYMS=y in your kernel configuration"
        fi
        if [ $arch_ok -ne 0 ]; then
            echo "- KPatch-Next requires arm64 architecture"
        fi
        echo ""
        return 1
    fi
}

main() {
    print_header
    
    if [ ! -f .config ]; then
        print_warn "No .config found in current directory: $(pwd)"
        echo ""
        
        # Check if build.config files exist
        local build_configs=$(ls build.config.* 2>/dev/null)
        if [ ! -z "$build_configs" ]; then
            echo "Found build.config files:"
            ls -1 build.config.* | sed 's/^/  - /'
            echo ""
            echo "Next steps:"
            echo "1. Build your kernel: ./build_kernel.sh"
            echo "2. This will generate .config"
            echo "3. Then run this script again: ./check_kpatch_compat.sh"
            echo ""
            return 1
        else
            print_fail "No kernel configuration files found"
            echo ""
            echo "Please run this script from the kernel root directory"
            echo "where your kernel source and .config file are located"
            echo ""
            return 1
        fi
    fi
    
    generate_report
}

# Show help
if [ "$1" = "-h" ] || [ "$1" = "--help" ]; then
    echo "KPatch Compatibility Checker"
    echo ""
    echo "Usage: $0 [.config file location]"
    echo ""
    echo "This script checks if your Linux kernel configuration is compatible with KPatch-Next"
    echo ""
    echo "Quick Workflow:"
    echo "  1. Build your kernel: ./build_kernel.sh"
    echo "  2. This generates .config in the kernel root"
    echo "  3. Run this script: ./check_kpatch_compat.sh"
    echo ""
    echo "Examples:"
    echo "  $0                    # Check .config in current directory"
    echo "  $0 path/to/.config    # Check specific .config file"
    echo ""
    exit 0
fi

# Change to .config directory if specified
if [ ! -z "$1" ] && [ "$1" != "-h" ]; then
    if [ -f "$1" ]; then
        cd "$(dirname "$1")"
    else
        print_fail "File not found: $1"
        exit 1
    fi
fi

main
