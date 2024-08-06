#include "ProtocolParameters.h"

using namespace std;
using json = nlohmann::json;

ProtocolParameters::ProtocolParameters()
{
	init();
}

bool ProtocolParameters::identify_pc(std::string& pc)
{
	if (!Directories::grep_one(global_default_directory, regex("PC=.*"), pc))
		return false;

	if (pc.size() > 3)
		pc = pc.substr(3);
	else
		pc = "";

	return true;
}

int ProtocolParameters::load_json()
{
	string gdppj, pc;
	if (identify_pc(pc))
		gdppj = global_default_directory + pc + "/" + global_default_pp_filename;
	else
		gdppj = global_default_directory + global_default_pp_filename;

	if (Directories::path_exists(gdppj))
		return load_json(gdppj);
	return load_json(default_protocol_parameters_json);
}

int ProtocolParameters::load_json(std::string filename)
{
	string buf;

	// load settings file
	ifstream ifs(filename);
	if (ifs.fail()) {
		buf = "Could not open protocol parameters JSON file: " + filename + ". Check if it exists.";
		logError(buf.c_str());
		return -1;
	}
	buf = "Loading protocol parameters JSON file: " + filename + ".";
	logInfo(buf.c_str());

	// parse it
	json pp_json;
	try
	{
		pp_json = json::parse(ifs);
	}
	catch (const json::parse_error& e)
	{
		buf = "Parse error during protocol parameters JSON file read: " + string(e.what());
		logError(buf.c_str());
		return -2;
	}

	exposure = pp_json.value("exposure", exposure).c_str();
    gain = pp_json.value("gain", gain).c_str();
    outputFolder = pp_json.value("outputFolder", outputFolder).c_str();
	cs_serverIp = pp_json.value("ip", cs_serverIp).c_str();
	cs_port = pp_json.value("port", cs_port);
	cs_framerate = pp_json.value("framerate", cs_framerate);
	cs_recordingPeriod = pp_json.value("recordingPeriod", cs_recordingPeriod);
    camera_configs_dir = pp_json.value("camera_configs_dir", camera_configs_dir);
	autostart = pp_json.value("autostart", autostart);

    // presets
	presets.clear();
	if (pp_json.find("presets") != pp_json.end()) {
		json presets_json = pp_json.at("presets");
		for (auto& pj : presets_json.items()) {
			ProtocolParametersPreset ppp;
			try {
				ppp.ip = pj.value().at("ip");
				ppp.outputFolder = pj.value().at("outputFolder");
				ppp.name = pj.key();
			}
			catch (const json::exception& e)
			{
				buf = "Error reading a preset entry of json file. Using defaults." + string(e.what());
				logWarning(buf.c_str());
			}
			if (!ppp.name.empty()) {
				presets.push_back(ppp);
			}
		}
	}

	return 0;
}

ProtocolParameters::~ProtocolParameters()
{
}

void ProtocolParameters::init()
{
	if (load_json() < 0) {
		logWarning("Error during loading of default protocol parameters file. Using hardcoded values.");
	}
}
