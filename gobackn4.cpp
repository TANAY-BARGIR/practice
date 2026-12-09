#include <iostream>
#include <winsock2.h>
#include <cstring>
#include <cstdlib>
#include <string>
#include <cmath>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

const int PORT = 8080;
const int TIMEOUT_MS = 3000;

bool sendMessage(SOCKET sock, const string &msg)
{
    int total = 0;

    while (total < (int)msg.length())
    {
        int sent = send(
            sock,
            msg.c_str() + total,
            msg.length() - total,
            0);

        if (sent == SOCKET_ERROR)
            return false;

        total += sent;
    }

    return true;
}

int receiveMessage(SOCKET sock, char buffer[], int size)
{
    int pos = 0;

    while (pos < size - 1)
    {
        char ch;

        int received = recv(sock, &ch, 1, 0);

        if (received == 0)
            return 0;

        if (received == SOCKET_ERROR)
        {
            if (WSAGetLastError() == WSAETIMEDOUT)
                return -1;

            return -2;
        }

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

bool sendFrame(
    SOCKET sock,
    int frame,
    int sequenceCount)
{
    int sequenceNumber =
        frame % sequenceCount;

    string message =
        "FRAME:" +
        to_string(frame) +
        ":" +
        to_string(sequenceNumber) +
        "\n";

    cout << "Sending FRAME "
         << frame
         << " (Seq "
         << sequenceNumber
         << ")" << endl;

    return sendMessage(sock, message);
}

void displayWindow(
    int base,
    int totalFrames,
    int windowSize,
    int sequenceCount)
{
    cout << "\n-----------------------------\n";
    cout << "Window: ";

    for (int i = base;
         i < base + windowSize && i < totalFrames;
         i++)
    {
        cout << i
             << "(Seq "
             << i % sequenceCount
             << ") ";
    }

    cout << endl;
}

int main()
{
    int dataSize;

    cout << "Enter data size: ";
    cin >> dataSize;

    if (dataSize <= 0)
    {
        cout << "Invalid data size.\n";
        return 1;
    }

    int totalFrames = dataSize;

    int m =
        (int)ceil(log2(totalFrames));

    int sequenceCount =
        1 << m;

    int windowSize =
        sequenceCount - 1;

    cout << "\n=============================\n";
    cout << "Data size: "
         << dataSize << endl;

    cout << "Number of frames: "
         << totalFrames << endl;

    cout << "m: "
         << m << endl;

    cout << "Sequence numbers: "
         << sequenceCount << endl;

    cout << "Window size: "
         << windowSize << endl;

    cout << "=============================\n";

    WSADATA wsa;

    if (WSAStartup(
            MAKEWORD(2, 2),
            &wsa) != 0)
    {
        cout << "WSAStartup failed!\n";
        return 1;
    }

    SOCKET sock =
        socket(
            AF_INET,
            SOCK_STREAM,
            0);

    if (sock == INVALID_SOCKET)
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
        inet_addr("127.0.0.1");

    cout << "\nConnecting to server...\n";

    if (connect(
            sock,
            (sockaddr *)&server,
            sizeof(server)) == SOCKET_ERROR)
    {
        cout << "Connection failed: "
             << WSAGetLastError()
             << endl;

        closesocket(sock);
        WSACleanup();

        return 1;
    }

    cout << "Connected!\n";
    Sleep(10000);

    int timeout = TIMEOUT_MS;

    setsockopt(
        sock,
        SOL_SOCKET,
        SO_RCVTIMEO,
        (char *)&timeout,
        sizeof(timeout));

    string config =
        "CONFIG:" +
        to_string(totalFrames) +
        ":" +
        to_string(m) +
        "\n";

    if (!sendMessage(sock, config))
    {
        cout << "Configuration failed.\n";

        closesocket(sock);
        WSACleanup();

        return 1;
    }

    int base = 0;
    int nextFrame = 0;

    while (base < totalFrames)
    {
        displayWindow(
            base,
            totalFrames,
            windowSize,
            sequenceCount);

        while (
            nextFrame < base + windowSize &&
            nextFrame < totalFrames)
        {
            if (!sendFrame(
                    sock,
                    nextFrame,
                    sequenceCount))
            {
                cout << "Send failed.\n";

                closesocket(sock);
                WSACleanup();

                return 1;
            }

            nextFrame++;
        }

        char buffer[100];

        int result =
            receiveMessage(
                sock,
                buffer,
                sizeof(buffer));

        if (result == -1)
        {
            cout << "\n***** TIMEOUT *****\n";

            cout << "No ACK received for FRAME "
                 << base << endl;

            cout << "Go-Back-N retransmission\n";

            cout << "Retransmitting from FRAME "
                 << base << endl;

            for (int i = base;
                 i < nextFrame;
                 i++)
            {
                sendFrame(
                    sock,
                    i,
                    sequenceCount);
            }

            continue;
        }

        if (result == 0)
        {
            cout << "Server disconnected.\n";
            break;
        }

        if (result == -2)
        {
            cout << "Receive failed: "
                 << WSAGetLastError()
                 << endl;

            break;
        }

        cout << "Received: "
             << buffer
             << endl;

        if (strncmp(
                buffer,
                "ACK:",
                4) == 0)
        {
            int ack =
                atoi(buffer + 4);

            cout << "ACK number: "
                 << ack
                 << endl;

            if (ack >= base)
            {
                base = ack + 1;

                cout << "Window slides.\n";

                cout << "New base: "
                     << base
                     << endl;
            }
            else
            {
                cout << "Old ACK ignored.\n";
            }
        }
    }

    if (base >= totalFrames)
    {
        cout << "\nAll frames sent successfully!\n";
    }

    closesocket(sock);
    WSACleanup();

    return 0;
}
