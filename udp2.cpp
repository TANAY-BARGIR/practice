
#include <iostream>
#include <cstdio>
#include <cstring>
#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "Ws2_32.lib")

#define PORT 8081
#define BUFFER_SIZE 1024

using namespace std;

// Send packet and wait for acknowledgement
bool sendPacketAndWait(
    SOCKET sock,
    sockaddr_in& serverAddr,
    const char* data,
    int len)
{
    char ackBuffer[10];

    for (int attempt = 0; attempt < 5; attempt++)
    {
        sendto(sock, data, len, 0,
               (sockaddr*)&serverAddr,
               sizeof(serverAddr));

        fd_set readSet;
        FD_ZERO(&readSet);
        FD_SET(sock, &readSet);

        timeval timeout{};
        timeout.tv_sec = 2;

        int result = select(
            0, &readSet, NULL, NULL, &timeout
        );

        if (result > 0)
        {
            sockaddr_in from{};
            int fromLen = sizeof(from);

            int received = recvfrom(
                sock, ackBuffer, sizeof(ackBuffer),
                0, (sockaddr*)&from, &fromLen
            );

            if (received >= 3 &&
                memcmp(ackBuffer, "ACK", 3) == 0)
                return true;
        }

        cout << "Retrying packet..." << endl;
    }

    return false;
}

int main()
{
    WSADATA wsaData;
    SOCKET clientSocket = INVALID_SOCKET;

    // 1. Initialize Winsock
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
    {
        cout << "WSAStartup failed!" << endl;
        return 1;
    }

    // 2. Create UDP socket
    clientSocket = socket(
        AF_INET, SOCK_DGRAM, IPPROTO_UDP
    );

    if (clientSocket == INVALID_SOCKET)
    {
        cout << "Socket creation failed!" << endl;
        WSACleanup();
        return 1;
    }

    // 3. Prepare server address
    sockaddr_in serverAddress{};

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(PORT);

    inet_pton(AF_INET, "127.0.0.1",
              &serverAddress.sin_addr);

    char filename[256];

    cout << "\n--- UDP Audio / Video File Transfer ---\n";
    cout << "1. Audio File Transfer\n";
    cout << "2. Video File Transfer\n";

    int choice;
    cout << "Enter choice: ";
    cin >> choice;

    if (choice != 1 && choice != 2)
    {
        cout << "Invalid choice!" << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "Enter filename: ";
    cin >> filename;

    // Check extension
    const char* ext = strrchr(filename, '.');

    bool supported = false;

    if (ext != NULL)
    {
        if (choice == 1 &&
            (_stricmp(ext, ".mp3") == 0 ||
             _stricmp(ext, ".wav") == 0))
            supported = true;

        if (choice == 2 &&
            (_stricmp(ext, ".mp4") == 0 ||
             _stricmp(ext, ".avi") == 0 ||
             _stricmp(ext, ".mkv") == 0))
            supported = true;
    }

    if (!supported)
    {
        cout << "Unsupported file format!" << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    // Open file in binary mode
    FILE* fp = fopen(filename, "rb");

    if (fp == NULL)
    {
        cout << "Cannot open file!" << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    // 4. Send START packet
    char startPacket[300] = {};

    startPacket[0] = 'S';
    strcpy(startPacket + 1, filename);

    if (!sendPacketAndWait(
        clientSocket, serverAddress,
        startPacket, (int)strlen(startPacket) + 1))
    {
        cout << "Server did not acknowledge START!" << endl;
        fclose(fp);
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "\nStarting file transfer..." << endl;

    // 5. Send DATA packets
    char dataPacket[BUFFER_SIZE + 1];

    dataPacket[0] = 'D';

    int bytesRead;

    while ((bytesRead = (int)fread(
        dataPacket + 1, 1, BUFFER_SIZE, fp)) > 0)
    {
        if (!sendPacketAndWait(
            clientSocket, serverAddress,
            dataPacket, bytesRead + 1))
        {
            cout << "Data transfer failed!" << endl;
            fclose(fp);
            closesocket(clientSocket);
            WSACleanup();
            return 1;
        }
    }

    // 6. Send END packet
    char endPacket[1] = {'E'};

    if (sendPacketAndWait(
        clientSocket, serverAddress,
        endPacket, 1))
    {
        cout << "File transferred successfully!" << endl;
    }
    else
    {
        cout << "Transfer completion not acknowledged!" << endl;
    }

    // 7. Cleanup
    fclose(fp);
    closesocket(clientSocket);
    WSACleanup();

    return 0;
}
