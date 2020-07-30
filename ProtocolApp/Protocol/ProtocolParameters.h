/*********************************************************************
*
* Description:
*    This class manages the input parameters for the protocol
*    The input parameters are mapped in the GUI
*
*********************************************************************/
#pragma once

#include <vector>
#include <string>
#include <iostream>
#include <fstream>
#include <sstream>
#include "Logger.h"

constexpr auto TEXTURE_CSV_FILE = "./configuration/textures.csv";

using namespace std;

class ProtocolParameters
{
	public:
		ProtocolParameters();
		ProtocolParameters(const ProtocolParameters & protocolParams);
		virtual ~ProtocolParameters();
		/**
		*   Protocol Parameters
		*/
		//long maxWaitTime;  //msecs
		//double framerate;  //fps
		CString exposure;  //microseconds
		CString gain;

		CString outputFolder;

		// server configuration
		CString cs_serverIp;
		long cs_port;
		double cs_framerate;
		double cs_recordingPeriod;

		vector<CString> cs_presets;

		virtual void init();

	private:

};