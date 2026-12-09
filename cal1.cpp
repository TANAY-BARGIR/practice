#include <iostream>
#include <cstring>
#include <cstdio>
#include <cmath>
#include <cstdint>
#include <cctype>
#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "Ws2_32.lib")

#define PORT 8080
#define BUFFER_SIZE 4096

using namespace std;

bool sendAll(SOCKET s, const char* data, int length)
{
    int total = 0;

    while (total < length)
    {
        int n = send(s, data + total, length - total, 0);

        if (n <= 0)
            return false;

        total += n;
    }

    return true;
}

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

bool sendLine(SOCKET s, const char* message)
{
    return sendAll(s, message, (int)strlen(message)) &&
           sendAll(s, "\n", 1);
}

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
        {
            buffer[i] = '\0';
            return true;
        }

        if (ch != '\r')
            buffer[i++] = ch;
    }

    buffer[i] = '\0';
    return false;
}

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

bool receiveFile(SOCKET s, const char* filename)
{
    unsigned char sizeBuffer[8];

    if (!recvAll(s, (char*)sizeBuffer, 8))
        return false;

    uint64_t fileSize = 0;

    for (int i = 0; i < 8; i++)
    {
        fileSize = (fileSize << 8) | sizeBuffer[i];
    }

    const uint64_t MAX_FILE_SIZE =
        2ULL * 1024 * 1024 * 1024;

    if (fileSize > MAX_FILE_SIZE)
    {
        cout << "File size exceeds limit!" << endl;
        return false;
    }

    FILE* fp = fopen(filename, "wb");

    if (!fp)
    {
        cout << "Unable to create file!" << endl;
        return false;
    }

    char buffer[BUFFER_SIZE];
    uint64_t totalReceived = 0;

    while (totalReceived < fileSize)
    {
        int remaining = (int)(
            fileSize - totalReceived > BUFFER_SIZE
            ? BUFFER_SIZE
            : fileSize - totalReceived
        );

        int n = recv(s, buffer, remaining, 0);

        if (n <= 0)
        {
            fclose(fp);
            remove(filename);
            return false;
        }

        if (fwrite(buffer, 1, n, fp) != (size_t)n)
        {
            fclose(fp);
            remove(filename);
            return false;
        }

        totalReceived += n;
    }

    if (fclose(fp) != 0)
    {
        remove(filename);
        return false;
    }

    cout << "File received successfully!" << endl;
    cout << "Saved as: " << filename << endl;
    cout << "File size: " << totalReceived << " bytes" << endl;

    return true;
}

void handleHello(char* reply)
{
    cout << "Client says Hello." << endl;

    strcpy(reply, "Hello from Server!");
}

bool handleTextTransfer(SOCKET s, const char* command,
                        char* reply)
{
    char filename[256] = {};

    int choice;

    if (sscanf(command, "%d %255s",
               &choice, filename) != 2 ||
        !validFilename(filename))
    {
        return sendAll(s, "NO", 2);
    }

    char outputFilename[300];

    snprintf(outputFilename, sizeof(outputFilename),
             "received_%s", filename);

    cout << "\nReceiving text file: "
         << filename << endl;

    if (!sendAll(s, "OK", 2))
        return false;

    if (!receiveFile(s, outputFilename))
    {
        strcpy(reply, "Text file transfer failed.");
        return false;
    }

    strcpy(reply, "Text file received successfully!");

    return true;
}

void handleArithmetic(const char* command, char* reply)
{
    char op;
    float num1, num2, result = 0;

    int choice;

    if (sscanf(command, "%d %c %f %f",
               &choice, &op, &num1, &num2) != 4)
    {
        strcpy(reply, "Invalid calculation request.");
        return;
    }

    if (op == '+')
        result = num1 + num2;

    else if (op == '-')
        result = num1 - num2;

    else if (op == '*')
        result = num1 * num2;

    else if (op == '/' && num2 != 0)
        result = num1 / num2;

    else
    {
        strcpy(reply, "Invalid operator or division by zero.");
        return;
    }

    snprintf(reply, BUFFER_SIZE,
             "Arithmetic Result: %.2f", result);
}

void handleTrigonometry(const char* command, char* reply)
{
    char func[10] = {};
    float angle;
    float result = 0;

    int choice;

    if (sscanf(command, "%d %9s %f",
               &choice, func, &angle) != 3)
    {
        strcpy(reply, "Invalid trigonometry request.");
        return;
    }

    const float PI = 3.14159265f;
    float radians = angle * PI / 180.0f;

    if (strcmp(func, "sin") == 0)
        result = sin(radians);

    else if (strcmp(func, "cos") == 0)
        result = cos(radians);

    else if (strcmp(func, "tan") == 0)
        result = tan(radians);

    else
    {
        strcpy(reply, "Invalid trigonometric function.");
        return;
    }

    snprintf(reply, BUFFER_SIZE,
             "Trigonometry Result: %.4f", result);
}

