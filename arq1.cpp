
#include <iostream>
#include <winsock2.h>
#include <cstring>
#include <cstdio>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

#define PORT 5000
#define TOTAL 5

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
    cout << "\nOne-Bit ARQ Receiver Started\n";
    cout << "Window Size = 1\n";

    int expectedSeq = 0;
    int receivedCount = 0;
    char buffer[512];

    while (receivedCount < TOTAL) {
        if (!recvLine(clientSock, buffer, sizeof(buffer))) {
            cout << "Connection lost or receive failed\n";
            closesocket(clientSock);
            WSACleanup();
            return 1;
        }

        int seq;
        char data[256];

        if (sscanf(buffer, "DATA %d %255[^\n]", &seq, data) != 2 ||
            (seq != 0 && seq != 1)) {
            cout << "Invalid packet received\n";
            closesocket(clientSock);
            WSACleanup();
            return 1;
        }

        cout << "\n--------------------------------\n";
        cout << "Received: " << buffer << endl;

        if (seq == expectedSeq) {
            cout << "New packet received successfully\n";
            cout << "Delivering data: " << data << endl;

            expectedSeq = 1 - expectedSeq;
            receivedCount++;
        }
        else {
            cout << "Duplicate packet received\n";
            cout << "Discarding duplicate data\n";
        }

        char ack[32];
        snprintf(ack, sizeof(ack), "ACK %d\n", seq);

        if (!sendLine(clientSock, ack)) {
            cout << "ACK transmission failed\n";
            closesocket(clientSock);
            WSACleanup();
            return 1;
        }

        cout << "Acknowledgement sent: ACK " << seq << endl;
        cout << "Receiver's next expected sequence number: "
             << expectedSeq << endl;
    }

    cout << "\nAll packets received successfully!\n";

    closesocket(clientSock);
    WSACleanup();
    return 0;
}
