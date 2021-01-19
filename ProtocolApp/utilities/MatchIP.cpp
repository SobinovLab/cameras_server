#include "MatchIP.h"

using namespace std;

#pragma comment(lib, "iphlpapi.lib")
#pragma comment(lib, "ws2_32.lib")

#define MALLOC(x) HeapAlloc(GetProcessHeap(), 0, (x))
#define FREE(x) HeapFree(GetProcessHeap(), 0, (x))

bool MatchIP::matchIP(const std::string& ip_addr)
{
    vector<string> addresses;
    int err = getipv4addr(addresses);
    if (err == 0) {
        for (int i = 0; i < addresses.size(); i++)
            if (ip_addr == addresses[i] ||
                (ip_addr == "localhost" && addresses[i] == "127.0.0.1") ||
                (ip_addr == "127.0.0.1" && addresses[i] == "localhost"))
                return true;
    }
    return false;
}

int MatchIP::getipv4addr(std::vector<std::string>& addresses)
{
    int i;

    /* Variables used by GetIpAddrTable */
    PMIB_IPADDRTABLE pIPAddrTable;
    DWORD dwSize = 0;
    DWORD dwRetVal;
    IN_ADDR IPAddr;

    /* Variables used to return error message */
    LPVOID lpMsgBuf;

    // Before calling AddIPAddress we use GetIpAddrTable to get
    // an adapter to which we can add the IP.
    pIPAddrTable = (MIB_IPADDRTABLE*)MALLOC(sizeof(MIB_IPADDRTABLE));

    if (pIPAddrTable) {
        // Make an initial call to GetIpAddrTable to get the
        // necessary size into the dwSize variable
        if (GetIpAddrTable(pIPAddrTable, &dwSize, 0) ==
            ERROR_INSUFFICIENT_BUFFER) {
            FREE(pIPAddrTable);
            pIPAddrTable = (MIB_IPADDRTABLE*)MALLOC(dwSize);

        }
        if (pIPAddrTable == NULL) {
            printf("Memory allocation failed for GetIpAddrTable\n");
            return -1;
        }
    }
    // Make a second call to GetIpAddrTable to get the
    // actual data we want
    if ((dwRetVal = GetIpAddrTable(pIPAddrTable, &dwSize, 0)) != NO_ERROR) {
        printf("GetIpAddrTable failed with error %d\n", dwRetVal);
        if (FormatMessage(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, NULL, dwRetVal, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),       // Default language
            (LPTSTR)&lpMsgBuf, 0, NULL)) {
            logError((LPTSTR)lpMsgBuf);
            LocalFree(lpMsgBuf);
        }
        return -1;
    }

    for (i = 0; i < (int)pIPAddrTable->dwNumEntries; i++) {
        char ipaddr[20] = "";
        IPAddr.S_un.S_addr = (u_long)pIPAddrTable->table[i].dwAddr;
        inet_ntop(AF_INET, &IPAddr, ipaddr, 20);
        addresses.push_back(string(ipaddr));
        //logInfo(ipaddr);
    }

    if (pIPAddrTable) {
        FREE(pIPAddrTable);
        pIPAddrTable = NULL;
    }

    return 0;
}
