#pragma once

#include <string>
#include <vector>

#define _SILENCE_EXPERIMENTAL_FILESYSTEM_DEPRECATION_WARNING
#include <experimental/filesystem> 

#include "Logger.h"

class Directories
{
public:
	// transforms a vector of strings with names of files and directories into a string
	static std::string nestedDirnamesToString(const std::vector<std::string> nested_dirnames);

	// common function that reports on exceptions if wanted
	static int createDirectory(const std::string dirname, const bool reportExistsCreation = true);
	// create a series of nested directories, all directories are created
	static int createDirectory(const std::vector<std::string> nested_dirnames, const bool reportExistsCreation = true);

	// returns a filename that has incremental markers (N) until no such file exists
	// difference from the directory version - deals with extension
	static std::string ensureFileDoesNotExist(const std::string filename);

	// returns a dirname that has incremental markers (N) until no such dir exists
	static std::string ensureDirectoryDoesNotExist(const std::string dirname);

	static std::string dirname(const std::string& filename);
	static bool path_exists(const std::string& path);
};

