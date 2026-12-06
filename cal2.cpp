
#include <iostream>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "Ws2_32.lib")

#define PORT 8080
#define BUFFER_SIZE 4096

using namespace std;

// Send all bytes, handling partial sends
bool sendAll(SOCKET s, const char* data, int length)
{
    int total = 0;

    while (total < length)
    {
        int n = send(s, data + total, length - total, 0);

        if (n == SOCKET_ERROR || n == 0)
            return false;

        total += n;
    }

    return true;
}

// Receive an exact number of bytes
bool recvAll(SOCKET s, char* data, int length)
{
    int total = 0;

    while (total < length)
    {
        int n = recv(s, data + total, length - total, 0);

        if (n <= 0)
            return false;

        total += n;
    }

    return true;
}

// Send a file using binary mode
bool sendFile(SOCKET s, const char* filename)
{
    FILE* fp = fopen(filename, "rb");

    if (!fp)
    {
        cout << "Cannot open file!" << endl;
        return false;
    }

    // Find file size
    fseek(fp, 0, SEEK_END);
    long long fileSize = _ftelli64(fp);
    rewind(fp);

    // Send file size as 8 bytes
    if (!sendAll(s, (char*)&fileSize, sizeof(fileSize)))
    {
        fclose(fp);
        return false;
    }

    char buffer[BUFFER_SIZE];
    size_t bytesRead;

    while ((bytesRead = fread(buffer, 1, BUFFER_SIZE, fp)) > 0)
    {
        if (!sendAll(s, buffer, (int)bytesRead))
        {
            fclose(fp);
            return false;
        }
    }

    fclose(fp);
    return true;
}

int main()
{
    WSADATA wsaData;
    SOCKET clientSocket = INVALID_SOCKET;

    char buffer[BUFFER_SIZE];
    int result;

    cout << "Starting client..." << endl;

    result = WSAStartup(MAKEWORD(2, 2), &wsaData);

    if (result != 0)
    {
        cout << "WSAStartup failed!" << endl;
        return 1;
    }

    clientSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

    if (clientSocket == INVALID_SOCKET)
    {
        cout << "Socket creation failed!" << endl;
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddress{};
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(PORT);

    inet_pton(AF_INET, "127.0.0.1",
              &serverAddress.sin_addr);

    result = connect(clientSocket,
                     (sockaddr*)&serverAddress,
                     sizeof(serverAddress));

    if (result == SOCKET_ERROR)
    {
        cout << "Connection failed: "
             << WSAGetLastError() << endl;

        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "Connected to server!" << endl;

    int choice = 0;

    while (choice != 7)
    {
        cout << "\n--- Network Operations Menu ---\n";
        cout << "1. Say Hello\n";
        cout << "2. Text File Transfer\n";
        cout << "3. Arithmetic Calculator\n";
        cout << "4. Trigonometry Calculator\n";
        cout << "5. Audio File Transfer\n";
        cout << "6. Video File Transfer\n";
        cout << "7. Exit\n";

        cout << "Enter your choice: ";
        cin >> choice;

        char sendBuffer[BUFFER_SIZE] = {};

        if (choice == 1)
        {
            strcpy(sendBuffer, "1");
        }

        else if (choice == 2)
        {
            char filename[100];
            char data[200];

            cout << "Enter filename: ";
            cin >> filename;

            cout << "Enter one word of data: ";
            cin >> data;

            sprintf(sendBuffer, "2 %s %s",
                    filename, data);
        }

        else if (choice == 3)
        {
            char op;
            float a, b;

            cout << "Enter operation (+,-,*,/): ";
            cin >> op;

            cout << "Enter two numbers: ";
            cin >> a >> b;

            sprintf(sendBuffer, "3 %c %f %f",
                    op, a, b);
        }

        else if (choice == 4)
        {
            char func[10];
            float angle;

            cout << "Enter function (sin/cos/tan): ";
            cin >> func;

            cout << "Enter angle in degrees: ";
            cin >> angle;

            sprintf(sendBuffer, "4 %s %f",
                    func, angle);
        }

        else if (choice == 5 || choice == 6)
        {
            char filename[256];

            if (choice == 5)
                cout << "Enter audio filename: ";
            else
                cout << "Enter video filename: ";

            cin >> filename;

            // Send command and filename
            sprintf(sendBuffer, "%d %s",
                    choice, filename);

            if (!sendAll(clientSocket, sendBuffer,
                         (int)strlen(sendBuffer)))
            {
                cout << "Command send failed!" << endl;
                break;
            }

            // Wait for server acknowledgement
            char ack[32] = {};

            if (!recvAll(clientSocket, ack, 2))
            {
                cout << "Server disconnected!" << endl;
                break;
            }

            if (strncmp(ack, "OK", 2) != 0)
            {
                cout << "Server rejected file transfer!" << endl;
                break;
            }

            cout << "Sending file..." << endl;

            if (sendFile(clientSocket, filename))
                cout << "File sent successfully!" << endl;
            else
            {
                cout << "File transfer failed!" << endl;
                break;
            }

            // Receive server response
            memset(buffer, 0, BUFFER_SIZE);

            result = recv(clientSocket, buffer,
                          BUFFER_SIZE - 1, 0);

            if (result > 0)
            {
                buffer[result] = '\0';
                cout << "Server: " << buffer << endl;
            }
            else
                break;

            continue;
        }

        else if (choice == 7)
        {
            strcpy(sendBuffer, "7");

            sendAll(clientSocket, sendBuffer,
                    (int)strlen(sendBuffer));

            break;
        }

        else
        {
            cout << "Invalid choice!" << endl;
            continue;
        }

        if (!sendAll(clientSocket, sendBuffer,
                     (int)strlen(sendBuffer)))
        {
            cout << "Send failed!" << endl;
            break;
        }

        memset(buffer, 0, BUFFER_SIZE);

        result = recv(clientSocket, buffer,
                      BUFFER_SIZE - 1, 0);

        if (result > 0)
        {
            buffer[result] = '\0';
            cout << "\nServer Reply: "
                 << buffer << endl;
        }
        else
        {
            cout << "Server disconnected!" << endl;
            break;
        }
    }

    closesocket(clientSocket);
    WSACleanup();

    cout << "Client stopped." << endl;

    return 0;
}
