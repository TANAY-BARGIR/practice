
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
void receiveMessages(SOCKET clientSocket)
{
    char buffer[BUFFER_SIZE];
    string pending;

    while (true)
    {
        int bytesReceived = recv(
            clientSocket,
            buffer,
            BUFFER_SIZE,
            0
        );

        if (bytesReceived <= 0)
        {
            cout << "\nClient disconnected." << endl;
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
                cout << "\nClient ended the chat." << endl;
                return;
            }

            cout << "\nClient: " << message << endl;
            cout << "You: " << flush;
        }
    }
}

// Thread 2: Send messages
void sendMessages(SOCKET clientSocket)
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
            clientSocket,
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
    SOCKET serverSocket = INVALID_SOCKET;
    SOCKET clientSocket = INVALID_SOCKET;

    // 1. Initialize Winsock
    cout << "Starting TCP Chat Server..." << endl;

    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
    {
        cout << "WSAStartup failed!" << endl;
        return 1;
    }

    // 2. Create TCP socket
    serverSocket = socket(
        AF_INET,
        SOCK_STREAM,
        IPPROTO_TCP
    );

    if (serverSocket == INVALID_SOCKET)
    {
        cout << "Socket creation failed!" << endl;
        WSACleanup();
        return 1;
    }

    // 3. Prepare server address
    sockaddr_in serverAddress{};

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_addr.s_addr = INADDR_ANY;
    serverAddress.sin_port = htons(PORT);

    // 4. Bind socket
    if (bind(
        serverSocket,
        (sockaddr*)&serverAddress,
        sizeof(serverAddress)) == SOCKET_ERROR)
    {
        cout << "Bind failed: "
             << WSAGetLastError() << endl;

        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    // 5. Listen for client
    if (listen(serverSocket, 5) == SOCKET_ERROR)
    {
        cout << "Listen failed!" << endl;

        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "Server listening on port "
         << PORT << "..." << endl;

    // 6. Accept client
    clientSocket = accept(
        serverSocket,
        NULL,
        NULL
    );

    if (clientSocket == INVALID_SOCKET)
    {
        cout << "Accept failed!" << endl;

        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "\nClient connected successfully!" << endl;
    cout << "Type /quit to exit the chat.\n" << endl;

    // 7. Create two threads
    thread receiver(receiveMessages, clientSocket);
    thread sender(sendMessages, clientSocket);

    // Wait for both threads
    sender.join();

    // Wake the receiver if it is waiting in recv()
    shutdown(clientSocket, SD_BOTH);

    receiver.join();

    // 8. Close sockets
    closesocket(clientSocket);
    closesocket(serverSocket);

    // 9. Cleanup Winsock
    WSACleanup();

    cout << "Server stopped." << endl;

    return 0;
}
