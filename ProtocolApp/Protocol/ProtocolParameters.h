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

#include <nlohmann/json.hpp>

#include "Logger.h"
#include "Directories.h"


typedef struct ProtocolParametersPreset_
{
	std::string name;
	std::string outputFolder;
	std::string ip;
} ProtocolParametersPreset;


class ProtocolParameters
{
private:
	// attempt to load this one before loading the local relative copy
	const std::string global_default_protocol_parameters_json = "C:/PrehensionProtocol/cameras_protocol_parameters.json";
	// default json file that populates ProtocolParameters
	std::string default_protocol_parameters_json = "./configuration/protocol_parameters.json";

public:
	ProtocolParameters();

	int load_json();
	int load_json(std::string filename);

	virtual ~ProtocolParameters();
	/**
	*   Protocol Parameters
	*/
	// default camera modes
	double cs_framerate = 50;
	double cs_recordingPeriod = 10;
	// as string to allow "auto", etc
	CString exposure = "2500";  //microseconds
	CString gain = "20";

	CString outputFolder = "./data/";

	// server configuration
	CString cs_serverIp = "localhost";
	long cs_port = 63874;

	std::string camera_configs_dir = "./configuration/";

	int trialNum = 0;

	std::vector<ProtocolParametersPreset> presets;

	virtual void init();


};