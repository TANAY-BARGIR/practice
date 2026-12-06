
#include <iostream>
#include <cstring>
#include <cstdio>
#include <cmath>
#include <cstdlib>
#include <cstdint>
#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "Ws2_32.lib")

#define PORT 8080
#define BUFFER_SIZE 4096
#define PI 3.14159265

using namespace std;

// Receive exact number of bytes
bool recvAll(SOCKET s, char* data, int length)
{
    int total = 0;

    while (total < length)
    {
        int n = recv(s, data + total,
                     length - total, 0);

        if (n <= 0)
            return false;

        total += n;
    }

    return true;
}

// Send complete response
bool sendAll(SOCKET s, const char* data, int length)
{
    int total = 0;

    while (total < length)
    {
        int n = send(s, data + total,
                     length - total, 0);

        if (n <= 0)
            return false;

        total += n;
    }

    return true;
}

// Read one command terminated by newline
bool recvLine(SOCKET s, char* buffer, int size)
{
    int i = 0;
    char ch;

    while (i < size - 1)
    {
        int n = recv(s, &ch, 1, 0);

        if (n <= 0)
            return false;

        if (ch == '\n')
            break;

        if (ch != '\r')
            buffer[i++] = ch;
    }

    buffer[i] = '\0';
    return true;
}

// Check filename for unsafe path characters
bool validFilename(const char* name)
{
    if (name[0] == '\0' ||
        strcmp(name, ".") == 0 ||
        strcmp(name, "..") == 0)
        return false;

    for (int i = 0; name[i] != '\0'; i++)
    {
        if (!(isalnum((unsigned char)name[i]) ||
              name[i] == '.' ||
              name[i] == '_' ||
              name[i] == '-'))
            return false;
    }

    return true;
}

// Receive audio or video file
bool receiveFile(SOCKET clientSocket,
                 const char* filename)
{
    // Receive file size
    long long fileSize = 0;

    if (!recvAll(clientSocket,
                 (char*)&fileSize,
                 sizeof(fileSize)))
        return false;

    // Basic file-size validation
    const long long MAX_FILE_SIZE =
        2LL * 1024 * 1024 * 1024;

    if (fileSize < 0 || fileSize > MAX_FILE_SIZE)
    {
        cout << "Invalid file size!" << endl;
        return false;
    }

    FILE* fp = fopen(filename, "wb");

    if (!fp)
    {
        cout << "Unable to create file!" << endl;
        return false;
    }

    char buffer[BUFFER_SIZE];

    long long totalReceived = 0;

    while (totalReceived < fileSize)
    {
        int remaining = (int)(
            fileSize - totalReceived > BUFFER_SIZE
            ? BUFFER_SIZE
            : fileSize - totalReceived
        );

        int bytesReceived = recv(
            clientSocket, buffer, remaining, 0
        );

        if (bytesReceived <= 0)
        {
            fclose(fp);
            remove(filename);
            return false;
        }

        size_t written = fwrite(
            buffer, 1, bytesReceived, fp
        );

        if (written != (size_t)bytesReceived)
        {
            fclose(fp);
            remove(filename);
            return false;
        }

        totalReceived += bytesReceived;
    }

    fclose(fp);

    cout << "File received successfully!" << endl;
    cout << "Saved as: " << filename << endl;
    cout << "File size: " << totalReceived
         << " bytes" << endl;

    return true;
}

