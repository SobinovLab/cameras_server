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


class ProtocolParameters
{
	public:
		ProtocolParameters();
		ProtocolParameters(const ProtocolParameters & protocolParams);
		virtual ~ProtocolParameters();
		/**
		*   Protocol Parameters
		*/
		CString exposure;  //microseconds
		CString gain;

		CString outputFolder;

		// server configuration
		CString cs_serverIp;
		long cs_port;
		double cs_framerate;
		double cs_recordingPeriod;

		int trialNum;

		std::vector<CString> cs_presets;
		std::vector<std::string> cs_preset_IPs;

		virtual void init();

	private:

};