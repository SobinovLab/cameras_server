# Cameras Server

A program for controlling FLIR cameras locallythrough a GUI and using remote gRPC-based client.

The control can be local (from the GUI) or through a network connection, or mixed. The program allows capturing of a single image from a camera, continuous recording from a camera, synchronized recording from multiple cameras on multiple PCs.

## Output Directory Structure

*Output Folder:* has the name of the base directory where the experiment session directory will be saved. For example, if Output Folder is "E:\camera_data\", the images will be saved into _subfolders_ of "E:\camera_data\experiment_<DATETIME>", where <DATETIME> is formatted "YYYY_mm_dd_HH_MM_SS" at the time of camera intialization. 

Single frame images are saved into "single_frame_capture_<DATETIME>" folder, with stamp corresponding to the time of capture. Filenames are "<CAMERA_NAME>.jpeg".

One camera capture happens into folder "oc_<CAMERA_NAME>\_<DATETIME>". Filenames are formatted by default: "<CAMERA_NAME>\_<SPINTIME_MS>_image<SPIN_FRAMENUM>.jpeg". Together with the images, a CSV file is created, which lists all captured images with their <SPIN_FRAMENUM>, <SPINTIME_MS> and <WINTIME_MS>, which are the sequential number of the frame from the start of capture, time of capture using Spinnaker clock in milliseconds, and windows time using chrono steady clock in milliseconds.

Trial capture saves images from multiple cameras into "<CAMERA_NAME>/trial<TRIAL_NUMBER>". Filenames are formatted by default. A CSV is created for each camera.

A log is kept in the "data" folder in the same folder as the executable. It contains general logging information on setting camera settings, start/end of capture, warnings and other.

## GUI

This section contains a description of GUI elements.

### Camera System

This section deals with interacting with performing the protocol, starting and ending recordings.

*Init System* - connects to the system instance of Spinnaker interface and loads the list of connected cameras. Has to be pressed before the cameras can be used. Simulates press on "Check USB3" button.

*Release System* - releases the instance and connected cameras. Automatically run if the window is closed.

*Set Reference* - identifies a certain camera as the reference camera. During a continuous recording, this camera will be sending a periodic pulse that will trigger image capture on all other cameras. The periodicity is set by the framerate. Only one camera of the total connected system should be set as a reference camera. In case of several PCs, it will be set only on one PC.

*Select All* and *Deselect* - operations with the Cameras list.

The following buttons relate to capturing images. Capture right now saves the images into a 75% quality JPEG. It is a default option, faster than capturing into a lossless PNG and no noticeable difference from 100% JPEG.

All images are saved into folders with the following structure. Base directory+

*Capture Single Frame* - captures a frame from each of initialized cameras.

*Capture One Camera* - starts a continuous capture from the camera that was selected in the list. Parameters of capture are set in Camera Settings field. Can be interrupted using *Break* button or a server message before recording period runs out.

*Capture* - starts a continuous capture from all cameras according to the Camera Settings into a folder marked with *Trial #* (see Output Directory Structure). Can be interrupted using *Break* button or a server message before recording period runs out.

### Camera Settings

*Gain* - arbitrary positive number, higher values make the image brighter.

*Exposure (us)* - the period of time the lightsensitive element is exposed, in microseconds. Longer exposure means brighter picture, but fast movements are more blurred.

*Framerate* - arbitrary positive number. On our FLIR Blackfly S BFS-U3-16S2C-CS the limit over USB3 connection  is 200.

*Period (s)* - maximum recording period. Applies to one camera capture and trial capture.

*Check USB3* - sometimes cameras connected to USB3 slots are still interpreted by Windows as USB2 devices, which limits their maximum recording framerate to approximately 38. The button checks if any cameras were incorrectly initialized as USB2 and gives the user a list of them with the corresponding color of the cable. The cameras need to be released, those cables disconnected and reconnected into the same ports, and cameras initialized again.

### Server

The program can start a gRPC server with messages described in the local "protocol buffers/cameras_messages.proto" file. On proto files, see Recommended Reading. A client can connect to the server and send various configuration commands and initate recordings.

*Preset* - a dropdown menu of configuration presets. Commonly sets *Server IP*, *port* and *Output Folder*. During program start, it scans available IP interfaces and selects the first preset that has its associated IP in the list of IPs available to this computer. In the context of Stereognosis project, it allows automatic setting of parameters on PC2 and PC3.

*Start* and *Stop* - starts and stops the server receiving and executing commands. While the server is running, various status messages will be printed into a log underneath the Status.

## Software Architecture

The GUI is controlled by ProtocolAppDlg, which is executing commands contained in Protocol and monitors the CameraServer. Protocol maintains parameters (ProtocolParameters), which are connected to the interface fields, directories and FlirCameras API.

### ProtocolAppDlg and GUI

The cameras initialization is controlled by Init System and Release System. The functions triggered by clicking buttons can be found in the `BEGIN_MESSAGE_MAP` structure of the ProtocolAppDlg.cpp. The list on the right of these buttons is populated by the cameras that were detected, it is selectable, and selection can be additionally controlled by Select All and Deselect buttons. Set Reference button identifies the camera in the list as a trigger-reference camera to the system, and shows it in the list with `<-- ref` text. You can have no reference camera if the reference camera is controlled by a different computer.

Camera settings are directly linked to variables in m_protocol.params, and updated (via `UpdateData(FromControlsToVariables)` or a `Protocol::updateParamsOnGui`) before each capture starts and on Enter (Return) keyboard button press.

### Protocol and running cameras

The Protocol class wraps the cameras to be controlled from the GUI. For the purposes of this program, Protocol should only have one instance. Experimental parameters are defined in the `params` variable that are declared in `ProtocolParameters`.

Capture starts in the current thread if `Protocol::run...` or `Protocol::capture...` are used and in a a separate member thread (`capturingThread`) if `Protocol::launch...` functions are used. Whenever a capture is happening, an atomic memeber `capturing` is set to True, which prevents new capture from starting.

When server is started, two threads are spawned: `cameraServerThread` and `cameraServerMonitorThread`. The first one runs the server itself (`CameraServer::run`), the other one monitors the shared variables with the server and when they update, updates the GUI and parameters (`CProtocolAppDlg::cameraServerMonitor`). Shared variables are made using `std::atomic` templates.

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

4. Build x64 RELEASE version.

## Known bugs

Sometimes when trying to run the program in a local windows debugger, the  program won't launch and complain about DLLs lacking. Cleaning the build and rebuilding solves the problem.

## Notes on making a new project with gRPC

### Build errors

`Please compile grpc with _WIN32_WINNT of at least 0x600 (aka Windows Vista)`:

Either add `#include targetver.h` before the `#include "grpcpp/grpcpp.h"` or specify the Windows version: `#define _WIN32_WINNT 0x0A00 // Windows 10`.

## Recommended reading:

* [What is gRPC](https://www.grpc.io/docs/what-is-grpc/introduction/)
* [Protocol buffers](https://developers.google.com/protocol-buffers/docs/overview) and specifically the [Proto3 version](https://developers.google.com/protocol-buffers/docs/proto3).
