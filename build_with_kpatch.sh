#!/bin/bash

# KPatch-Next Integration Build Script
# This script automates the process of building and patching your kernel with KPatch-Next

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
KERNEL_IMAGE="${1:-arch/arm64/boot/Image.gz}"
OUTPUT_DIR="${2:-.}"
KPATCH_DIR="${SCRIPT_DIR}/kpatch-next"
TOOLS_DIR="${KPATCH_DIR}/tools"
KERNEL_PATCHER_DIR="${KPATCH_DIR}/kernel"

# Color codes for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# Functions
print_status() {
    echo -e "${BLUE}[*]${NC} $1"
}

print_success() {
    echo -e "${GREEN}[+]${NC} $1"
}

print_error() {
    echo -e "${RED}[-]${NC} $1"
}

print_warning() {
    echo -e "${YELLOW}[!]${NC} $1"
}

check_kallsyms() {
    print_status "Checking for CONFIG_KALLSYMS..."
    
    if [ ! -f .config ]; then
        print_warning ".config not found. Please configure your kernel first."
        return 1
    fi
    
    if ! grep -q "^CONFIG_KALLSYMS=y" .config; then
        print_error "CONFIG_KALLSYMS=y not found in .config"
        print_warning "Please add CONFIG_KALLSYMS=y to your kernel configuration"
        return 1
    fi
    
    if grep -q "^CONFIG_KALLSYMS_ALL=y" .config; then
        print_success "CONFIG_KALLSYMS=y and CONFIG_KALLSYMS_ALL=y enabled (optimal)"
    else
        print_success "CONFIG_KALLSYMS=y enabled (basic symbol support)"
    fi
    
    return 0
}

check_dependencies() {
    print_status "Checking dependencies..."
    
    local missing_deps=0
    
    # Expand tilde in TARGET_COMPILE path
    if [ -z "$TARGET_COMPILE" ]; then
        print_warning "TARGET_COMPILE not set. Using default: aarch64-none-elf-"
        export TARGET_COMPILE=aarch64-none-elf-
    fi
    
    # Expand ~ to home directory
    if [[ "$TARGET_COMPILE" == ~* ]]; then
        TARGET_COMPILE="${TARGET_COMPILE/#\~/$HOME}"
    fi
    
    print_status "Using toolchain: $TARGET_COMPILE"
    
    if ! command -v "${TARGET_COMPILE}gcc" &> /dev/null; then
        print_error "ARM GNU bare-metal toolchain not found"
        print_error "Expected: ${TARGET_COMPILE}gcc"
        print_warning "NOTE: KPatch requires BARE-METAL compiler (aarch64-none-elf-*)"
        print_warning ""
        print_warning "OPTION 1: Download bare-metal ARM GNU Toolchain"
        print_warning "  From: https://developer.arm.com/downloads/-/arm-gnu-toolchain-downloads"
        print_warning "  Then: export TARGET_COMPILE=/path/to/aarch64-none-elf-"
        print_warning ""
        print_warning "OPTION 2: Use full path with tilde expansion"
        print_warning "  export TARGET_COMPILE=/root/zyc_clang-14/bin/aarch64-linux-gnu-"
        missing_deps=1
    else
        print_success "ARM GNU toolchain found: $(${TARGET_COMPILE}gcc --version | head -1)"
    fi
    
    # Check for kptools
    if [ ! -f "$TOOLS_DIR/kptools" ]; then
        print_warning "kptools not built yet. Will build it now..."
    fi
    
    return $missing_deps
}

build_kpimg() {
    print_status "Building kpimg..."
    
    if [ ! -d "$KERNEL_PATCHER_DIR" ]; then
        print_error "KPatch kernel directory not found: $KERNEL_PATCHER_DIR"
        return 1
    fi
    
    cd "$KERNEL_PATCHER_DIR"
    
    if [ -z "$ANDROID" ]; then
        export ANDROID=0
    fi
    
    make clean > /dev/null 2>&1 || true
    make
    
    if [ ! -f "./kpimg" ]; then
        print_error "kpimg build failed"
        return 1
    fi
    
    print_success "kpimg built successfully"
    cd "$SCRIPT_DIR"
    return 0
}

build_kptools() {
    print_status "Building kptools..."
    
    if [ ! -d "$TOOLS_DIR" ]; then
        print_error "KPatch tools directory not found: $TOOLS_DIR"
        return 1
    fi
    
    cd "$TOOLS_DIR"
    
    if [ -z "$ANDROID" ]; then
        export ANDROID=0
    fi
    
    make clean > /dev/null 2>&1 || true
    make
    
    if [ ! -f "./kptools" ]; then
        print_error "kptools build failed"
        return 1
    fi
    
    print_success "kptools built successfully"
    cd "$SCRIPT_DIR"
    return 0
}

