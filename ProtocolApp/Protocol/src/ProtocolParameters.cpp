#include "ProtocolParameters.h"

ProtocolParameters::ProtocolParameters()
{
	init();
}

ProtocolParameters::ProtocolParameters(const ProtocolParameters & protocolParams)
{
	//this->maxWaitTime = protocolParams.maxWaitTime;
	//this->framerate = protocolParams.framerate;
	this->exposure = protocolParams.exposure;
	this->gain = protocolParams.gain;
	this->outputFolder = protocolParams.outputFolder;

	this->cs_serverIp = protocolParams.cs_serverIp;
	this->cs_port = protocolParams.cs_port;
	this->cs_framerate = protocolParams.cs_framerate;
	this->cs_recordingPeriod = protocolParams.cs_recordingPeriod;
	this->cs_presets = protocolParams.cs_presets;
}

ProtocolParameters::~ProtocolParameters()
{
}

void ProtocolParameters::init()
{
	//maxWaitTime = 10000; //msec
	//framerate = 100;
	exposure = "2500";
	gain = "20";
	outputFolder = "./data/";

	cs_serverIp = "localhost";
	cs_port = 63874;  // or 63875
	cs_framerate = 50;
	cs_recordingPeriod = 10;
	cs_presets = {"PC1 (local)", "PC2", "PC3", "Anton"};
}
