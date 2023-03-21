#include "Directories.h"

using namespace std;
namespace fs = std::experimental::filesystem;


std::string Directories::nestedDirnamesToString(const std::vector<std::string> nested_dirnames)
{
	string answ = "";
	for (auto dirname : nested_dirnames)
		answ += dirname + "/";
	return answ;
}

int Directories::createDirectory(const std::string dirname, const bool reportExistsCreation)
{
	string buf;
	int answ = 0;

	// if not a drive
	int suc = 1;
	if (dirname.size() > 3 || dirname.size() == 1 || (dirname.size() > 1 && dirname[1] != ':'))
		suc = CreateDirectory(dirname.c_str(), NULL);

	if (suc) {
		if (reportExistsCreation) {
			buf = "Made directory " + dirname + ".";
			logInfo(buf.c_str());
		}
	}
	else {
		DWORD gle = GetLastError();
		switch (gle)
		{
		case ERROR_ALREADY_EXISTS:
			if (reportExistsCreation) {
				buf = "Directory " + dirname + " already exists.";
				logWarning(buf.c_str());
			}
			answ = 1;
			break;
		case ERROR_PATH_NOT_FOUND:
			buf = "One or more intermediate directories in " + dirname + " do not exist; this function will only create the final directory in the path.";
			logError(buf.c_str());
			answ = -1;
			break;
		default:
			buf = "Unknown error with code %d during creation of " + dirname + ".";
			logError(buf.c_str());
			answ = -2;
			break;
		}
	}
	return answ;
}

int Directories::createDirectory(const std::vector<std::string> nested_dirnames, const bool reportExistsCreation)
{
	int answ = 0;
	string buf = "";
	for (string dirname : nested_dirnames) {
		buf += dirname + "/";
		answ = createDirectory(buf, reportExistsCreation);
		if (answ < 0)  // positive are warnings e.g. already existing
			break;
	}
	return answ;
}

std::string Directories::ensureFileDoesNotExist(const std::string _filename)
{
	string filename = _filename;

	// check if file exists
	while (experimental::filesystem::exists(filename)) {
		// adjust it to have another name: filename(NUMBER).csv
		experimental::filesystem::path filepath(filename);

		string ext = filepath.extension().string();
		string basename = filepath.filename().string();
		// replace_extension does not remove the '.'
		if (!ext.empty())
			basename = basename.substr(0, basename.size() - ext.size());

		// check if the name already has a number in the name
		regex filenumber_regex("\\([0-9]+\\)$");
		smatch filenumber_smatch;
		int filenumber = 0;
		if (regex_search(basename, filenumber_smatch, filenumber_regex)) {
			// if exists, replace it w
			basename = regex_replace(basename, filenumber_regex, "");
			string filenumber_s = filenumber_smatch[0].str();
			filenumber_s = filenumber_s.substr(1, filenumber_s.size() - 2); // remove parentheses
			try
			{
				filenumber = stoi(filenumber_s);
			}
			catch (const std::exception&)
			{
				string buf = "Problems extracting file number from " + filename + ".";
				logWarning(buf.c_str());
			}
		}
		filenumber++;

		basename = basename + "(" + to_string(filenumber) + ")" + ext;
		filepath.replace_filename(basename);
		filename = filepath.string();
	}

	return filename;
}

std::string Directories::ensureDirectoryDoesNotExist(const std::string _dirname)
{
	string dirname = _dirname;

	// check if file exists
	while (experimental::filesystem::exists(dirname)) {
		// adjust it to have another name: dirname(NUMBER)

		// check if the name already has a number in the name
		regex filenumber_regex("\\([0-9]+\\)$");
		smatch filenumber_smatch;
		int filenumber = 0;
		if (regex_search(dirname, filenumber_smatch, filenumber_regex)) {
			// if exists, replace it w
			dirname = regex_replace(dirname, filenumber_regex, "");
			string filenumber_s = filenumber_smatch[0].str();
			filenumber_s = filenumber_s.substr(1, filenumber_s.size() - 2); // remove parentheses
			try
			{
				filenumber = stoi(filenumber_s);
			}
			catch (const std::exception&)
			{
				string buf = "Problems extracting dir number from " + dirname + ".";
				logWarning(buf.c_str());
			}
		}
		filenumber++;

		dirname = dirname + "(" + to_string(filenumber) + ")";
	}

	return dirname;
}

std::string Directories::dirname(const std::string& filename)
{
	return fs::absolute(fs::path(filename)).parent_path().string();
}

bool Directories::path_exists(const std::string& path)
{
	return fs::exists(path);
}
