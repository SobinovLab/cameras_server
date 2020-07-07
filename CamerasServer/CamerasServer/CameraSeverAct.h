#pragma once

#include "targetver.h"

#include <grpc/grpc.h>
#include <grpcpp/server.h>
#include <grpcpp/server_builder.h>
#include <grpcpp/server_context.h>
#include <grpcpp/security/server_credentials.h>

#include "cameras_messages.grpc.pb.h"

using grpc::Server;
using grpc::ServerBuilder;
using grpc::ServerContext;
using grpc::ServerReader;
using grpc::ServerReaderWriter;
using grpc::ServerWriter;
using grpc::Status;

class CameraSeverAct final : public FramerateSetter::Service
{
	Status SetFramerate(ServerContext* context, const SetFramerateRequest* setFramerateRequest,
		SetFramerateResponse* setFramerateResponse);
};

