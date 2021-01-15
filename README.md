# Cameras Server

TODO update.

GUI for controlling FLIR cameras.

The control can be local (from the GUI) or through a network connection. The program allows capturing of a single image from a camera, continuous recording from a camera, synchronized recording from multiple cameras.

## Software Architecture

The GUI is controlled by ProtocolAppDlg, which is executing commands contained in Protocol and monitors the CameraServer. Protocol maintains parameters, which are hard-connected to the interface fields, directories and FlirCameras API.

### ProtocolAppDlg and GUI

The cameras initialization is controlled by Init System and Release System. The functions triggered by clicking buttons can be found in the `BEGIN_MESSAGE_MAP` structure of the ProtocolAppDlg.cpp. The list on the right of these buttons is populated by the cameras that were detected, it is selectable, and selection can be additionally controlled by Select All and Deselect buttons. Set Reference button identifies the camera in the list as a trigger-reference camera to the system, and shows it in the list with `<-- ref` text. You can have no reference camera if the reference camera is controlled by a different computer.

Camera settings are directly linked to variables in m_protocol.params, and updated (via `UpdateData(FromControlsToVariables)`) before each capture starts and on Enter (Return) keyboard button press. Gain can be set to a positive value or auto, exposure can be set to auto or a value in microseconds.

Capture always occurs in a separate thread (`cameraCaptureThread`) and prevents other captures from starting. There are three capturing modes defined: Capture Single Frame (captures a frame from each camera), Capture One Camera (captures images from a single camera selected in the list), Trial Capture (captures synchronized images from all cameras via a reference trigger camera). Break button can be used to prematurely stop any recording.

When Start server button is pressed, two threads are spawned: `cameraServerThread` and `cameraServerMonitorThread`. The first one runs the server itself (`CameraServer::run`), the other one monitors the shared variables with the server and when they update, updates the GUI and parameters (`CProtocolAppDlg::cameraServerMonitor`). Shared variables are made using `atomic` templates.

### Protocol and running cameras

The Protocol class wraps the cameras to be controlled from the GUI. For the purposes of this program, Protocol should only have one instance. Experimental parameters are defined in the `params` variable that are declared in `ProtocolParameters.h`.

Experimental directory is created within `params.outputFolder` with as a `experiment_<DATETIME>`. All images captured by the cameras are stored within those folders. The parameters of cameras (exposure and gain) are set every time before the capture function is called, but after the cameras are initialized. See [API source code](https://github.com/nishbo/spinnaker_api_class) README and code comments to learn about it in more detail.

### Server

The server follows the simple gRPC architecture. CameraServerUpdates class defines the information received from the client. CameraServer changes the interface variables of Status and Log when it starts/stops and receives data.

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
