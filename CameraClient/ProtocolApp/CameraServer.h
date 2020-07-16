#pragma once

#include <atomic>

#include <grpc/grpc.h>
#include <grpcpp/server.h>
#include <grpcpp/server_builder.h>
#include <grpcpp/server_context.h>
#include <grpcpp/security/server_credentials.h>

#include "cameras_messages.grpc.pb.h"
#include "cameras_messages.pb.h"

using grpc::Server;
using grpc::ServerBuilder;
using grpc::ServerContext;
using grpc::ServerReader;
using grpc::ServerReaderWriter;
using grpc::ServerWriter;
using grpc::Status;


class CameraServerUpdates
{
public:
	CameraServerUpdates();
	~CameraServerUpdates();

	std::atomic<double> framerate;
	std::atomic<bool> framerateUpdate;

	virtual void reset();

};

class CameraCommunicatorSImpl final : public CameraCommunicatorS::Service
{
public:
	explicit CameraCommunicatorSImpl(CameraServerUpdates* csu_);

	Status SetFramerate(ServerContext* context, 
		const SetFramerateRequest* setFramerateRequest, 
		SetFramerateResponse* setFramerateResponse);

private:
	CameraServerUpdates* csu;
};


class CameraServer
{
public:
	CameraServer();
	virtual ~CameraServer();

	virtual void run();
	virtual void stop();

	std::atomic<bool> stopServer;
	CEdit* serverStatusGuiEdt;
	CEdit* serverLogGuiEdt;

	CameraServerUpdates csu;

	CString ip;
	long port;

private:
	std::unique_ptr<Server> server;

	void setServerStatusGui(CString status);
	void appendServerLog(CString text);
};

