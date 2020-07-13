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
		long maxWaitTime;  //msecs
		double framerate;  //fps
		double exposure;  //microseconds
		double gain;
		vector<string> texture_names;
		vector<unsigned int> texture_ids;
		vector<string> texture_list;

		virtual void init();

	private:
		virtual void _load_textures(const char* filename, vector<unsigned int> * _texture_ids, vector<string> * _texture_names);

};