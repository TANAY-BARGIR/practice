
#include <iostream>
#include <winsock2.h>
#include <vector>
#include <cstring>
#include <cstdio>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

#define PORT 5000

bool sendLine(SOCKET s, const char* msg) {
    int len = strlen(msg), sent = 0;

    while (sent < len) {
        int n = send(s, msg + sent, len - sent, 0);
        if (n <= 0) return false;
        sent += n;
    }
    return true;
}

bool recvLine(SOCKET s, char* buf, int size) {
    int i = 0;
    char c;

    while (i < size - 1) {
        int n = recv(s, &c, 1, 0);
        if (n <= 0) return false;
        if (c == '\n') break;
        if (c != '\r') buf[i++] = c;
    }

    buf[i] = '\0';
    return true;
}

int main() {
    WSADATA wsa;
    SOCKET serverSock, clientSock;
    sockaddr_in serverAddr{}, clientAddr{};
    int addrLen = sizeof(clientAddr);

    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "WSAStartup failed\n";
        return 1;
    }

    serverSock = socket(AF_INET, SOCK_STREAM, 0);

    if (serverSock == INVALID_SOCKET) {
        cout << "Socket creation failed\n";
        WSACleanup();
        return 1;
    }

    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(PORT);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    if (bind(serverSock, (sockaddr*)&serverAddr,
             sizeof(serverAddr)) == SOCKET_ERROR) {
        cout << "Bind failed\n";
        closesocket(serverSock);
        WSACleanup();
        return 1;
    }

    if (listen(serverSock, 1) == SOCKET_ERROR) {
        cout << "Listen failed\n";
        closesocket(serverSock);
        WSACleanup();
        return 1;
    }

    cout << "Server waiting for client...\n";

    clientSock = accept(serverSock, (sockaddr*)&clientAddr, &addrLen);

    if (clientSock == INVALID_SOCKET) {
        cout << "Accept failed\n";
        closesocket(serverSock);
        WSACleanup();
        return 1;
    }

    closesocket(serverSock);
    cout << "Client connected!\n";

    char buffer[256];

    if (!recvLine(clientSock, buffer, sizeof(buffer))) {
        cout << "Initialization receive failed\n";
        closesocket(clientSock);
        WSACleanup();
        return 1;
    }

    int total, m;

    if (sscanf(buffer, "START %d %d", &total, &m) != 2 ||
        total < 3 || m != 3) {
        cout << "Invalid initialization\n";
        closesocket(clientSock);
        WSACleanup();
        return 1;
    }

    const int seqSpace = 1 << m;
    const int windowSize = seqSpace - 1;

    int expected = 0;
    vector<int> received(total, 0);

    cout << "\nGo-Back-N Receiver Started\n";
    cout << "Total Frames: " << total << endl;
    cout << "Sequence Bits: " << m << endl;
    cout << "Window Size: " << windowSize << endl;

    while (expected < total) {
        if (!recvLine(clientSock, buffer, sizeof(buffer))) {
            cout << "Connection lost or receive failed\n";
            closesocket(clientSock);
            WSACleanup();
            return 1;
        }

        int seq, index, value;

        if (sscanf(buffer, "DATA %d %d %d",
                   &seq, &index, &value) != 3 ||
            index < 0 || index >= total ||
            seq < 0 || seq >= seqSpace ||
            seq != index % seqSpace) {
            cout << "Invalid frame received\n";
            closesocket(clientSock);
            WSACleanup();
            return 1;
        }

        cout << "\n--------------------------------\n";
        cout << "Received Frame: " << index
             << " | SEQ: " << seq
             << " | Data: " << value << endl;

        if (index == expected) {
            cout << "Frame accepted successfully\n";
            cout << "Delivering data: " << value << endl;

            received[index] = 1;
            expected++;
        }
        else {
            cout << "Out-of-order/Duplicate frame discarded\n";
            cout << "Expected Frame: " << expected << endl;
        }

        cout << "Receiver Window: [ ";

        if (expected < total)
            cout << expected;
        else
            cout << "EMPTY";

        cout << " ]\n";

        int ack = expected % seqSpace;

        char ackMsg[32];
        snprintf(ackMsg, sizeof(ackMsg), "ACK %d\n", ack);

        if (!sendLine(clientSock, ackMsg)) {
            cout << "ACK transmission failed\n";
            closesocket(clientSock);
            WSACleanup();
            return 1;
        }

        cout << "Cumulative ACK sent: " << ack << endl;
    }

    cout << "\nAll frames received successfully!\n";

    closesocket(clientSock);
    WSACleanup();
    return 0;
}
