
#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <cstring>
#include <cstdio>
#include <string>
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
    SOCKET clientSock;
    sockaddr_in serverAddr{};

    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "WSAStartup failed\n";
        return 1;
    }

    clientSock = socket(AF_INET, SOCK_STREAM, 0);
    if (clientSock == INVALID_SOCKET) {
        cout << "Socket creation failed\n";
        WSACleanup();
        return 1;
    }

    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(PORT);

    if (inet_pton(AF_INET, "127.0.0.1",
                  &serverAddr.sin_addr) != 1) {
        cout << "Invalid server IP address\n";
        closesocket(clientSock);
        WSACleanup();
        return 1;
    }

    if (connect(clientSock, (sockaddr*)&serverAddr,
                sizeof(serverAddr)) == SOCKET_ERROR) {
        cout << "Connection failed\n";
        closesocket(clientSock);
        WSACleanup();
        return 1;
    }

    cout << "Connected to server!\n";
    cout << "\nOne-Bit ARQ Sender Started\n";
    cout << "Window Size = 1\n";

    int total;

    cout << "\nEnter number of packets to send: ";
    if (!(cin >> total) || total <= 0) {
        cout << "Invalid number of packets\n";
        closesocket(clientSock);
        WSACleanup();
        return 1;
    }

    cin.ignore();

    int seq = 0;
    char buffer[512];

    for (int i = 0; i < total; i++) {
        string data;

        cout << "\nEnter data for packet " << i + 1 << ": ";
        if (!getline(cin, data) || data.empty() ||
            data.find('\n') != string::npos ||
            data.find('\r') != string::npos ||
            data.find('%') != string::npos ||
            data.size() > 400) {
            cout << "Invalid data (maximum 400 characters)\n";
            closesocket(clientSock);
            WSACleanup();
            return 1;
        }

        char packet[512];

        snprintf(packet, sizeof(packet),
                 "DATA %d %s\n", seq, data.c_str());

        cout << "\n--------------------------------\n";
        cout << "Iteration: " << i + 1 << endl;
        cout << "Sender Window: [ " << seq << " ]\n";
        cout << "Sending: " << packet;

        if (!sendLine(clientSock, packet)) {
            cout << "Packet transmission failed\n";
            closesocket(clientSock);
            WSACleanup();
            return 1;
        }

        cout << "Waiting for ACK " << seq << "...\n";

        if (!recvLine(clientSock, buffer, sizeof(buffer))) {
            cout << "ACK reception failed or connection lost\n";
            closesocket(clientSock);
            WSACleanup();
            return 1;
        }

        int ackSeq;

        if (sscanf(buffer, "ACK %d", &ackSeq) != 1 ||
            ackSeq != seq) {
            cout << "Invalid acknowledgement: " << buffer << endl;
            closesocket(clientSock);
            WSACleanup();
            return 1;
        }

        cout << "Acknowledgement received: " << buffer << endl;
        cout << "Packet " << i + 1
             << " successfully acknowledged\n";

        seq = 1 - seq;

        cout << "Sender Window after ACK: [ EMPTY ]\n";
        cout << "Next sequence number: " << seq << endl;
    }

    cout << "\nAll packets transmitted successfully!\n";

    closesocket(clientSock);
    WSACleanup();
    return 0;
}
