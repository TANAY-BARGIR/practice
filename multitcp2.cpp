
#include <iostream>
#include <cstring>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <thread>
#include <string>

#pragma comment(lib, "Ws2_32.lib")

#define PORT 8082
#define BUFFER_SIZE 1024

using namespace std;

// Function to send complete message
bool sendAll(SOCKET sock, const char* data, int length)
{
    int totalSent = 0;

    while (totalSent < length)
    {
        int result = send(
            sock,
            data + totalSent,
            length - totalSent,
            0
        );

        if (result == SOCKET_ERROR || result == 0)
            return false;

        totalSent += result;
    }

    return true;
}

// Thread 1: Receive messages
void receiveMessages(SOCKET serverSocket)
{
    char buffer[BUFFER_SIZE];
    string pending;

    while (true)
    {
        int bytesReceived = recv(
            serverSocket,
            buffer,
            BUFFER_SIZE,
            0
        );

        if (bytesReceived <= 0)
        {
            cout << "\nServer disconnected." << endl;
            break;
        }

        pending.append(buffer, bytesReceived);

        size_t pos;

        while ((pos = pending.find('\n')) != string::npos)
        {
            string message = pending.substr(0, pos);
            pending.erase(0, pos + 1);

            if (message == "/quit")
            {
                cout << "\nServer ended the chat." << endl;
                return;
            }

            cout << "\nServer: " << message << endl;
            cout << "You: " << flush;
        }
    }
}

// Thread 2: Send messages
void sendMessages(SOCKET serverSocket)
{
    string message;

    while (true)
    {
        cout << "You: ";

        if (!getline(cin, message))
        {
            message = "/quit";
        }

        message += "\n";

        if (!sendAll(
            serverSocket,
            message.c_str(),
            (int)message.length()))
        {
            cout << "Message sending failed!" << endl;
            break;
        }

        if (message == "/quit\n")
        {
            cout << "Leaving chat..." << endl;
            break;
        }
    }
}

int main()
{
    WSADATA wsaData;
    SOCKET clientSocket = INVALID_SOCKET;

    // 1. Initialize Winsock
    cout << "Starting TCP Chat Client..." << endl;

    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
    {
        cout << "WSAStartup failed!" << endl;
        return 1;
    }

    // 2. Create TCP socket
    clientSocket = socket(
        AF_INET,
        SOCK_STREAM,
        IPPROTO_TCP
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

    // Change this IP for another computer
    inet_pton(
        AF_INET,
        "127.0.0.1",
        &serverAddress.sin_addr
    );

    // 4. Connect to server
    if (connect(
        clientSocket,
        (sockaddr*)&serverAddress,
        sizeof(serverAddress)) == SOCKET_ERROR)
    {
        cout << "Connection failed: "
             << WSAGetLastError() << endl;

        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "\nConnected to TCP Chat Server!" << endl;
    cout << "Type /quit to exit the chat.\n" << endl;

    // 5. Create two threads
    thread receiver(receiveMessages, clientSocket);
    thread sender(sendMessages, clientSocket);

    // Wait for sender to finish
    sender.join();

    // Wake receiver if waiting in recv()
    shutdown(clientSocket, SD_BOTH);

    receiver.join();

    // 6. Close socket
    closesocket(clientSocket);

    // 7. Cleanup Winsock
    WSACleanup();

    cout << "Client stopped." << endl;

    return 0;
}
