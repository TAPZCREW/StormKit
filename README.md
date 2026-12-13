# StormKit

<div align="center">
  <img src="icons/icon.png" alt="Logo StormKit" width="200" height="200"/>
</div>

<div align="center">
  <img src="https://img.shields.io/badge/License-LGPLv3-blue.svg" alt="Logo StormKit" href="https://opensource.org/licenses/lgpl-3-0"/>
</div>

<h2 align="center"><em>My personal C++ toolkit</em></h2>

## Project Health

[![Codacy Badge](https://app.codacy.com/project/badge/Grade/2dd182e2c2b74ea2ada2384c96e9304d)](https://app.codacy.com/gh/TapzCrew/StormKit/dashboard?utm_source=gh&utm_medium=referral&utm_content=&utm_campaign=Badge_grade)


Every push to `develop` builds and tests the 20 combinations of the
[CI matrix](.github/ci-matrix.json): LLVM clang on three platforms, libc++ or
libstdc++ on linux, libc++ or msstl on windows, static and shared libraries,
debug and releasedbg modes.

| Platform | Compiler | Standard library | Sanitizers (ASan + UBSan) | Status |
| --- | --- | --- | --- | --- | 
| linux (ubuntu-26.04, x64) | LLVM clang 24 | libc++ |  all combinations | ![](https://img.shields.io/badge/dynamic/json?url=https://raw.githubusercontent.com%2FTapzCrew%2FStormKit%2Fci-status%2Flinux-llvm-libcxx.json&query=$.badge&label=%20&link=https://github.com%2FTapzCrew%2FStormKit%2Factions%2Fworkflows%2Fci.yml) |
| linux (ubuntu-26.04, x64) | LLVM clang 24 | libstdc++ | all combinations | ![](https://img.shields.io/badge/dynamic/json?url=https://raw.githubusercontent.com%2FTapzCrew%2FStormKit%2Fci-status%2Flinux-llvm-libstdcxx.json&query=$.badge&label=%20&link=https://github.com%2FTapzCrew%2FStormKit%2Factions%2Fworkflows%2Fci.yml) |
| windows (windows-2025, x64) | LLVM clang 24 | libc++ | releasedbg only | ![](https://img.shields.io/badge/dynamic/json?url=https://raw.githubusercontent.com%2FTapzCrew%2FStormKit%2Fci-status%2Fwindows-llvm-libcxx.json&query=$.badge&label=%20&link=https://github.com%2FTapzCrew%2FStormKit%2Factions%2Fworkflows%2Fci.yml) |
| windows (windows-2025, x64) | LLVM clang 24 | msstl | none | ![](https://img.shields.io/badge/dynamic/json?url=https://raw.githubusercontent.com%2FTapzCrew%2FStormKit%2Fci-status%2Fwindows-llvm-msstl.json&query=$.badge&label=%20&link=https://github.com%2FTapzCrew%2FStormKit%2Factions%2Fworkflows%2Fci.yml) |
| macos (xcode-27, arm64) | LLVM clang 24 | libc++ | all combinations | ![](https://img.shields.io/badge/dynamic/json?url=https://raw.githubusercontent.com%2FTapzCrew%2FStormKit%2Fci-status%2Fmacos-llvm-libcxx.json&query=$.badge&label=%20&link=https://github.com%2FTapzCrew%2FStormKit%2Factions%2Fworkflows%2Fci.yml) |
