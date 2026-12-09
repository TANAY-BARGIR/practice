
#include <iostream>
#include <cstring>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <thread>
#include <string>
#include <atomic>

#pragma comment(lib, "Ws2_32.lib")

#define BUFFER_SIZE 1024

using namespace std;

atomic<bool> running(true);

// Thread 1: Receive messages
void receiveMessages(SOCKET sock)
{
    char buffer[BUFFER_SIZE];

    while (running)
    {
        sockaddr_in senderAddress{};
        int senderLength = sizeof(senderAddress);

        int bytesReceived = recvfrom(
            sock,
            buffer,
            BUFFER_SIZE,
            0,
            (sockaddr*)&senderAddress,
            &senderLength
        );

        if (bytesReceived == SOCKET_ERROR)
        {
            int error = WSAGetLastError();

            // Receive timeout: check whether program should stop
            if (error == WSAETIMEDOUT ||
                error == WSAEWOULDBLOCK)
                continue;

            if (running)
                cout << "\nReceive error: " << error << endl;

            break;
        }

        if (bytesReceived > 0)
        {
            string message(buffer, bytesReceived);

            if (message == "/quit")
            {
                cout << "\nPeer has requested to leave the chat."
                     << endl;
                cout << "Type /quit to close your chat too."
                     << endl;
            }
            else
            {
                cout << "\nPeer: " << message << endl;
                cout << "You: " << flush;
            }
        }
    }
}

// Thread 2: Send messages

// Thread 2: Send messages
void sendMessages(
    SOCKET sock,
    sockaddr_in peerAddress)
{
    string message;

    while (running)
    {
        cout << "You: ";

        if (!getline(cin, message))
        {
            running = false;
            break;
        }

        int result = sendto(
            sock,
            message.c_str(),
            (int)message.length(),
            0,
            (sockaddr*)&peerAddress,
            sizeof(peerAddress)
        );

        if (result == SOCKET_ERROR)
        {
            int error = WSAGetLastError();

            cout << "\n[ERROR] Message could not be sent."
                 << endl;

            cout << "Error code: " << error << endl;

            cout << "Your message was not sent."
                 << endl;

            cout << "Please try again.\n" << endl;

            // Do not break.
            // Let the user manually retry.
            continue;
        }

        if (message == "/quit")
        {
            cout << "Leaving chat..." << endl;
            running = false;
            break;
        }
    }
}

int main()
{
    WSADATA wsaData;
    SOCKET chatSocket = INVALID_SOCKET;

    int localPort, remotePort;
    char remoteIP[50];

    // 1. Initialize Winsock
    cout << "Starting UDP Chat Application..." << endl;

    int result = WSAStartup(MAKEWORD(2, 2), &wsaData);

    if (result != 0)
    {
        cout << "WSAStartup failed!" << endl;
        return 1;
    }

    // 2. Create UDP socket
    chatSocket = socket(
        AF_INET,
        SOCK_DGRAM,
        IPPROTO_UDP
    );

    if (chatSocket == INVALID_SOCKET)
    {
        cout << "Socket creation failed!" << endl;
        WSACleanup();
        return 1;
    }

    // 3. Get peer information
    cout << "\nEnter your local port: ";
    cin >> localPort;

    cout << "Enter peer IP address: ";
    cin >> remoteIP;

    cout << "Enter peer port: ";
    cin >> remotePort;

    cin.ignore(10000, '\n');

    // 4. Prepare local address
    sockaddr_in localAddress{};

    localAddress.sin_family = AF_INET;
    localAddress.sin_addr.s_addr = INADDR_ANY;
    localAddress.sin_port = htons(localPort);

    // 5. Bind socket
    if (bind(
        chatSocket,
        (sockaddr*)&localAddress,
        sizeof(localAddress)) == SOCKET_ERROR)
    {
        cout << "Bind failed: "
             << WSAGetLastError() << endl;

        closesocket(chatSocket);
        WSACleanup();
        return 1;
    }

    // Set receive timeout so receiver can exit cleanly
    DWORD timeout = 500;

    setsockopt(
        chatSocket,
        SOL_SOCKET,
        SO_RCVTIMEO,
        (char*)&timeout,
        sizeof(timeout)
    );

    // 6. Prepare peer address
    sockaddr_in peerAddress{};

    peerAddress.sin_family = AF_INET;
    peerAddress.sin_port = htons(remotePort);

    if (inet_pton(
        AF_INET,
        remoteIP,
        &peerAddress.sin_addr) != 1)
    {
        cout << "Invalid peer IP address!" << endl;

        closesocket(chatSocket);
        WSACleanup();
        return 1;
    }

    cout << "\nUDP Chat Started Successfully!" << endl;
    cout << "Your port: " << localPort << endl;
    cout << "Peer: " << remoteIP
         << ":" << remotePort << endl;

    cout << "Type /quit to exit.\n" << endl;

    // 7. Create sending and receiving threads
    thread receiver(
        receiveMessages,
        chatSocket
    );

    thread sender(
        sendMessages,
        chatSocket,
        peerAddress
    );

    // 8. Wait for threads
    sender.join();

    running = false;

    receiver.join();

    // 9. Close socket
    closesocket(chatSocket);

    // 10. Cleanup Winsock
    WSACleanup();

    cout << "UDP Chat stopped." << endl;

    return 0;
}

/*
Terminal 1 – Peer A


text
Starting UDP Chat Application...

Enter your local port: 8083
Enter peer IP address: 127.0.0.1
Enter peer port: 8084

UDP Chat Started Successfully!
Terminal 2 – Peer B


text
Starting UDP Chat Application...

Enter your local port: 8084
Enter peer IP address: 127.0.0.1
Enter peer port: 8083

UDP Chat Started Successfully!
*/