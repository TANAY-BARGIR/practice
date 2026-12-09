#include <iostream>
#include <winsock2.h>
#include <string>
#include <vector>
#include <cmath>
#include <chrono>

#pragma comment(lib, "ws2_32.lib")

using namespace std;
using namespace chrono;

const int PORT = 8080;

const int TIMEOUT_MS = 3000;

const int MAX_FRAMES = 1000;

// =============================================
// Send complete TCP message
// =============================================

bool sendMessage(
    SOCKET sock,
    const string &message)
{
    int total = 0;

    while (total < (int)message.length())
    {
        int sent =
            send(
                sock,
                message.c_str() + total,
                message.length() - total,
                0);

        if (sent == SOCKET_ERROR)
            return false;

        total += sent;
    }

    return true;
}

// =============================================
// Receive one complete message
// =============================================

int receiveMessage(
    SOCKET sock,
    char buffer[],
    int size)
{
    int pos = 0;

    while (pos < size - 1)
    {
        char ch;

        int received =
            recv(
                sock,
                &ch,
                1,
                0);

        if (received == 0)
            return 0;

        if (received == SOCKET_ERROR)
            return -1;

        if (ch == '\n')
        {
            buffer[pos] = '\0';
            return 1;
        }

        buffer[pos++] = ch;
    }

    buffer[pos] = '\0';

    return 1;
}

