
#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <vector>
#include <cstring>
#include <cstdio>
#include <algorithm>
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

void displayWindow(const vector<int>& data,
                   int base, int next, int windowSize) {
    cout << "\nSender Window:\n[ ";

    for (int i = base; i < next; i++) {
        cout << "{" << i << ": " << data[i] << "} ";
    }

    cout << "]\n";

    cout << "Window capacity: " << windowSize
         << " | Outstanding frames: " << next - base << endl;
}

bool transmitFrame(SOCKET s, int index, int value, int seq) {
    char packet[128];

    snprintf(packet, sizeof(packet),
             "DATA %d %d %d\n", seq, index, value);

    return sendLine(s, packet);
}

int processACK(SOCKET s, char* buffer, int size,
               int& base, int next, int seqSpace,
               const vector<int>& data, int windowSize) {

    if (!recvLine(s, buffer, size))
        return -1;

    int ack;

    if (sscanf(buffer, "ACK %d", &ack) != 1 ||
        ack < 0 || ack >= seqSpace)
        return -1;

    cout << "\nCumulative ACK received: " << ack << endl;

    int advance =
        (ack - (base % seqSpace) + seqSpace) % seqSpace;

    if (advance == 0) {
        cout << "Duplicate ACK received. Frame still pending.\n";
    }
    else if (advance <= next - base) {
        cout << "Acknowledged frames: ";

        for (int i = base; i < base + advance; i++)
            cout << i << " ";

        cout << endl;

        base += advance;

        cout << "Window slides forward!\n";
    }
    else {
        cout << "Invalid cumulative ACK\n";
        return -1;
    }

    displayWindow(data, base, next, windowSize);
    return 1;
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
        cout << "Invalid server IP\n";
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
    cout << "\nGo-Back-N Sender Started\n";

    int n;

    cout << "\nEnter number of array elements: ";

    if (!(cin >> n) || n < 3 || n > 10000) {
        cout << "Enter a valid size between 3 and 10000\n";
        closesocket(clientSock);
        WSACleanup();
        return 1;
    }

    vector<int> data(n);

    cout << "Enter " << n << " integer elements:\n";

    for (int i = 0; i < n; i++) {
        if (!(cin >> data[i])) {
            cout << "Invalid array input\n";
            closesocket(clientSock);
            WSACleanup();
            return 1;
        }
    }

    // Fixed sequence number bits.
    const int m = 3;

    // Go-Back-N window size.
    const int seqSpace = 1 << m;
    const int windowSize = seqSpace - 1;

    cout << "\n========== CALCULATIONS ==========\n";
    cout << "Array Size: " << n << endl;
    cout << "Total Frames: " << n << endl;
    cout << "Sequence Bits: " << m << endl;
    cout << "Sequence Number Range: 0 to "
         << seqSpace - 1 << endl;
    cout << "Window Size = 2^" << m << " - 1 = "
         << windowSize << endl;

    cout << "\n========== DATA FRAMES ==========\n";

    for (int i = 0; i < n; i++) {
        cout << "Frame " << i
             << " | SEQ: " << i % seqSpace
             << " | Data: " << data[i] << endl;
    }

    // Tell the server about the total number of frames.
    char startMsg[64];

    snprintf(startMsg, sizeof(startMsg),
             "START %d %d\n", n, m);

    if (!sendLine(clientSock, startMsg)) {
        cout << "Initialization transmission failed\n";
        closesocket(clientSock);
        WSACleanup();
        return 1;
    }

    int base = 0;
    char buffer[256];
    bool dropped = false;
    int iteration = 1;

    while (base < n) {

        int next = min(base + windowSize, n);

        cout << "\n====================================\n";
        cout << "Iteration: " << iteration++ << endl;

        displayWindow(data, base, next, windowSize);

        int sentCount = 0;

        // Send every frame within the current window.
        for (int i = base; i < next; i++) {

            int seq = i % seqSpace;

            cout << "\nSending Frame " << i
                 << " | SEQ: " << seq
                 << " | Data: " << data[i] << endl;

            // Deliberately drop the third frame once.
            if (i == 2 && !dropped) {
                cout << "*** FRAME 3 DELIBERATELY DROPPED ***\n";
                dropped = true;
                continue;
            }

            if (!transmitFrame(clientSock, i, data[i], seq)) {
                cout << "Frame transmission failed\n";
                closesocket(clientSock);
                WSACleanup();
                return 1;
            }

            sentCount++;
        }

        cout << "\nWaiting for cumulative ACKs...\n";

        // Receive ACKs for all frames actually transmitted.
        for (int i = 0; i < sentCount; i++) {

            if (processACK(clientSock, buffer, sizeof(buffer),
                           base, next, seqSpace,
                           data, windowSize) == -1) {
                cout << "ACK reception or validation failed\n";
                closesocket(clientSock);
                WSACleanup();
                return 1;
            }
        }

        // If frames are still outstanding, retransmit all of them.
        if (base < next) {

            cout << "\n========== GO-BACK-N ==========\n";
            cout << "Outstanding frames detected!\n";
            cout << "Retransmitting from Frame " << base << endl;

            displayWindow(data, base, next, windowSize);

            for (int i = base; i < next; i++) {

                int seq = i % seqSpace;

                cout << "\nRetransmitting Frame " << i
                     << " | SEQ: " << seq
                     << " | Data: " << data[i] << endl;

                if (!transmitFrame(clientSock, i, data[i], seq)) {
                    cout << "Retransmission failed\n";
                    closesocket(clientSock);
                    WSACleanup();
                    return 1;
                }
            }

            // Receive cumulative ACKs for retransmitted frames.
            int retransmitCount = next - base;

            for (int i = 0; i < retransmitCount; i++) {

                if (processACK(clientSock, buffer, sizeof(buffer),
                               base, next, seqSpace,
                               data, windowSize) == -1) {
                    cout << "ACK reception or validation failed\n";
                    closesocket(clientSock);
                    WSACleanup();
                    return 1;
                }
            }
        }
    }

    cout << "\n====================================\n";
    cout << "All frames transmitted successfully!\n";
    cout << "Final Sender Window: [ EMPTY ]\n";

    closesocket(clientSock);
    WSACleanup();
    return 0;
}
