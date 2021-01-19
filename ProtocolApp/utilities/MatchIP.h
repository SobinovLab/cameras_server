#pragma once
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
#include <stdio.h>
#include <string>
#include <vector>

#include "Logger.h"

class MatchIP
{
public:
	static bool matchIP(const std::string& ip_addr);
	static int getipv4addr(std::vector<std::string>& addresses);
};

