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
	this->texture_names = protocolParams.texture_names;
	this->texture_ids = protocolParams.texture_ids;
	this->texture_list = protocolParams.texture_list;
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

	texture_ids.clear();
	texture_names.clear();

	this->_load_textures(TEXTURE_CSV_FILE, &texture_ids, &texture_names);
	char buf[1000];
	for (int i = 0; i < texture_ids.size(); i++)
	{
		sprintf(buf, "%u: %s", texture_ids[i], texture_names[i].c_str());
		texture_list.push_back(string(buf));
	}

	sprintf(buf, "loaded %I64d texture ids, %I64d texture names", texture_ids.size(), texture_names.size());
	logInfo(buf);
}

void ProtocolParameters::_load_textures(const char * filename, vector<unsigned int> * _texture_ids, vector<string> * _texture_names)
{
	ifstream is(filename);
	string line;
	stringstream ss;
	string s, sf;
	
	unsigned int id;

	while (getline(is, line)) {
		if (line.size() > 1) {
			stringstream ss(line);
			ss >> id;
			sf = "";
			while (ss >> s)
				sf += s + " ";
			sf.erase(sf.begin(), sf.begin() + 1);  // removing first comma
			sf.erase(sf.end() - 1);  // removing last space
			// logInfo(sf.c_str());
			_texture_ids->push_back(id);
			_texture_names->push_back(string(sf));
		}
	}
	is.close();
}
