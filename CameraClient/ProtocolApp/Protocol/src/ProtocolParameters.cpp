#include "ProtocolParameters.h"

ProtocolParameters::ProtocolParameters()
{
	init();
}

ProtocolParameters::ProtocolParameters(const ProtocolParameters & protocolParams)
{
	this->maxWaitTime = protocolParams.maxWaitTime;
	this->framerate = protocolParams.framerate;
	this->exposure = protocolParams.exposure;
	this->gain = protocolParams.gain;

	this->cc_serverIp = protocolParams.cc_serverIp;
	this->cc_port = protocolParams.cc_port;
	this->cc_framerate = protocolParams.cc_framerate;
	this->cc_recordingPeriod = protocolParams.cc_recordingPeriod;
}

ProtocolParameters::~ProtocolParameters()
{
}

void ProtocolParameters::init()
{
	maxWaitTime = 10000; //msec
	framerate = 100;
	exposure = 2500;
	gain = 20;

	cc_serverIp = "localhost";
	cc_port = 63874;
	cc_framerate = 100;
	cc_recordingPeriod = 25;
}
