# Android 10 compatibility work for the FREETEL Musashi

Experimental compatibility code for porting Android 10 (LineageOS 17.1) to the FREETEL Musashi FTJ161A. The stock firmware examined was `freetel_FTJ161A_20161110` (Android 5.1, MediaTek MT6735M).

The adapters have been tested on a Linux host and under ARM and ARM64 emulation. Android 10 boot and hardware support on the phone remain unverified. This repository contains source code and tests for developers working on the port.

## Graphics

`graphics/lineage-17.1-musashi-graphics.patch` restores the legacy `GraphicBufferMapper` lock entry points and object layout. It targets the [LineageOS 17.1 frameworks/native tree](https://github.com/LineageOS/android_frameworks_native/tree/cff66a74a4940821634fa4a07b3e6da550a41076). Run `git apply --check` from that tree before applying it. The standalone bridge and its test can run on Linux with a C++17 compiler.

```sh
c++ -std=c++17 graphics/graphic-buffer-lock-bridge.cpp graphics/graphic-buffer-lock-test.cpp -o /tmp/musashi-graphics-test
/tmp/musashi-graphics-test
```

## MediaTek logging

`xlog/` contains a Soong module for `libmusashi_xlog.so`. It provides `__xlog_buf_printf` for legacy drivers and forwards text messages through Android 10's `liblog`. A device build can add the module to `PRODUCT_PACKAGES` and add it to the dependencies of the affected vendor libraries during extraction. The adapter links against Android API 29 for ARM and ARM64. `xlog/xlog_test.c` exercises filtering, formatting, truncation, and write results using a test logging backend.
