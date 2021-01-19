#include "ProtocolParameters.h"

using namespace std;

ProtocolParameters::ProtocolParameters()
{
	init();
}

ProtocolParameters::ProtocolParameters(const ProtocolParameters & protocolParams)
{
	this->exposure = protocolParams.exposure;
	this->gain = protocolParams.gain;
	this->outputFolder = protocolParams.outputFolder;

	this->cs_serverIp = protocolParams.cs_serverIp;
	this->cs_port = protocolParams.cs_port;
	this->cs_framerate = protocolParams.cs_framerate;
	this->cs_recordingPeriod = protocolParams.cs_recordingPeriod;
	this->cs_presets = protocolParams.cs_presets;
	this->cs_preset_IPs = protocolParams.cs_preset_IPs;
}

ProtocolParameters::~ProtocolParameters()
{
}

void ProtocolParameters::init()
{
	exposure = "2500";
	gain = "20";
	outputFolder = "./data/";

	cs_serverIp = "localhost";
	cs_port = 63874;
	cs_framerate = 50;
	cs_recordingPeriod = 10;

	trialNum = 0;

	cs_presets = {"PC2", "PC3", "Anton"};
	cs_preset_IPs = { "205.208.87.188" , "205.208.63.128" , "localhost" };
}