int main()
{
    WSADATA wsaData;

    SOCKET serverSocket = INVALID_SOCKET;
    SOCKET clientSocket = INVALID_SOCKET;

    char buffer[BUFFER_SIZE];
    int result;

    cout << "Starting server..." << endl;

    // 1. Initialize Winsock
    result = WSAStartup(MAKEWORD(2, 2), &wsaData);

    if (result != 0)
    {
        cout << "WSAStartup failed!" << endl;
        return 1;
    }

    // 2. Create socket
    serverSocket = socket(
        AF_INET, SOCK_STREAM, IPPROTO_TCP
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

    // 4. Bind
    result = bind(
        serverSocket,
        (sockaddr*)&serverAddress,
        sizeof(serverAddress)
    );

    if (result == SOCKET_ERROR)
    {
        cout << "Bind failed: "
             << WSAGetLastError() << endl;

        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    // 5. Listen
    result = listen(serverSocket, 5);

    if (result == SOCKET_ERROR)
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
        serverSocket, NULL, NULL
    );

    if (clientSocket == INVALID_SOCKET)
    {
        cout << "Accept failed!" << endl;

        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "Client connected!" << endl;

    // 7. Handle client requests
    while (true)
    {
        memset(buffer, 0, BUFFER_SIZE);

        if (!recvLine(clientSocket,
                      buffer, BUFFER_SIZE))
        {
            cout << "Client disconnected!" << endl;
            break;
        }

        int choice = 0;

        sscanf(buffer, "%d", &choice);

        char reply[BUFFER_SIZE] = {};

        // OPTION 1: HELLO
        if (choice == 1)
        {
            cout << "Client says Hello." << endl;

            strcpy(reply, "Hello from Server!");
        }

        // OPTION 2: TEXT FILE TRANSFER
        else if (choice == 2)
        {
            char filename[100] = {};
            char fileData[200] = {};

            if (sscanf(buffer, "%d %99s %199s",
                       &choice, filename,
                       fileData) != 3 ||
                !validFilename(filename))
            {
                strcpy(reply, "Invalid file request.");
            }
            else
            {
                FILE* fp = fopen(filename, "w");

                if (fp)
                {
                    fprintf(fp, "%s", fileData);
                    fclose(fp);

                    sprintf(reply,
                        "Text file '%s' saved successfully.",
                        filename);
                }
                else
                {
                    strcpy(reply, "Error saving text file.");
                }
            }
        }

        // OPTION 3: ARITHMETIC
        else if (choice == 3)
        {
            char op;
            float num1, num2, calcResult = 0;

            if (sscanf(buffer, "%d %c %f %f",
                       &choice, &op,
                       &num1, &num2) != 4)
            {
                strcpy(reply, "Invalid calculation request.");
            }
            else if (op == '+')
                calcResult = num1 + num2;
            else if (op == '-')
                calcResult = num1 - num2;
            else if (op == '*')
                calcResult = num1 * num2;
            else if (op == '/' && num2 != 0)
                calcResult = num1 / num2;
            else
            {
                strcpy(reply, "Invalid operator or division by zero.");
                sendAll(clientSocket, reply, strlen(reply));
                continue;
            }

            if (op == '+' || op == '-' ||
                op == '*' || op == '/')
            {
                sprintf(reply,
                    "Arithmetic Result: %.2f",
                    calcResult);
            }
        }

        // OPTION 4: TRIGONOMETRY
        else if (choice == 4)
        {
            char func[10] = {};
            float angle, calcResult = 0;

            if (sscanf(buffer, "%d %9s %f",
                       &choice, func, &angle) != 3)
            {
                strcpy(reply, "Invalid trigonometry request.");
            }
            else
            {
                float radians = angle * PI / 180.0;

                if (strcmp(func, "sin") == 0)
                    calcResult = sin(radians);
                else if (strcmp(func, "cos") == 0)
                    calcResult = cos(radians);
                else if (strcmp(func, "tan") == 0)
                    calcResult = tan(radians);
                else
                {
                    strcpy(reply, "Invalid trigonometric function.");
                    sendAll(clientSocket, reply, strlen(reply));
                    continue;
                }

                sprintf(reply,
                    "Trigonometry Result: %.4f",
                    calcResult);
            }
        }

        // OPTION 5: AUDIO FILE TRANSFER
        else if (choice == 5)
        {
            char filename[256] = {};

            if (sscanf(buffer, "%d %255s",
                       &choice, filename) != 2 ||
                !validFilename(filename))
            {
                sendAll(clientSocket, "NO", 2);
                continue;
            }

            cout << "\nReceiving audio file: "
                 << filename << endl;

            // Tell client that server is ready
            if (!sendAll(clientSocket, "OK", 2))
                break;

            if (receiveFile(clientSocket, filename))
                strcpy(reply, "Audio file received successfully!");
            else
                strcpy(reply, "Audio file transfer failed.");
        }

        // OPTION 6: VIDEO FILE TRANSFER
        else if (choice == 6)
        {
            char filename[256] = {};

            if (sscanf(buffer, "%d %255s",
                       &choice, filename) != 2 ||
                !validFilename(filename))
            {
                sendAll(clientSocket, "NO", 2);
                continue;
            }

            cout << "\nReceiving video file: "
                 << filename << endl;

            // Tell client that server is ready
            if (!sendAll(clientSocket, "OK", 2))
                break;

            if (receiveFile(clientSocket, filename))
                strcpy(reply, "Video file received successfully!");
            else
                strcpy(reply, "Video file transfer failed.");
        }

        // OPTION 7: EXIT
        else if (choice == 7)
        {
            cout << "Client requested disconnect." << endl;
            break;
        }

        else
        {
            strcpy(reply, "Invalid operation!");
        }

        // 8. Send response
        if (!sendAll(clientSocket, reply,
                     (int)strlen(reply)))
        {
            cout << "Response send failed!" << endl;
            break;
        }
    }

    // 9. Close sockets
    closesocket(clientSocket);
    closesocket(serverSocket);

    // 10. Cleanup Winsock
    WSACleanup();

    cout << "Server stopped." << endl;

    return 0;
}