patch_kernel() {
    local kernel_image="$1"
    local output_file="$2"
    
    print_status "Patching kernel image with KPatch..."
    
    if [ ! -f "$kernel_image" ]; then
        print_error "Kernel image not found: $kernel_image"
        return 1
    fi
    
    if [ ! -f "$TOOLS_DIR/kptools" ]; then
        print_error "kptools not found. Please build it first."
        return 1
    fi
    
    if [ ! -f "$KERNEL_PATCHER_DIR/kpimg" ]; then
        print_error "kpimg not found. Please build it first."
        return 1
    fi
    
    # Create output directory if needed
    mkdir -p "$(dirname "$output_file")"
    
    # Run kptools to patch the kernel
    "$TOOLS_DIR/kptools" -p "$kernel_image" \
        --kpimg "$KERNEL_PATCHER_DIR/kpimg" \
        -o "$output_file"
    
    if [ $? -eq 0 ] && [ -f "$output_file" ]; then
        local original_size=$(stat -c%s "$kernel_image" 2>/dev/null || echo "?")
        local patched_size=$(stat -c%s "$output_file" 2>/dev/null || echo "?")
        print_success "Kernel patched successfully!"
        print_status "Original size: $original_size bytes"
        print_status "Patched size:  $patched_size bytes"
        return 0
    else
        print_error "Kernel patching failed"
        return 1
    fi
}

# Main execution
main() {
    echo ""
    echo -e "${BLUE}╔════════════════════════════════════╗${NC}"
    echo -e "${BLUE}║  KPatch-Next Integration Script    ║${NC}"
    echo -e "${BLUE}╚════════════════════════════════════╝${NC}"
    echo ""
    
    print_status "Starting KPatch integration process..."
    print_status "Script directory: $SCRIPT_DIR"
    print_status "KPatch directory: $KPATCH_DIR"
    print_status "Kernel image: $KERNEL_IMAGE"
    print_status "Output directory: $OUTPUT_DIR"
    echo ""
    
    # Pre-flight checks
    if ! check_kallsyms; then
        print_error "Kernel configuration check failed"
        exit 1
    fi
    echo ""
    
    if ! check_dependencies; then
        print_warning "Some dependencies are missing. Attempting to continue..."
    fi
    echo ""
    
    # Build components
    if ! build_kpimg; then
        print_error "kpimg build failed"
        exit 1
    fi
    echo ""
    
    if ! build_kptools; then
        print_error "kptools build failed"
        exit 1
    fi
    echo ""
    
    # Find kernel image if path needs resolution
    if [ ! -f "$KERNEL_IMAGE" ]; then
        print_warning "Kernel image not found at: $KERNEL_IMAGE"
        print_status "Searching for kernel image..."
        
        # Try common paths
        local found=0
        for potential_path in arch/arm64/boot/Image* vmlinux; do
            if [ -f "$potential_path" ]; then
                print_status "Found: $potential_path"
                if [ "$found" -eq 0 ]; then
                    KERNEL_IMAGE="$potential_path"
                    found=1
                fi
            fi
        done
        
        if [ "$found" -eq 0 ]; then
            print_error "No kernel image found. Please build the kernel first."
            exit 1
        fi
    fi
    
    # Patch the kernel
    local output_image="$OUTPUT_DIR/Image.gz.kpatched"
    if ! patch_kernel "$KERNEL_IMAGE" "$output_image"; then
        print_error "Kernel patching failed"
        exit 1
    fi
    echo ""
    
    # Summary
    print_success "KPatch integration completed successfully!"
    echo ""
    echo -e "${BLUE}Next steps:${NC}"
    echo "1. The patched kernel is available at: $output_image"
    echo "2. Replace your original kernel with the patched version before deployment"
    echo "3. Install kpatch user utilities:"
    echo "   cd kpatch-next/user && make install"
    echo ""
    echo -e "${BLUE}For custom kernel modules:${NC}"
    echo "See: kpatch-next/doc/en/module.md"
    echo ""
}

# Run main function
if [ -z "$KERNEL_IMAGE" ] || [ "$KERNEL_IMAGE" = "-h" ] || [ "$KERNEL_IMAGE" = "--help" ]; then
    echo "Usage: $0 [kernel_image_path] [output_directory]"
    echo ""
    echo "Examples:"
    echo "  $0                                    # Use default paths"
    echo "  $0 arch/arm64/boot/Image.gz          # Specify kernel image"
    echo "  $0 arch/arm64/boot/Image.gz out/     # Specify both"
    echo ""
    exit 0
fi

main
