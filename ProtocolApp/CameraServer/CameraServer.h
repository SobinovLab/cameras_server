#pragma once

#include <atomic>

#include <grpc/grpc.h>
#include <grpcpp/server.h>
#include <grpcpp/server_builder.h>
#include <grpcpp/server_context.h>
#include <grpcpp/security/server_credentials.h>

#include "Times.h"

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

	//-------- Settings
	std::atomic<double> framerate;
	std::atomic<bool> framerateUpdate = false;

	std::atomic<double> recordingPeriod;
	std::atomic<bool> recordingPeriodUpdate = false;

	std::atomic<int> referenceCamera;
	std::atomic<bool> referenceCameraUpdate = false;

	//std::atomic<CString> outputDirectory; standard strings are not available for atomic
	std::atomic<bool> outputDirectoryUpdate = false;

	std::atomic<double> gain;
	std::atomic<int> gainType;
	std::atomic<bool> gainUpdate = false;

	std::atomic<double> exposure;
	std::atomic<int> exposureType;
	std::atomic<bool> exposureUpdate = false;

	//-------- record
	std::atomic<bool> prepareRecording = false;

	std::atomic<bool> startRecording = false;
	std::atomic<int> trialSubNumber;
	std::atomic<int> trialNumber;

	std::atomic<int> timestamp;
	std::atomic<bool> timestampUpdate = false;

	std::atomic<bool> captureSingleImage = false;
	std::atomic<bool> breakRecording = false;
	std::atomic<bool> doneSavingRequest = false;

	std::atomic<bool> syncTrialStart = false;
	std::atomic<bool> syncTrialEnd = false;

	//-------- success code returned to client
	std::atomic<int> success;
	std::atomic<bool> successUpdate = false;
	std::atomic<int> responseWaitTimeout = 1;  // in seconds

	virtual void reset();

};

class CameraCommunicatorSImpl final : public CameraCommunicatorS::Service
{
public:
	explicit CameraCommunicatorSImpl(CameraServerUpdates* csu_, CEdit* serverStatusGuiEdt, CEdit* serverLogGuiEdt);

	Status SetTimestamp(ServerContext* context, const SetTimestampRequest* setTimestampRequest, SimpleResponse* sr);

	Status SetFramerate(ServerContext* context, const SetFramerateRequest* setFramerateRequest, SimpleResponse* sr);
	Status SetRecordingPeriod(ServerContext* context, const SetRecordingPeriodRequest* setRecordingPeriodRequest, SimpleResponse* sr);
	Status SetReferenceCamera(ServerContext* context, const SetReferenceCameraRequest* setReferenceCameraRequest, SimpleResponse* sr);
	Status SetDirectory(ServerContext* context, const SetDirectoryRequest* sdirr, SimpleResponse* sr);
	Status SetGain(ServerContext* context, const SetGainRequest* sgair, SimpleResponse* sr);
	Status SetExposure(ServerContext* context, const SetExposureRequest* sexpr, SimpleResponse* sr);

	Status PrepareRecording(ServerContext* context, const SimpleRequest* srq, SimpleResponse* sr);
	Status StartRecording(ServerContext* context, const StartRecordingRequest* srq, SimpleResponse* sr);
	Status CaptureSingleImage(ServerContext* context, const SimpleRequest* srq, SimpleResponse* sr);
	Status BreakRecording(ServerContext* context, const SimpleRequest* srq, SimpleResponse* sr);
	Status AreYouDoneSaving(ServerContext* context, const SimpleRequest* srq, SimpleResponse* sr);
	Status SyncMessageTrialStart(ServerContext* context, const Empty* eq, Empty* es);
	Status SyncMessageTrialEnd(ServerContext* context, const Empty* eq, Empty* es);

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

