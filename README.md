# cameras_client

## Build on Windows

Required: Visual Studio 2019

1. Install [vcpkg](https://github.com/microsoft/vcpkg) package installation system for Windows. Integrate it with Visual Studio:

```
>vcpkg integrate install 
```

2. Using vcpkg install [gRPC](https://github.com/grpc/grpc) messenger system, for most projects we need x64 architecture, therefore the `--triplet` option. [CPP manual](https://github.com/grpc/grpc/tree/master/src/cpp).

```
vcpkg install grpc --triplet x64-windows
```

3.


## Notes on making a new project with gRPC

### Build errors

`Please compile grpc with _WIN32_WINNT of at least 0x600 (aka Windows Vista)`:

Either add `#include targetver.h` before the `#include "grpcpp/grpcpp.h"` or specify the Windows version: `#define _WIN32_WINNT 0x0A00 // Windows 10`.

## Recommended reading:

* [What is gRPC](https://www.grpc.io/docs/what-is-grpc/introduction/)
* [Protocol buffers](https://developers.google.com/protocol-buffers/docs/overview) and specifically the [Proto3 version](https://developers.google.com/protocol-buffers/docs/proto3).
