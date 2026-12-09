#include <iostream>
#include <cstring>
#include <cstdio>
#include <cstdint>
#include <cstdlib>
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

bool getFileSize(FILE* fp, uint64_t& fileSize)
{
    if (_fseeki64(fp, 0, SEEK_END) != 0)
        return false;

    __int64 size = _ftelli64(fp);

    if (size < 0)
        return false;

    fileSize = (uint64_t)size;

    const uint64_t MAX_FILE_SIZE =
        2ULL * 1024 * 1024 * 1024;

    if (fileSize > MAX_FILE_SIZE)
        return false;

    rewind(fp);

    return true;
}

bool sendFileSize(SOCKET s, uint64_t fileSize)
{
    unsigned char sizeBuffer[8];

    for (int i = 7; i >= 0; i--)
    {
        sizeBuffer[i] = (unsigned char)(fileSize & 0xFF);
        fileSize >>= 8;
    }

    return sendAll(s, (char*)sizeBuffer, 8);
}

bool sendFileData(SOCKET s, FILE* fp, uint64_t fileSize)
{
    char buffer[BUFFER_SIZE];

    uint64_t totalSent = 0;

    while (totalSent < fileSize)
    {
        size_t bytesToRead = (size_t)(
            fileSize - totalSent > BUFFER_SIZE
            ? BUFFER_SIZE
            : fileSize - totalSent
        );

        size_t bytesRead = fread(
            buffer, 1, bytesToRead, fp
        );

        if (bytesRead != bytesToRead)
            return false;

        if (!sendAll(s, buffer, (int)bytesRead))
            return false;

        totalSent += bytesRead;
    }

    return true;
}

bool transferFile(SOCKET s, const char* filename,
                  int choice, char* response)
{
    FILE* fp = fopen(filename, "rb");

    if (!fp)
    {
        cout << "Cannot open file!" << endl;
        return true;
    }

    uint64_t fileSize;

    if (!getFileSize(fp, fileSize))
    {
        cout << "Invalid file or file too large!" << endl;
        fclose(fp);
        return true;
    }

    char command[BUFFER_SIZE];

    snprintf(command, sizeof(command),
             "%d %s", choice, filename);

    if (!sendLine(s, command))
    {
        cout << "Command send failed!" << endl;
        fclose(fp);
        return false;
    }

    char ack[2];

    if (!recvAll(s, ack, 2))
    {
        cout << "Server disconnected!" << endl;
        fclose(fp);
        return false;
    }

    if (memcmp(ack, "OK", 2) != 0)
    {
        cout << "Server rejected file transfer!" << endl;
        fclose(fp);
        return true;
    }

    cout << "\nSending file..." << endl;
    cout << "File size: " << fileSize << " bytes" << endl;

    if (!sendFileSize(s, fileSize))
    {
        cout << "File size transmission failed!" << endl;
        fclose(fp);
        return false;
    }

    bool success = sendFileData(s, fp, fileSize);

    fclose(fp);

    if (!success)
    {
        cout << "File transfer failed!" << endl;
        return false;
    }

    cout << "File sent successfully!" << endl;

    if (!recvLine(s, response, BUFFER_SIZE))
    {
        cout << "Server disconnected!" << endl;
        return false;
    }

    cout << "Server: " << response << endl;

    return true;
}

void prepareHello(char* command)
{
    strcpy(command, "1");
}

bool textFileTransfer(SOCKET s, char* response)
{
    char filename[256];

    cout << "Enter text filename: ";
    cin >> filename;

    return transferFile(s, filename, 2, response);
}

void prepareArithmetic(char* command)
{
    char op;
    float a, b;

    cout << "Enter operation (+,-,*,/): ";
    cin >> op;

    cout << "Enter two numbers: ";
    cin >> a >> b;

    snprintf(command, BUFFER_SIZE,
             "3 %c %f %f", op, a, b);
}

void prepareTrigonometry(char* command)
{
    char func[10];
    float angle;

    cout << "Enter function (sin/cos/tan): ";
    cin >> func;

    cout << "Enter angle in degrees: ";
    cin >> angle;

    snprintf(command, BUFFER_SIZE,
             "4 %s %f", func, angle);
}

bool audioFileTransfer(SOCKET s, char* response)
{
    char filename[256];

    cout << "Enter audio filename: ";
    cin >> filename;

    return transferFile(s, filename, 5, response);
}

bool videoFileTransfer(SOCKET s, char* response)
{
    char filename[256];

    cout << "Enter video filename: ";
    cin >> filename;

    return transferFile(s, filename, 6, response);
}

int main()
{
    WSADATA wsaData;

    SOCKET clientSocket = INVALID_SOCKET;

    char buffer[BUFFER_SIZE];

    cout << "Starting client..." << endl;

    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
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

    if (connect(clientSocket,
                (sockaddr*)&serverAddress,
                sizeof(serverAddress)) == SOCKET_ERROR)
    {
        cout << "Connection failed: "
             << WSAGetLastError() << endl;

        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "Connected to server!" << endl;

    int choice;

    while (true)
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

        if (!(cin >> choice))
        {
            cout << "Invalid input!" << endl;
            break;
        }

        char command[BUFFER_SIZE] = {};

        if (choice == 1)
        {
            prepareHello(command);
        }

        else if (choice == 2)
        {
            if (!textFileTransfer(clientSocket, buffer))
                break;

            continue;
        }

        else if (choice == 3)
        {
            prepareArithmetic(command);
        }

        else if (choice == 4)
        {
            prepareTrigonometry(command);
        }

        else if (choice == 5)
        {
            if (!audioFileTransfer(clientSocket, buffer))
                break;

            continue;
        }

        else if (choice == 6)
        {
            if (!videoFileTransfer(clientSocket, buffer))
                break;

            continue;
        }

        else if (choice == 7)
        {
            sendLine(clientSocket, "7");
            break;
        }

        else
        {
            cout << "Invalid choice!" << endl;
            continue;
        }

        if (!sendLine(clientSocket, command))
        {
            cout << "Command send failed!" << endl;
            break;
        }

        if (!recvLine(clientSocket, buffer, BUFFER_SIZE))
        {
            cout << "Server disconnected!" << endl;
            break;
        }

        cout << "\nServer Reply: " << buffer << endl;
    }

    closesocket(clientSocket);

    WSACleanup();

    cout << "Client stopped." << endl;

    return 0;
}