# KPatch-Next Integration - Complete Setup Documentation

Welcome! Your kernel has been configured for KPatch-Next integration. This guide will help you get started.

## 📚 Documentation Index

### 🚀 Getting Started (Start Here!)

1. **[README_KPATCH.md](./README_KPATCH.md)** - Setup overview
   - What was set up
   - Prerequisites  
   - Quick workflows
   - 10-minute read

2. **[KPATCH_QUICKSTART.md](./KPATCH_QUICKSTART.md)** - 5-minute quick start
   - Step-by-step instructions
   - Common commands
   - Basic troubleshooting
   - Best for first-time users

3. **[KPATCH_REFERENCE.md](./KPATCH_REFERENCE.md)** - Quick reference card
   - Essential commands
   - Configuration values
   - Common fixes
   - Print-friendly format

### 📖 Comprehensive Guides

4. **[KPATCH_INTEGRATION.md](./KPATCH_INTEGRATION.md)** - Full integration guide
   - Detailed explanations
   - Architecture overview
   - Step-by-step process
   - Troubleshooting Guide
   - Advanced topics

### 🛠️ Build Tools

5. **build_with_kpatch.sh** - Automated build script
   - Checks prerequisites
   - Builds all components
   - Patches kernel
   - Usage: `./build_with_kpatch.sh [kernel_image] [output_dir]`

6. **check_kpatch_compat.sh** - Configuration checker
   - Verifies CONFIG_KALLSYMS
   - Checks architecture
   - Validates build setup
   - Usage: `./check_kpatch_compat.sh`

7. **Makefile.kpatch** - Convenient make targets
   - Multiple build options
   - Modular component building
   - Usage: `make -f Makefile.kpatch help`

## 🎯 Which Guide Should I Read?

| Your Situation | Start with | Time |
|---|---|---|
| New to KPatch | KPATCH_QUICKSTART.md | 5 min |
| Need quick lookup | KPATCH_REFERENCE.md | 2 min |
| Want full details | KPATCH_INTEGRATION.md | 30 min |
| Just want to build | build_with_kpatch.sh | 5 min |
| Need to troubleshoot | README_KPATCH.md | 10 min |

## ⚡ TL;DR - Fastest Start

```bash
# 1. Check your kernel config
./check_kpatch_compat.sh

# 2. Set ARM toolchain
export TARGET_COMPILE=aarch64-none-elf-

# 3. Build kernel (yours to do)
./build_kernel.sh

# 4. Build and patch (automated)
./build_with_kpatch.sh arch/arm64/boot/Image.gz out/

# Done! Patched kernel at: out/Image.gz.kpatched
```

## 📋 Prerequisites Checklist

Before you start, ensure you have:

- [ ] CONFIG_KALLSYMS=y in kernel config
- [ ] ARM GNU Toolchain installed [Download](https://developer.arm.com/downloads/-/arm-gnu-toolchain-downloads)
- [ ] Linux kernel source (you have it!)
- [ ] KPatch-Next repository (already downloaded to `kpatch-next/`)
- [ ] 30-60 minutes for first complete build

## 🗂️ Directory Structure

```
/root/a32/
├── Documentation
│   ├── README_KPATCH.md              ← Setup overview
│   ├── KPATCH_QUICKSTART.md          ← Quick start (read first!)
│   ├── KPATCH_INTEGRATION.md         ← Full guide
│   ├── KPATCH_REFERENCE.md           ← Quick reference
│   ├── START_HERE.md                 ← This file
│   └── kpatch-next/doc/en/           ← KPatch documentation
│       ├── guide.md                  ← How it works
│       ├── build.md                  ← Build instructions
│       ├── module.md                 ← Create patches
│       └── ...
│
├── Build Scripts
│   ├── build_with_kpatch.sh          ← Main integration script
│   ├── check_kpatch_compat.sh        ← Configuration checker
│   ├── Makefile.kpatch               ← Make targets
│   └── build_kernel.sh               ← Your kernel build
│
├── KPatch Repository
│   └── kpatch-next/                  ← KPatch-Next source
│       ├── kernel/                   ← kpimg (kernel patcher)
│       ├── tools/                    ← kptools (patcher utility)
│       ├── user/                     ← kpatch (user tools)
│       ├── kpms/                     ← Example modules
│       └── doc/                      ← Full documentation
│
└── Kernel Source
    ├── arch/arm64/                   ← Kernel architecture
    ├── drivers/                      ← Drivers
    ├── kernel/                       ← Kernel code
    ├── .config                       ← Your kernel config
    └── build_kernel.sh               ← Your build script
```

## 🚀 Three Ways to Build

### Option 1: Fully Automated (Recommended)
```bash
./build_with_kpatch.sh arch/arm64/boot/Image.gz out/
```
- Checks everything
- Builds all components
- Patches kernel
- **Best for beginners**

### Option 2: Using Make
```bash
make -f Makefile.kpatch all KERNEL_IMAGE=arch/arm64/boot/Image.gz
```
- Cleaner output
- More control
- **Best for scripting**

### Option 3: Manual Steps
```bash
# Build kpimg
cd kpatch-next/kernel && make

# Build kptools  
cd kpatch-next/tools && make

# Patch kernel manually
./kpatch-next/tools/kptools -p kernel_image --kpimg kpimg -o output
```
- Full control
- **Best for debugging**

## ✅ Quick Verification

### 1. Check if kernel is ready
```bash
./check_kpatch_compat.sh
```

### 2. Check if CONFIG_KALLSYMS is enabled
```bash
grep CONFIG_KALLSYMS .config
# Should show: CONFIG_KALLSYMS=y
```

### 3. Verify ARM toolchain
```bash
which aarch64-none-elf-gcc
${TARGET_COMPILE}gcc --version
```

### 4. Find kernel image
```bash
find . -name "Image*" -type f 2>/dev/null | head -5
```

## 🔍 What Gets Built

| Component | Location | Purpose |
|-----------|----------|---------|
| **kpimg** | `kpatch-next/kernel/kpimg` | Patches kernel at boot |
| **kptools** | `kpatch-next/tools/kptools` | Patches kernel image file |
| **kpatch** | `kpatch-next/user/kpatch` | User-space tool |
| **Patched kernel** | `out/Image.gz.kpatched` | Your final kernel |

## 📝 Key Concepts

### CONFIG_KALLSYMS
- **Required** for KPatch to work
- Includes kernel symbol names in the image
- Enables KPatch to find functions to patch without source code

### kpimg
- Kernel space component that runs at boot
- Applies patches to the running kernel
- Approx 50-100 KB

### kptools
- Command-line utility to patch kernel images
- Called by build_with_kpatch.sh
- Appends kpimg to kernel image

### kpatch
- User-space utilities
- Interfaces with kpimg through syscalls
- Creates custom patches (advanced)

## 🎓 Next Steps

1. **Read one guide**: Choose from the documentation index above
2. **Run the build**: Execute `./build_with_kpatch.sh`
3. **Verify output**: Check `out/Image.gz.kpatched` exists
4. **Deploy**: Use patched kernel in your build process
5. **Create modules**: (Optional) See `kpatch-next/doc/en/module.md`

## 📚 Learning Resources

### Understand the Basics
- Start: [KPATCH_QUICKSTART.md](./KPATCH_QUICKSTART.md)
- Details: [KPATCH_INTEGRATION.md](./KPATCH_INTEGRATION.md)

### Learn How It Works
- See: `kpatch-next/doc/en/guide.md`
- Advanced: `kpatch-next/doc/en/inline-hook.md`

### Create Custom Patches
- See: `kpatch-next/doc/en/module.md`
- Examples: `kpatch-next/kpms/`

### Troubleshoot Issues
- Quick: [KPATCH_REFERENCE.md](./KPATCH_REFERENCE.md)
- Detailed: [KPATCH_INTEGRATION.md](./KPATCH_INTEGRATION.md)

## ⚠️ Important Notes

- **CONFIG_KALLSYMS is mandatory** - KPatch won't work without it
- **arm64 only** - Other architectures not supported
- **Backup your kernel** before using patched version
- **Test thoroughly** before production deployment

## 🆘 Quick Troubleshooting

### Issue: "CONFIG_KALLSYMS not found"
**Solution**: Add `CONFIG_KALLSYMS=y` to `build.config.aarch64`, rebuild kernel

### Issue: "ARM toolchain not found"  
**Solution**: Set `export TARGET_COMPILE=/path/to/aarch64-none-elf-`

### Issue: "Kernel image not found"
**Solution**: Find it: `find . -name "Image*" | head -5`

### Issue: Still stuck?
**Solution**: Read [KPATCH_INTEGRATION.md](./KPATCH_INTEGRATION.md) § Troubleshooting

## 🎯 Success Criteria

You'll know it worked when:
- ✅ `./check_kpatch_compat.sh` shows all green checks
- ✅ `./build_with_kpatch.sh` completes without errors
- ✅ File appears: `out/Image.gz.kpatched`
- ✅ `file out/Image.gz.kpatched` shows "Linux kernel"
- ✅ Original kernel file unchanged for backup

## 🔗 External Links

- **KPatch-Next GitHub**: https://github.com/KernelSU-Next/KPatch-Next
- **ARM Toolchain**: https://developer.arm.com/downloads/-/arm-gnu-toolchain-downloads
- **KernelSU**: https://github.com/tiann/KernelSU  
- **Magisk**: https://github.com/topjohnwu/Magisk

## 📞 Getting Help

1. **Check script output** - error messages are descriptive
2. **Run compatibility check** - `./check_kpatch_compat.sh`
3. **Read troubleshooting** - See [KPATCH_INTEGRATION.md](./KPATCH_INTEGRATION.md)
4. **Check examples** - See `kpatch-next/doc/en/` and `kpatch-next/kpms/`
5. **GitHub Issues** - https://github.com/KernelSU-Next/KPatch-Next/issues

---

## 🚀 Ready? Start Here:

### If you have 5 minutes:
👉 Read [KPATCH_QUICKSTART.md](./KPATCH_QUICKSTART.md)

### If you have 30 minutes:
👉 Read [KPATCH_INTEGRATION.md](./KPATCH_INTEGRATION.md)

### If you want to build right now:
👉 Run `./build_with_kpatch.sh`

### If you need quick reference:
👉 Check [KPATCH_REFERENCE.md](./KPATCH_REFERENCE.md)

---

**Happy patching! 🎉**

*Last updated: 2026-02-27*
