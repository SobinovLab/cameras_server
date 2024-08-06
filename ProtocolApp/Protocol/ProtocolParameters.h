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
	const std::string global_default_directory = "C:/PrehensionProtocol/";
	const std::string global_default_pp_filename = "cameras_protocol_parameters.json";
	// default json file that populates ProtocolParameters
	std::string default_protocol_parameters_json = "./configuration/protocol_parameters.json";

public:
	ProtocolParameters();
	virtual ~ProtocolParameters();

	virtual void init();

	bool identify_pc(std::string& pc);

	int load_json();
	int load_json(std::string filename);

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

	bool autostart = false;

	int trialNum = 0;
	int timestamp = 0;

	std::vector<ProtocolParametersPreset> presets;


};