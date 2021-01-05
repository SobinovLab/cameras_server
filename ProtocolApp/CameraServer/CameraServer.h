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

// in msec
#define RESPONSE_WAIT_TIMEOUT 1000


class CameraServerUpdates
{
public:
	CameraServerUpdates();
	~CameraServerUpdates();

	//-------- Settings
	std::atomic<double> framerate;
	std::atomic<bool> framerateUpdate;

	std::atomic<double> recordingPeriod;
	std::atomic<bool> recordingPeriodUpdate;

	std::atomic<int> referenceCamera;
	std::atomic<bool> referenceCameraUpdate;

	//std::atomic<CString> outputDirectory; standard strings are not available for atomic
	std::atomic<bool> outputDirectoryUpdate;

	std::atomic<double> gain;
	std::atomic<int> gainType;
	std::atomic<bool> gainUpdate;

	std::atomic<double> exposure;
	std::atomic<int> exposureType;
	std::atomic<bool> exposureUpdate;

	//-------- record
	std::atomic<bool> prepareRecording;

	std::atomic<bool> startRecording;
	std::atomic<int> trialNumber;

	std::atomic<bool> captureSingleImage;
	std::atomic<bool> breakRecording;

	//-------- success code returned to client
	std::atomic<int> success;
	std::atomic<bool> successUpdate;

	virtual void reset();

};

class CameraCommunicatorSImpl final : public CameraCommunicatorS::Service
{
public:
	explicit CameraCommunicatorSImpl(CameraServerUpdates* csu_, CEdit* serverStatusGuiEdt, CEdit* serverLogGuiEdt);

	Status SetFramerate(ServerContext* context, const SetFramerateRequest* setFramerateRequest, SimpleResponse* sr);
	Status SetRecordingPeriod(ServerContext* context, const SetRecordingPeriodRequest* setRecordingPeriodRequest, SimpleResponse* sr);
	Status SetReferenceCamera(ServerContext* context, const SetReferenceCameraRequest* setReferenceCameraRequest, SimpleResponse* sr);
	Status SetDirectory(ServerContext* context, const SetDirectoryRequest* sdirr, SimpleResponse* sr);
	Status SetGain(ServerContext* context, const SetGainRequest* sgair, SimpleResponse* sr);
	Status SetExposure(ServerContext* context, const SetExposureRequest* sexpr, SimpleResponse* sr);

	Status PrepareRecording(ServerContext* context, const SimpleRequest* srq, SimpleResponse* sr);
	Status StartRecording(ServerContext* context, const SimpleRequest* srq, SimpleResponse* sr);
	Status CaptureSingleImage(ServerContext* context, const SimpleRequest* srq, SimpleResponse* sr);
	Status BreakRecording(ServerContext* context, const SimpleRequest* srq, SimpleResponse* sr);

private:
	CEdit* serverStatusGuiEdt;
	CEdit* serverLogGuiEdt;

	void setServerStatusGui(CString status);
	void appendServerLog(CString text);

	CameraServerUpdates* csu;
};


class CameraServer
{
public:
	CameraServer();
	virtual ~CameraServer();

	virtual void run();
	virtual void stop();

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

