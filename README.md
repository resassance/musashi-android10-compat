# Android 10 compatibility work for the FREETEL Musashi

Experimental compatibility code for porting Android 10 (LineageOS 17.1) to the FREETEL Musashi FTJ161A. The stock firmware examined was `freetel_FTJ161A_20161110` (Android 5.1, MediaTek MT6735M).

The adapters have been tested on a Linux host and under ARM and ARM64 emulation. Android 10 boot and hardware support on the phone remain unverified. This repository contains source code and tests for developers working on the port.

## Graphics

`graphics/lineage-17.1-musashi-graphics.patch` restores the legacy `GraphicBufferMapper` lock entry points and object layout. It targets the [LineageOS 17.1 frameworks/native tree](https://github.com/LineageOS/android_frameworks_native/tree/cff66a74a4940821634fa4a07b3e6da550a41076). Run `git apply --check` from that tree before applying it. The standalone bridge and its test can run on Linux with a C++17 compiler.

```sh
c++ -std=c++17 graphics/graphic-buffer-lock-bridge.cpp graphics/graphic-buffer-lock-test.cpp -o /tmp/musashi-graphics-test
/tmp/musashi-graphics-test
```

`graphics/display-info/` adds an adapter for stock `libgui_ext.so`. The stock caller expects the 48-byte Android 5.1 `DisplayInfo`, while Android 10 uses 56 bytes. The patch reads into the current type and copies the legacy fields. During vendor extraction, use `patchelf --rename-dynamic-symbols display-info-symbols.map` on the ARM and ARM64 copies of `libgui_ext.so` to route that import to the adapter. The conversion was tested on Linux and under ARM and ARM64 emulation.

`graphics/libgui-calls/` adds adapters for the stock primary-display lookup and buffer-queue creation. Apply its patch after the `DisplayInfo` patch. During vendor extraction, apply `libgui-call-symbols.map` with `patchelf --rename-dynamic-symbols` to those same two copies of `libgui_ext.so`. The display adapter maps legacy ID `0` to the internal display token and returns an empty token for other IDs. The queue adapter uses the default allocator and the non-SurfaceFlinger consumer mode, as required by these callers. Both adapters were tested on Linux and under ARM and ARM64 emulation. Integration with the Composer process remains unverified.

`graphics/binder/` restores the legacy `IInterface::asBinder()` entry point in Android 10's `libbinder`. It delegates to the current static overload and keeps the original return type and symbol name. The stock `GuiExtService::dump` still requires `PermissionCache` from the framework build of `libbinder` to check `android.permission.DUMP`. Service registration and the Composer runtime remain unverified.

`graphics/fence/` puts the default `Fence` destructor out of line in `libui`, restoring the symbol used by `libgui_ext.so`. Android 10 still closes the owned descriptor through `unique_fd`. The layout and descriptor lifetime were checked on Linux and under ARM and ARM64 emulation. The stock Composer also requires MediaTek's private `IDumpTunnel` Binder interface through `libgui_ext.so`.

`graphics/dump-tunnel/` provides the client-side `IDumpTunnel::asInterface` compatibility module. It uses Android 10 Binder to keep the stock local-interface and diagnostic reply behavior. The module belongs on the framework side, where the existing permission check can use system `libbinder`. Add `libmusashi_dumptunnel` to `PRODUCT_PACKAGES` and add `libmusashi_dumptunnel.so` as a dependency of the ARM and ARM64 copies of `libgui_ext.so` during extraction. The proxy was tested with synthetic endpoints and linked against the system Binder libraries from a reference LineageOS 17.1 build. Service startup remains a separate test.

Run the synthetic endpoint tests on Linux with the LineageOS 17.1 source tree available at `ANDROID_BUILD_TOP`.

```sh
g++ -std=c++17 -I graphics/dump-tunnel -I graphics/dump-tunnel/test/include \
  -I "$ANDROID_BUILD_TOP/system/core/libutils/include" \
  graphics/dump-tunnel/IDumpTunnel.cpp graphics/dump-tunnel/test/dump-tunnel-test.cpp \
  -o /tmp/musashi-dump-tunnel-test
/tmp/musashi-dump-tunnel-test
```

`graphics/service-manager/` adapts the stock ARM64 `guiext-server` call to Android 10's `IServiceManager`. It forwards the service name, Binder object, and isolation argument and supplies Android 10's default dump priority. The framework service manager still makes and returns the registration decision. Add `libmusashi_service_manager` to `PRODUCT_PACKAGES`. Apply `service-manager-symbols.map` with `patchelf --rename-dynamic-symbols` to the extracted `guiext-server` and add `libmusashi_service_manager.so` as its dependency. The stock daemon continues running after a registration error, so a runtime test must check that the service was actually registered.

`graphics/guiext-init/` contains the init and platform-private SELinux fragment for a test product. Install the adapted daemon at `/system/bin/guiext-server` and copy the rc file to `/system/etc/init/guiext-server.rc`. Add `graphics/guiext-init/sepolicy/private` to `BOARD_PLAT_PRIVATE_SEPOLICY_DIR` in the device's `BoardConfig.mk`, using its path relative to the Android source tree. The test product starts the daemon in init's `main` class, as `system` with primary group `system` and supplemental group `graphics`. The policy gives its dedicated domain the registration right and access to the framework permission check. The fragment compiles with the LineageOS 17.1 baseline and rejects a test attempt to grant registration to `shell`. Device boot, service registration, and the Composer client domain still need runtime verification.

## MediaTek logging

`xlog/` contains a Soong module for `libmusashi_xlog.so`. It provides `__xlog_buf_printf` for legacy drivers and forwards text messages through Android 10's `liblog`. A device build can add the module to `PRODUCT_PACKAGES` and add it to the dependencies of the affected vendor libraries during extraction. The adapter links against Android API 29 for ARM and ARM64. `xlog/xlog_test.c` exercises filtering, formatting, truncation, and write results using a test logging backend.

## Legacy atomics

`atomics/` contains a Soong module for `libmusashi_atomics.so` with `android_atomic_acquire_load`, `android_atomic_inc`, and `android_atomic_dec`. Add the module to `PRODUCT_PACKAGES` and add its shared-library dependency to the ARM and ARM64 copies of `hwcomposer.mt6735m.so` and `libgui_ext.so` during vendor extraction. The Android 29 builds preserve the stock barrier order for both architectures. The standalone test checks return values, 32-bit wraparound, and concurrent updates.

```sh
cc -std=c11 -pthread atomics/legacy_atomics.c atomics/legacy_atomics_test.c -o /tmp/musashi-atomics-test
/tmp/musashi-atomics-test
```
