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

}
