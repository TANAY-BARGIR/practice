#include <iostream>
#include <winsock2.h>
#include <string>
#include <cstring>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

const int PORT = 8080;
const int BUFFER_SIZE = 1024;
const int MAX_FRAMES = 1000;

// Receive one complete message ending with '\n'
int receiveMessage(SOCKET sock, char buffer[], int size)
{
    int pos = 0;

    while (pos < size - 1)
    {
        char ch;

        int received = recv(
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

// Send a message through TCP
bool sendMessage(SOCKET sock, const string &message)
{
    int total = 0;

    while (total < (int)message.length())
    {
        int sent = send(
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

// Send individual ACK
bool sendAck(SOCKET sock, int frame)
{
    string ack =
        "ACK:" +
        to_string(frame) +
        "\n";

    if (!sendMessage(sock, ack))
        return false;

    cout << "Sent ACK:" << frame << endl;

    return true;
}

int main()
{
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

    SOCKET serverSocket =
        socket(
            AF_INET,
            SOCK_STREAM,
            0);

    if (serverSocket == INVALID_SOCKET)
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
        INADDR_ANY;

    // =========================================
    // Bind
    // =========================================

    if (bind(
            serverSocket,
            (sockaddr *)&server,
            sizeof(server)) == SOCKET_ERROR)
    {
        cout << "Bind failed: "
             << WSAGetLastError()
             << endl;

        closesocket(serverSocket);
        WSACleanup();

        return 1;
    }

    // =========================================
    // Listen
    // =========================================

    if (listen(
            serverSocket,
            5) == SOCKET_ERROR)
    {
        cout << "Listen failed.\n";

        closesocket(serverSocket);
        WSACleanup();

        return 1;
    }

    cout << "====================================\n";
    cout << "       SELECTIVE REPEAT SERVER\n";
    cout << "             TCP\n";
    cout << "====================================\n";

    cout << "Waiting for client...\n";

    // =========================================
    // Accept client
    // =========================================

    SOCKET clientSocket =
        accept(
            serverSocket,
            NULL,
            NULL);

    if (clientSocket == INVALID_SOCKET)
    {
        cout << "Accept failed.\n";

        closesocket(serverSocket);
        WSACleanup();

        return 1;
    }

    cout << "Client connected!\n";

    // =========================================
    // Receive configuration
    // =========================================

    char buffer[BUFFER_SIZE];

    int result =
        receiveMessage(
            clientSocket,
            buffer,
            sizeof(buffer));

    if (result <= 0)
    {
        cout << "Failed to receive configuration.\n";

        closesocket(clientSocket);
        closesocket(serverSocket);
        WSACleanup();

        return 1;
    }

    string config(buffer);

    cout << "\nReceived: "
         << config
         << endl;

    // Expected:
    //
    // CONFIG:10:4:8
    //
    // totalFrames = 10
    // m            = 4
    // windowSize   = 8

    if (config.rfind("CONFIG:", 0) != 0)
    {
        cout << "Invalid configuration.\n";

        closesocket(clientSocket);
        closesocket(serverSocket);
        WSACleanup();

        return 1;
    }

    string values =
        config.substr(7);

    size_t p1 =
        values.find(':');

    size_t p2 =
        values.find(':', p1 + 1);

    if (
        p1 == string::npos ||
        p2 == string::npos)
    {
        cout << "Invalid configuration.\n";

        closesocket(clientSocket);
        closesocket(serverSocket);
        WSACleanup();

        return 1;
    }

    int totalFrames =
        stoi(
            values.substr(
                0,
                p1));

    int m =
        stoi(
            values.substr(
                p1 + 1,
                p2 - p1 - 1));

    int windowSize =
        stoi(
            values.substr(
                p2 + 1));

    int sequenceSpace =
        1 << m;

    // =========================================
    // Display configuration
    // =========================================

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
    // Receiver state
    // =========================================

    bool receivedFrames[MAX_FRAMES] = {false};

    int base = 0;

    int frameCount = 0;

    cout << "\nWaiting for frames...\n";

    // =========================================
    // Receive frames
    // =========================================

    while (base < totalFrames)
    {
        result =
            receiveMessage(
                clientSocket,
                buffer,
                sizeof(buffer));

        if (result <= 0)
        {
            cout << "\nClient disconnected.\n";
            break;
        }

        string message(buffer);

        cout << "\nReceived: "
             << message
             << endl;

        // Expected:
        //
        // FRAME:5:5

        if (message.rfind("FRAME:", 0) != 0)
        {
            cout << "Unknown message.\n";
            continue;
        }

        string data =
            message.substr(6);

        size_t separator =
            data.find(':');

        if (separator == string::npos)
        {
            cout << "Invalid frame format.\n";
            continue;
        }

        int frame =
            stoi(
                data.substr(
                    0,
                    separator));

        int sequenceNumber =
            stoi(
                data.substr(
                    separator + 1));

        cout << "Frame number    : "
             << frame
             << endl;

        cout << "Sequence number : "
             << sequenceNumber
             << endl;

        if (
            frame < 0 ||
            frame >= totalFrames)
        {
            cout << "Invalid frame.\n";
            continue;
        }

        // =====================================
        // Simulate loss
        //
        // Every third NEW frame is ignored.
        //
        // Example:
        //
        // FRAME 0 -> ACK
        // FRAME 1 -> ACK
        // FRAME 2 -> DROP
        // FRAME 3 -> ACK
        // FRAME 4 -> ACK
        // FRAME 5 -> DROP
        //
        // Once a frame has been received,
        // its retransmission will NOT be dropped.
        // =====================================

        if (!receivedFrames[frame])
        {
            frameCount++;

            if (frameCount % 3 == 0)
            {
                cout << "\n************************************\n";
                cout << "SIMULATED PACKET LOSS\n";
                cout << "FRAME "
                     << frame
                     << " WILL NOT BE ACKED\n";
                cout << "************************************\n";

                continue;
            }
        }

        // =====================================
        // Check receive window
        // =====================================

        if (
            frame >= base &&
            frame < base + windowSize)
        {
            if (!receivedFrames[frame])
            {
                receivedFrames[frame] = true;

                cout << "FRAME "
                     << frame
                     << " ACCEPTED"
                     << endl;
            }
            else
            {
                cout << "DUPLICATE FRAME "
                     << frame
                     << endl;
            }

            // =================================
            // Individual ACK
            // =================================

            sendAck(
                clientSocket,
                frame);

            // =================================
            // Deliver consecutive frames
            // =================================

            while (
                base < totalFrames &&
                receivedFrames[base])
            {
                cout << "DELIVERING FRAME "
                     << base
                     << endl;

                base++;
            }

            cout << "Receiver window base = "
                 << base
                 << endl;
        }
        else if (frame < base)
        {
            // =================================
            // Old duplicate frame
            // =================================

            cout << "OLD/DUPLICATE FRAME "
                 << frame
                 << endl;

            sendAck(
                clientSocket,
                frame);
        }
        else
        {
            cout << "FRAME "
                 << frame
                 << " OUTSIDE RECEIVE WINDOW"
                 << endl;
        }
    }

    if (base >= totalFrames)
    {
        cout << "\n====================================\n";
        cout << "ALL FRAMES RECEIVED SUCCESSFULLY\n";
        cout << "====================================\n";
    }

    closesocket(clientSocket);
    closesocket(serverSocket);

    WSACleanup();

    return 0;
}
