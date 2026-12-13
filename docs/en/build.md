# Build

<!-- translated-from: docs/zh/build.md sha256:97d9da772a64 -->

> **中文主文档**：[../zh/build.md](../zh/build.md)

## Dependencies

| Item | Notes |
|------|--------|
| Qt | 6.8+ Widgets (+ Test for unit tests) |
| QThemeEngine | Required for the optional `qfr_qte` adapter and the demo (`QFR_BUILD_EXAMPLES`); the core `qfr_ribbon` library does **not** link QTE |
| Toolchain | CMake 3.21+, Ninja; MSVC x64 on Windows |

Link Windows system libraries with `target_link_libraries` in `CMakeLists.txt`, not `#pragma comment(lib, …)`. See `.cursor/rules/cmake-windows-libs.mdc`.

> Third-party projects that only need the optional adapter should read [qte-adapter.md](qte-adapter.md): `find_package(QFluentRibbon COMPONENTS qte)` and a minimal `QFluentRibbon::qte` setup.

Local shared-library convention uses **`build-shared`**. Point `CMAKE_PREFIX_PATH` at an installed QTE (`qte_engine`).

```bat
:: PREFIX = install root (often sibling prefix/ of the three repos); QTE must already be installed
set PREFIX=<install-prefix>
cmake -S . -B build-shared -G Ninja ^
  -DCMAKE_PREFIX_PATH=%QTDIR%;%PREFIX% ^
  -DCMAKE_INSTALL_PREFIX=%PREFIX% ^
  -DQFR_BUILD_SHARED=ON -DQFR_INSTALL=ON -DQFR_BUILD_EXAMPLES=ON -DQFR_BUILD_TESTS=ON
cmake --build build-shared
cmake --install build-shared
build-shared\qfr_demo.exe
```

| Artifact | Name |
|----------|------|
| Shared library | `qfr_ribbon` |
| Adapter (static) | `qfr_qte` |
| Demo | `qfr_demo` |
| Tests | `qfr_tests`, `qfr_qat_tests` |
| Imported targets | `QFluentRibbon::ribbon`, `QFluentRibbon::qte` |

Consumers:

```cmake
find_package(QFluentRibbon REQUIRED)
target_link_libraries(app PRIVATE QFluentRibbon::ribbon)

# To drive skinning from QTE, request the qte component for the ready-made
# adapter (the core library does not link QTE).
find_package(QFluentRibbon REQUIRED COMPONENTS qte)
target_link_libraries(app PRIVATE QFluentRibbon::ribbon QFluentRibbon::qte)
```

See also: [hci-dpi-checklist.md](hci-dpi-checklist.md).
