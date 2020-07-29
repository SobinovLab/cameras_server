# Cameras Server

Code for controlling FLIR cameras via a gRPC connection.

## Build on Windows

Required: Visual Studio 2019 with C++ development, .NET desktop development, Visual++ ATL, Visual++ MFC and MFC libraries for x64.

1. Install [vcpkg](https://github.com/microsoft/vcpkg) package installation system for Windows. Integrate it with Visual Studio:

```
>bootstrap-vcpkg.bat -disableMetrics
>vcpkg integrate install 
```

2. Using vcpkg install [gRPC](https://github.com/grpc/grpc) messenger system, for most projects we need x64 architecture, therefore the `--triplet` option. [CPP manual](https://github.com/grpc/grpc/tree/master/src/cpp).

```
vcpkg install grpc --triplet x64-windows
```

3. Spinnaker [FULL SDK versions 1.29](https://flir.app.boxcn.net/v/SpinnakerSDK/folder/113206835923). Versions 2.? are not compatible and lead to problems with camera initialization (C++) and naming (Python).

4. Our [API source code](https://github.com/nishbo/spinnaker_api_class). By default, that repo should be downloaded to the same folder as this, e.g.: `C:\Repositories\cameras_server\` and `C:\Repositories\spinnaker_api_class\`.

5. Build x64 RELEASE version.

## Notes on making a new project with gRPC

### Build errors

`Please compile grpc with _WIN32_WINNT of at least 0x600 (aka Windows Vista)`:

Either add `#include targetver.h` before the `#include "grpcpp/grpcpp.h"` or specify the Windows version: `#define _WIN32_WINNT 0x0A00 // Windows 10`.

## Recommended reading:

* [What is gRPC](https://www.grpc.io/docs/what-is-grpc/introduction/)
* [Protocol buffers](https://developers.google.com/protocol-buffers/docs/overview) and specifically the [Proto3 version](https://developers.google.com/protocol-buffers/docs/proto3).
