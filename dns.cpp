
#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <cstring>

#pragma comment(lib, "Ws2_32.lib")

using namespace std;

int main()
{
    WSADATA wsaData;

    // 1. Initialize Winsock
    int result = WSAStartup(MAKEWORD(2, 2), &wsaData);

    if (result != 0)
    {
        cout << "WSAStartup failed!" << endl;
        return 1;
    }

    int choice;

    cout << "\n------ DNS LOOKUP PROGRAM ------\n";
    cout << "1. IP Address to Hostname\n";
    cout << "2. Hostname to IP Address\n";
    cout << "Enter your choice: ";

    cin >> choice;

    // OPTION 1: Reverse DNS Lookup
    if (choice == 1)
    {
        char ipAddress[100];

        cout << "Enter IP Address: ";
        cin >> ipAddress;

        sockaddr_in serverAddress{};

        serverAddress.sin_family = AF_INET;

        // Convert IP address to binary format
        result = inet_pton(
            AF_INET,
            ipAddress,
            &serverAddress.sin_addr
        );

        if (result != 1)
        {
            cout << "Invalid IP address!" << endl;
        }
        else
        {
            char hostname[NI_MAXHOST];

            // Convert IP address to hostname
            result = getnameinfo(
                (sockaddr*)&serverAddress,
                sizeof(serverAddress),
                hostname,
                sizeof(hostname),
                NULL,
                0,
                NI_NAMEREQD
            );

            if (result == 0)
            {
                cout << "\nHostname: " << hostname << endl;
            }
            else
            {
                cout << "Reverse DNS lookup failed: "
                     << gai_strerrorA(result) << endl;
            }
        }
    }

    // OPTION 2: Forward DNS Lookup
    else if (choice == 2)
    {
        char hostname[256];

        cout << "Enter Hostname / URL: ";
        cin >> hostname;

        addrinfo hints{};
        addrinfo* resultList = NULL;

        hints.ai_family = AF_INET;
        hints.ai_socktype = SOCK_STREAM;

        // Resolve hostname into IP address
        result = getaddrinfo(
            hostname,
            NULL,
            &hints,
            &resultList
        );

        if (result == 0)
        {
            cout << "\nIP Address(es):\n";

            for (addrinfo* ptr = resultList;
                 ptr != NULL;
                 ptr = ptr->ai_next)
            {
                char ipAddress[INET_ADDRSTRLEN];

                sockaddr_in* address =
                    (sockaddr_in*)ptr->ai_addr;

                inet_ntop(
                    AF_INET,
                    &address->sin_addr,
                    ipAddress,
                    sizeof(ipAddress)
                );

                cout << ipAddress << endl;
            }

            freeaddrinfo(resultList);
        }
        else
        {
            cout << "DNS lookup failed: "
                 << gai_strerrorA(result) << endl;
        }
    }

    else
    {
        cout << "Invalid choice!" << endl;
    }

    // 3. Cleanup Winsock
    WSACleanup();

    return 0;
}
