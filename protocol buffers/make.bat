Rem System-specific variables, specify for your system
if exist C:/Repositories/vcpkg/ (
set protoc=C:/Repositories/vcpkg/installed/x64-windows/tools/protobuf/protoc.exe
set grpc_cpp_plugin=C:/Repositories/vcpkg/installed/x64-windows/tools/grpc/grpc_cpp_plugin.exe
) else (
if exist C:/Repositories/vcpkg-master/ (
set protoc=C:/Repositories/vcpkg-master/installed/x64-windows/tools/protobuf/protoc.exe
set grpc_cpp_plugin=C:/Repositories/vcpkg-master/installed/x64-windows/tools/grpc/grpc_cpp_plugin.exe
) else (
echo "VCPKG not found. Aborting."
exit
)
)

Rem Where to output
set output_for_client=../../stereognosis_protocol_main/ProtocolApp/cameras
set output_for_server=../ProtocolApp/CameraServer
set output_local=.

if exist C:/Repositories/vcpkg/ (
Rem Builds message definitions
%protoc% cameras_messages.proto --cpp_out=%output_for_client% --cpp_out=%output_for_server%
Rem Builds the service
%protoc% cameras_messages.proto --plugin=protoc-gen-grpc=%grpc_cpp_plugin% --grpc_out=%output_for_client% --grpc_out=%output_for_server%
)
%protoc% cameras_messages.proto --cpp_out=%output_local%
%protoc% cameras_messages.proto --plugin=protoc-gen-grpc=%grpc_cpp_plugin% --grpc_out=%output_local%
