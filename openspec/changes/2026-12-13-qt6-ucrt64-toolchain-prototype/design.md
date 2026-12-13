# Design: Qt 6 UCRT64 toolchain smoke test

## Toolchain candidate

- Windows x64
- MSYS2 UCRT64
- GCC C++20
- CMake + Ninja
- Qt 6.11+ Base, Declarative/Quick and Quick Controls

The MSYS2 package repository publishes a UCRT64 Qt Declarative package containing Qt Quick, Qt Quick Controls and CMake package metadata. The candidate package version must be captured from the runner rather than assumed from this design.

## Prototype

Place the isolated CMake/QML project in `experiments/qt6-ucrt64-smoke`. It should:
- use `find_package(Qt6 ... COMPONENTS Quick QuickControls2)`;
- set `CMAKE_CXX_STANDARD 20`;
- register a QML module with `qt_add_qml_module`;
- load a minimal QML ApplicationWindow;
- support `--smoke-test`, setting `QT_QPA_PLATFORM=offscreen` and `QT_QUICK_BACKEND=software` before constructing QGuiApplication.

## CI

Use a Windows runner with MSYS2 UCRT64. Install CMake, Ninja, GCC, Qt6 Base, Qt6 Declarative and Qt6 ShaderTools. Configure/build with CMake and run the smoke test with the offscreen platform plugin.

## Decision criteria

A passing smoke test proves the candidate Qt toolchain can compile and load a QML application. It does not prove production packaging or graphics interop. If it passes, prefer a unified UCRT64 toolchain for both the Qt application and scrcpy engine unless a later D3D11/Qt interop test or deployment requirement demonstrates a material blocker.

## Licensing

Qt modules are dual-licensed; the selected Qt package metadata lists LGPL-3.0 with the Qt GPL exception and other component licenses. Any release must include Qt notices and satisfy the chosen LGPL/commercial licensing obligations. This is part of the third-party distribution review, not waived by using MSYS2 packages.


## Prototype result (2026-12-13)

Windows CI run 49078320747 succeeded. It built and loaded the QML smoke project with Qt Base 6.12.1-2, Qt Declarative 6.12.1-1, Qt ShaderTools 6.12.1-1, GCC 16.2.0, CMake 4.5.1 and Ninja 1.13.2 under MSYS2 UCRT64. Exact installed package versions and the full package list are recorded in the CI artifact and `audit/ci-result.md`.

This makes UCRT64 the leading candidate for a unified Qt + scrcpy toolchain. Final selection remains gated on the scrcpy executable runtime smoke, packaging, LGPL review and a small in-process engine prototype.