bool handleAudioTransfer(SOCKET s, const char* command,
                         char* reply)
{
    char filename[256] = {};
    int choice;

    if (sscanf(command, "%d %255s",
               &choice, filename) != 2 ||
        !validFilename(filename))
    {
        return sendAll(s, "NO", 2);
    }

    char outputFilename[300];

    snprintf(outputFilename, sizeof(outputFilename),
             "received_%s", filename);

    cout << "\nReceiving audio file: "
         << filename << endl;

    if (!sendAll(s, "OK", 2))
        return false;

    if (!receiveFile(s, outputFilename))
    {
        strcpy(reply, "Audio file transfer failed.");
        return false;
    }

    strcpy(reply, "Audio file received successfully!");

    return true;
}

bool handleVideoTransfer(SOCKET s, const char* command,
                         char* reply)
{
    char filename[256] = {};
    int choice;

    if (sscanf(command, "%d %255s",
               &choice, filename) != 2 ||
        !validFilename(filename))
    {
        return sendAll(s, "NO", 2);
    }

    char outputFilename[300];

    snprintf(outputFilename, sizeof(outputFilename),
             "received_%s", filename);

    cout << "\nReceiving video file: "
         << filename << endl;

    if (!sendAll(s, "OK", 2))
        return false;

    if (!receiveFile(s, outputFilename))
    {
        strcpy(reply, "Video file transfer failed.");
        return false;
    }

    strcpy(reply, "Video file received successfully!");

    return true;
}

int main()
{
    WSADATA wsaData;

    SOCKET serverSocket = INVALID_SOCKET;
    SOCKET clientSocket = INVALID_SOCKET;

    char buffer[BUFFER_SIZE];

    cout << "Starting server..." << endl;

    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
    {
        cout << "WSAStartup failed!" << endl;
        return 1;
    }

    serverSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

    if (serverSocket == INVALID_SOCKET)
    {
        cout << "Socket creation failed!" << endl;
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddress{};

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_addr.s_addr = INADDR_ANY;
    serverAddress.sin_port = htons(PORT);

    if (bind(serverSocket,
             (sockaddr*)&serverAddress,
             sizeof(serverAddress)) == SOCKET_ERROR)
    {
        cout << "Bind failed!" << endl;

        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    if (listen(serverSocket, 5) == SOCKET_ERROR)
    {
        cout << "Listen failed!" << endl;

        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "Server listening on port "
         << PORT << "..." << endl;

    clientSocket = accept(serverSocket, NULL, NULL);

    if (clientSocket == INVALID_SOCKET)
    {
        cout << "Accept failed!" << endl;

        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "Client connected!" << endl;

    while (true)
    {
        if (!recvLine(clientSocket, buffer, BUFFER_SIZE))
        {
            cout << "Client disconnected!" << endl;
            break;
        }

        int choice;

        if (sscanf(buffer, "%d", &choice) != 1)
        {
            if (!sendLine(clientSocket, "Invalid operation!"))
                break;

            continue;
        }

        char reply[BUFFER_SIZE] = {};

        if (choice == 1)
        {
            handleHello(reply);
        }

        else if (choice == 2)
        {
            if (!handleTextTransfer(clientSocket, buffer, reply))
            {
                cout << "Text transfer interrupted!" << endl;
                break;
            }
        }

        else if (choice == 3)
        {
            handleArithmetic(buffer, reply);
        }

        else if (choice == 4)
        {
            handleTrigonometry(buffer, reply);
        }

        else if (choice == 5)
        {
            if (!handleAudioTransfer(clientSocket, buffer, reply))
            {
                cout << "Audio transfer interrupted!" << endl;
                break;
            }
        }

        else if (choice == 6)
        {
            if (!handleVideoTransfer(clientSocket, buffer, reply))
            {
                cout << "Video transfer interrupted!" << endl;
                break;
            }
        }

        else if (choice == 7)
        {
            cout << "Client requested disconnect." << endl;
            break;
        }

        else
        {
            strcpy(reply, "Invalid operation!");
        }

        if (!sendLine(clientSocket, reply))
        {
            cout << "Response send failed!" << endl;
            break;
        }
    }

    closesocket(clientSocket);
    closesocket(serverSocket);

    WSACleanup();

    cout << "Server stopped." << endl;

    return 0;
}