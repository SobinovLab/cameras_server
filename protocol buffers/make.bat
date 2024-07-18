@echo off

Rem System-specific variables, specify for your system
set "path_exists=1"

Rem vcpkg location 1
if exist "C:\repos\vcpkg\" (
    set "protoc=C:\repos\vcpkg\installed\x64-windows\tools\protobuf\protoc.exe"
    set "grpc_cpp_plugin=C:\repos\vcpkg\installed\x64-windows\tools\grpc\grpc_cpp_plugin.exe"
    set "grpc_csharp_plugin=C:\repos\vcpkg\installed\x64-windows\tools\grpc\grpc_csharp_plugin.exe"
) else (
    Rem vcpkg location 2
    if exist "C:\Repositories\vcpkg-master\" (
        set "protoc=C:\Repositories\vcpkg-master\installed\x64-windows\tools\protobuf\protoc.exe"
        set "grpc_cpp_plugin=C:\Repositories\vcpkg-master\installed\x64-windows\tools\grpc\grpc_cpp_plugin.exe"
        set "grpc_csharp_plugin=C:\Repositories\vcpkg-master\installed\x64-windows\tools\grpc\grpc_csharp_plugin.exe"
    ) else (
        Rem vcpkg location 3
        if exist "C:\Repositories\vcpkg\" (
            set "protoc=C:\Repositories\vcpkg\installed\x64-windows\tools\protobuf\protoc.exe"
            set "grpc_cpp_plugin=C:\Repositories\vcpkg\installed\x64-windows\tools\grpc\grpc_cpp_plugin.exe"
            set "grpc_csharp_plugin=C:\Repositories\vcpkg\installed\x64-windows\tools\grpc\grpc_csharp_plugin.exe"
        ) else (
            Rem case where no vcpkg found in the expected locations
            set "path_exists=0"
            echo "VCPKG not found. Aborting."
            exit /b
        )
    )
)

Rem Where to output
set output_for_client=../../stereognosis_protocol_main/ProtocolApp/cameras
set output_for_server=../ProtocolApp/CameraServer
set output_local=.

if "%path_exists%"=="1" (
	Rem Builds message definitions
	%protoc% cameras_messages.proto --cpp_out=%output_for_client% --cpp_out=%output_for_server%
	Rem Builds the service
	%protoc% cameras_messages.proto --plugin=protoc-gen-grpc=%grpc_cpp_plugin% --grpc_out=%output_for_client% --grpc_out=%output_for_server%
)

Rem Build local copy
%protoc% cameras_messages.proto --cpp_out=%output_local%
%protoc% cameras_messages.proto --plugin=protoc-gen-grpc=%grpc_cpp_plugin% --grpc_out=%output_local%

pause