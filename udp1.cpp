
#include <iostream>
#include <cstdio>
#include <cstring>
#include <cctype>
#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "Ws2_32.lib")

#define PORT 8081
#define BUFFER_SIZE 1024

using namespace std;

int main()
{
    WSADATA wsaData;
    SOCKET serverSocket = INVALID_SOCKET;

    char buffer[BUFFER_SIZE + 1];

    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
    {
        cout << "WSAStartup failed!" << endl;
        return 1;
    }

    serverSocket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);

    if (serverSocket == INVALID_SOCKET)
    {
        cout << "Socket creation failed!" << endl;
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddress{};

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_addr.s_addr = INADDR_ANY;
    serverAddress.sin_port = htons(PORT);

    if (bind(serverSocket, (sockaddr*)&serverAddress,
             sizeof(serverAddress)) == SOCKET_ERROR)
    {
        cout << "Bind failed!" << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "UDP Server listening on port "
         << PORT << "..." << endl;

    sockaddr_in clientAddress{};
    FILE* fp = NULL;

    char saveName[256] = {};

    while (true)
    {
        int clientAddrLen = sizeof(clientAddress);

        int bytesRead = recvfrom(
            serverSocket,
            buffer,
            BUFFER_SIZE,
            0,
            (sockaddr*)&clientAddress,
            &clientAddrLen
        );

        if (bytesRead <= 0)
            continue;

        char packetType = buffer[0];

        // START packet
        if (packetType == 'S')
        {
            if (fp != NULL)
            {
                fclose(fp);
                fp = NULL;
            }

            char filename[200] = {};

            int nameLength = bytesRead - 1;

            if (nameLength <= 0 ||
                nameLength >= (int)sizeof(filename))
                continue;

            memcpy(filename, buffer + 1, nameLength);
            filename[nameLength] = '\0';

            bool valid = true;

            for (int i = 0; filename[i] != '\0'; i++)
            {
                if (!(isalnum((unsigned char)filename[i]) ||
                      filename[i] == '.' ||
                      filename[i] == '_' ||
                      filename[i] == '-'))
                {
                    valid = false;
                    break;
                }
            }

            const char* ext = strrchr(filename, '.');

            bool supported = false;

            if (ext != NULL)
            {
                if (_stricmp(ext, ".mp3") == 0 ||
                    _stricmp(ext, ".wav") == 0 ||
                    _stricmp(ext, ".mp4") == 0 ||
                    _stricmp(ext, ".avi") == 0 ||
                    _stricmp(ext, ".mkv") == 0 ||
                    _stricmp(ext, ".txt") == 0)
                {
                    supported = true;
                }
            }

            if (!valid || !supported)
            {
                sendto(serverSocket, "NO", 2, 0,
                       (sockaddr*)&clientAddress,
                       clientAddrLen);
                continue;
            }

            sprintf(saveName, "server_%s", filename);

            fp = fopen(saveName, "wb");

            if (fp != NULL)
            {
                cout << "\nReceiving file: "
                     << filename << endl;

                sendto(serverSocket, "ACK", 4, 0,
                       (sockaddr*)&clientAddress,
                       clientAddrLen);
            }
            else
            {
                sendto(serverSocket, "NO", 2, 0,
                       (sockaddr*)&clientAddress,
                       clientAddrLen);
            }
        }

        // DATA packet
        else if (packetType == 'D')
        {
            if (fp != NULL && bytesRead > 1)
            {
                size_t written = fwrite(
                    buffer + 1, 1, bytesRead - 1, fp
                );

                if (written != (size_t)(bytesRead - 1))
                {
                    fclose(fp);
                    fp = NULL;
                    continue;
                }

                sendto(serverSocket, "ACK", 4, 0,
                       (sockaddr*)&clientAddress,
                       clientAddrLen);
            }
        }

        // END packet
        else if (packetType == 'E')
        {
            if (fp != NULL)
            {
                fclose(fp);
                fp = NULL;

                cout << "File transfer completed!" << endl;
                cout << "Saved as: " << saveName << endl;
            }

            sendto(serverSocket, "ACK", 4, 0,
                   (sockaddr*)&clientAddress,
                   clientAddrLen);
        }
    }

    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
