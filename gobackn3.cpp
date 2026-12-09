#include <iostream>
#include <winsock2.h>
#include <cstring>
#include <cstdlib>
#include <string>
#include <cmath>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

const int PORT = 8080;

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

bool sendAck(
    SOCKET sock,
    int frame)
{
    string ack =
        "ACK:" +
        to_string(frame) +
        "\n";

    int total = 0;

    while (total < (int)ack.length())
    {
        int sent =
            send(
                sock,
                ack.c_str() + total,
                ack.length() - total,
                0);

        if (sent == SOCKET_ERROR)
            return false;

        total += sent;
    }

    cout << "Sent: ACK:"
         << frame
         << endl;

    return true;
}

int main()
{
    WSADATA wsa;

    if (WSAStartup(
            MAKEWORD(2, 2),
            &wsa) != 0)
    {
        cout << "WSAStartup failed!\n";
        return 1;
    }

    SOCKET serverSocket =
        socket(
            AF_INET,
            SOCK_STREAM,
            0);

    if (serverSocket == INVALID_SOCKET)
    {
        cout << "Socket creation failed!\n";

        WSACleanup();
        return 1;
    }

    sockaddr_in server;

    memset(
        &server,
        0,
        sizeof(server));

    server.sin_family =
        AF_INET;

    server.sin_port =
        htons(PORT);

    server.sin_addr.s_addr =
        INADDR_ANY;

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

    if (listen(
            serverSocket,
            5) == SOCKET_ERROR)
    {
        cout << "Listen failed!\n";

        closesocket(serverSocket);
        WSACleanup();

        return 1;
    }

    cout << "=============================\n";
    cout << "     GO-BACK-N SERVER\n";
    cout << "=============================\n";

    cout << "Waiting for client...\n";

    SOCKET clientSocket =
        accept(
            serverSocket,
            NULL,
            NULL);

    if (clientSocket == INVALID_SOCKET)
    {
        cout << "Accept failed!\n";

        closesocket(serverSocket);
        WSACleanup();

        return 1;
    }

    cout << "Client connected!\n";

    char buffer[100];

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

    if (config.rfind(
            "CONFIG:",
            0) != 0)
    {
        cout << "Invalid configuration.\n";

        closesocket(clientSocket);
        closesocket(serverSocket);
        WSACleanup();

        return 1;
    }

    string values =
        config.substr(7);

    size_t separator =
        values.find(':');

    if (separator == string::npos)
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
                separator));

    int m =
        stoi(
            values.substr(
                separator + 1));

    int sequenceCount =
        1 << m;

    int windowSize =
        sequenceCount - 1;

    cout << "\n=============================\n";
    cout << "Data size: "
         << totalFrames
         << endl;

    cout << "Number of frames: "
         << totalFrames
         << endl;

    cout << "m: "
         << m
         << endl;

    cout << "Sequence numbers: "
         << sequenceCount
         << endl;

    cout << "Window size: "
         << windowSize
         << endl;

    cout << "=============================\n";

    int lostFrame;

    cout << "\nEnter frame number to simulate loss (-1 for none): ";
    cin >> lostFrame;

    bool lossDone = false;

    int expectedFrame = 0;

    while (expectedFrame < totalFrames)
    {
        result =
            receiveMessage(
                clientSocket,
                buffer,
                sizeof(buffer));

        if (result <= 0)
            break;

        cout << "\nReceived: "
             << buffer
             << endl;

        if (strncmp(
                buffer,
                "FRAME:",
                6) != 0)
            continue;

        string frameData =
            buffer + 6;

        size_t separator =
            frameData.find(':');

        if (separator == string::npos)
            continue;

        int frame =
            stoi(
                frameData.substr(
                    0,
                    separator));

        int sequenceNumber =
            stoi(
                frameData.substr(
                    separator + 1));

        cout << "Frame: "
             << frame
             << endl;

        cout << "Sequence number: "
             << sequenceNumber
             << endl;

        if (frame == lostFrame &&
            !lossDone)
        {
            cout << "\n********************************\n";
            cout << "FRAME "
                 << frame
                 << " LOST\n";
            cout << "NO ACK SENT\n";
            cout << "********************************\n";

            lossDone = true;

            continue;
        }

        if (frame == expectedFrame)
        {
            cout << "FRAME "
                 << frame
                 << " ACCEPTED\n";

            sendAck(
                clientSocket,
                frame);

            expectedFrame++;

            cout << "Next expected frame: "
                 << expectedFrame
                 << endl;
        }
        else if (frame > expectedFrame)
        {
            cout << "OUT OF ORDER!\n";

            cout << "Expected: "
                 << expectedFrame
                 << endl;

            cout << "Received: "
                 << frame
                 << endl;

            if (expectedFrame > 0)
            {
                sendAck(
                    clientSocket,
                    expectedFrame - 1);
            }
        }
        else
        {
            cout << "DUPLICATE FRAME\n";

            sendAck(
                clientSocket,
                frame);
        }
    }

    if (expectedFrame >= totalFrames)
    {
        cout << "\nAll frames received successfully!\n";
    }

    closesocket(clientSocket);
    closesocket(serverSocket);

    WSACleanup();

    cout << "\nServer stopped.\n";

    return 0;
}
