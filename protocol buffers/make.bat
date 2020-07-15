Rem System-specific variables, specify for your system
set protoc=C:/Repositories/vcpkg/installed/x64-windows/tools/protobuf/protoc.exe
set grpc_cpp_plugin=C:/Repositories/vcpkg/installed/x64-windows/tools/grpc/grpc_cpp_plugin.exe

Rem Where to output
set output_for_client=../../stereognosis_protocol_main/ProtocolApp
set output_for_server=../CameraClient/ProtocolApp

Rem Builds message definitions
%protoc% cameras_messages.proto --cpp_out=%output_for_client% --cpp_out=%output_for_server%
Rem Builds the service
%protoc% cameras_messages.proto --plugin=protoc-gen-grpc=%grpc_cpp_plugin% --grpc_out=%output_for_client% --grpc_out=%output_for_server%