int main()
{
    // =========================================
    // Get number of frames
    // =========================================

    int totalFrames;

    cout << "Enter number of frames: ";

    cin >> totalFrames;

    if (
        totalFrames <= 0 ||
        totalFrames > MAX_FRAMES)
    {
        cout << "Invalid number of frames.\n";
        return 1;
    }

    // =========================================
    // Calculate Selective Repeat parameters
    // =========================================

    int m =
        (int)ceil(
            log2(totalFrames));

    // Avoid zero-sized sequence space
    if (m < 1)
        m = 1;

    int sequenceSpace =
        1 << m;

    int windowSize =
        sequenceSpace / 2;

    cout << "\n====================================\n";

    cout << "Number of frames : "
         << totalFrames
         << endl;

    cout << "m                : "
         << m
         << endl;

    cout << "Sequence space   : "
         << sequenceSpace
         << endl;

    cout << "Window size      : "
         << windowSize
         << endl;

    cout << "====================================\n";

    // =========================================
    // Initialize Winsock
    // =========================================

    WSADATA wsa;

    if (WSAStartup(
            MAKEWORD(2, 2),
            &wsa) != 0)
    {
        cout << "WSAStartup failed.\n";
        return 1;
    }

    // =========================================
    // Create TCP socket
    // =========================================

    SOCKET clientSocket =
        socket(
            AF_INET,
            SOCK_STREAM,
            0);

    if (clientSocket == INVALID_SOCKET)
    {
        cout << "Socket creation failed.\n";

        WSACleanup();

        return 1;
    }

    // =========================================
    // Server address
    // =========================================

    sockaddr_in server{};

    server.sin_family =
        AF_INET;

    server.sin_port =
        htons(PORT);

    server.sin_addr.s_addr =
        inet_addr("127.0.0.1");

    // =========================================
    // Connect
    // =========================================

    cout << "\nConnecting to server...\n";

    if (connect(
            clientSocket,
            (sockaddr *)&server,
            sizeof(server)) == SOCKET_ERROR)
    {
        cout << "Connection failed: "
             << WSAGetLastError()
             << endl;

        closesocket(clientSocket);
        WSACleanup();

        return 1;
    }

    cout << "Connected!\n";

    // =========================================
    // Send configuration
    // =========================================

    string config =
        "CONFIG:" +
        to_string(totalFrames) +
        ":" +
        to_string(m) +
        ":" +
        to_string(windowSize) +
        "\n";

    if (!sendMessage(
            clientSocket,
            config))
    {
        cout << "Failed to send configuration.\n";

        closesocket(clientSocket);
        WSACleanup();

        return 1;
    }

    cout << "Configuration sent.\n";

    // =========================================
    // Selective Repeat state
    // =========================================

    vector<bool> acknowledged(
        totalFrames,
        false);

    vector<steady_clock::time_point>
        sendTime(
            totalFrames);

    int base = 0;

    int nextFrame = 0;

    cout << "\nStarting transmission...\n";

    // =========================================
    // Main Selective Repeat loop
    // =========================================

    while (base < totalFrames)
    {
        // -------------------------------------
        // Send frames inside current window
        // -------------------------------------

        while (
            nextFrame < base + windowSize &&
            nextFrame < totalFrames)
        {
            int sequenceNumber =
                nextFrame % sequenceSpace;

            string frame =
                "FRAME:" +
                to_string(nextFrame) +
                ":" +
                to_string(sequenceNumber) +
                "\n";

            cout << "\nSending FRAME "
                 << nextFrame
                 << " (Seq "
                 << sequenceNumber
                 << ")"
                 << endl;

            if (!sendMessage(
                    clientSocket,
                    frame))
            {
                cout << "Send failed.\n";

                closesocket(clientSocket);
                WSACleanup();

                return 1;
            }

            sendTime[nextFrame] =
                steady_clock::now();

            nextFrame++;
        }

        // -------------------------------------
        // Wait for ACK
        //
        // 100 ms at a time
        // -------------------------------------

        fd_set readSet;

        FD_ZERO(&readSet);

        FD_SET(
            clientSocket,
            &readSet);

        timeval tv;

        tv.tv_sec = 0;

        tv.tv_usec = 100000;

        int result =
            select(
                0,
                &readSet,
                NULL,
                NULL,
                &tv);

        if (
            result > 0 &&
            FD_ISSET(
                clientSocket,
                &readSet))
        {
            char buffer[1024];

            int receiveResult =
                receiveMessage(
                    clientSocket,
                    buffer,
                    sizeof(buffer));

            if (receiveResult <= 0)
            {
                cout << "Server disconnected.\n";
                break;
            }

            string message(buffer);

            cout << "Received: "
                 << message
                 << endl;

            // ---------------------------------
            // Process individual ACK
            // ---------------------------------

            if (
                message.rfind(
                    "ACK:",
                    0) == 0)
            {
                int ack =
                    stoi(
                        message.substr(4));

                if (
                    ack >= 0 &&
                    ack < totalFrames)
                {
                    if (!acknowledged[ack])
                    {
                        acknowledged[ack] = true;

                        cout << "FRAME "
                             << ack
                             << " ACKED"
                             << endl;
                    }
                }
            }
        }

        // -------------------------------------
        // Check timeout for EACH frame
        // -------------------------------------

        for (
            int i = base;
            i < nextFrame;
            i++)
        {
            if (!acknowledged[i])
            {
                auto now =
                    steady_clock::now();

                long long elapsed =
                    duration_cast<milliseconds>(
                        now - sendTime[i])
                        .count();

                if (elapsed >= TIMEOUT_MS)
                {
                    cout << "\n************************************\n";

                    cout << "TIMEOUT: FRAME "
                         << i
                         << endl;

                    cout << "Retransmitting ONLY FRAME "
                         << i
                         << endl;

                    cout << "************************************\n";

                    int sequenceNumber =
                        i % sequenceSpace;

                    string frame =
                        "FRAME:" +
                        to_string(i) +
                        ":" +
                        to_string(sequenceNumber) +
                        "\n";

                    if (!sendMessage(
                            clientSocket,
                            frame))
                    {
                        cout << "Retransmission failed.\n";

                        closesocket(clientSocket);
                        WSACleanup();

                        return 1;
                    }

                    sendTime[i] =
                        steady_clock::now();
                }
            }
        }

        // -------------------------------------
        // Slide window
        //
        // Only move base when the lowest
        // outstanding frame has been ACKed.
        // -------------------------------------

        while (
            base < totalFrames &&
            acknowledged[base])
        {
            cout << "Sliding window past FRAME "
                 << base
                 << endl;

            base++;
        }
    }

    // =========================================
    // Finished
    // =========================================

    if (base >= totalFrames)
    {
        cout << "\n====================================\n";
        cout << "ALL FRAMES SENT SUCCESSFULLY\n";
        cout << "====================================\n";
    }

    closesocket(clientSocket);

    WSACleanup();

    return 0;
}
