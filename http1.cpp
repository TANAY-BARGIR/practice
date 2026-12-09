
#include <iostream>
#include <string>
#include <cstring>
#include <sstream>
#include <algorithm>

#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "Ws2_32.lib")

using namespace std;

const int PORT = 8080;

// Generate HTTP response
string makeResponse(string version, int status,
                    string message, string body) {

    stringstream response;

    response << version << " " << status << " " << message << "\r\n";
    response << "Content-Type: text/html; charset=UTF-8\r\n";
    response << "Content-Length: " << body.length() << "\r\n";
    response << "\r\n";
    response << body;

    return response.str();
}

// Process HTTP request
string processRequest(string request, string version) {

    stringstream ss(request);
    string method, path, httpVersion;

    ss >> method >> path >> httpVersion;

    cout << "\nReceived Request: " << method
         << " " << path << " " << httpVersion << endl;

    if (method != "GET") {
        return makeResponse(version, 405, "Method Not Allowed",
            "<h1>405 - Method Not Allowed</h1>");
    }

    if (path == "/" || path == "/ok") {
        return makeResponse(version, 200, "OK",
            "<h1>200 - OK</h1>"
            "<p>Welcome to the C++ HTTP Server!</p>");
    }

    if (path == "/created") {
        return makeResponse(version, 201, "Created",
            "<h1>201 - Created</h1>"
            "<p>Resource created successfully.</p>");
    }

    if (path == "/bad") {
        return makeResponse(version, 400, "Bad Request",
            "<h1>400 - Bad Request</h1>");
    }

    if (path == "/unauthorized") {
        return makeResponse(version, 401, "Unauthorized",
            "<h1>401 - Unauthorized</h1>");
    }

    if (path == "/forbidden") {
        return makeResponse(version, 403, "Forbidden",
            "<h1>403 - Forbidden</h1>");
    }

    if (path == "/notfound") {
        return makeResponse(version, 404, "Not Found",
            "<h1>404 - Page Not Found</h1>");
    }

    if (path == "/error") {
        return makeResponse(version, 500, "Internal Server Error",
            "<h1>500 - Internal Server Error</h1>");
    }

    return makeResponse(version, 404, "Not Found",
        "<h1>404 - Resource Not Found</h1>");
}

// Send complete response
bool sendAll(SOCKET clientSocket, const string& response) {

    size_t totalSent = 0;

    while (totalSent < response.size()) {

        int bytesSent = send(
            clientSocket,
            response.c_str() + totalSent,
            static_cast<int>(response.size() - totalSent),
            0
        );

        if (bytesSent == SOCKET_ERROR || bytesSent == 0)
            return false;

        totalSent += bytesSent;
    }

    return true;
}

// Main function
int main() {

    WSADATA wsaData;

    // Initialize Winsock
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        cerr << "WSAStartup failed!" << endl;
        return 1;
    }

    SOCKET serverSocket, clientSocket;

    sockaddr_in serverAddr, clientAddr;

    int addrLen = sizeof(clientAddr);

    // Create socket
    serverSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

    if (serverSocket == INVALID_SOCKET) {
        cerr << "Socket creation failed!" << endl;
        WSACleanup();
        return 1;
    }

    // Set socket option
    BOOL opt = TRUE;

    setsockopt(
        serverSocket,
        SOL_SOCKET,
        SO_REUSEADDR,
        (const char*)&opt,
        sizeof(opt)
    );

    // Configure server address
    memset(&serverAddr, 0, sizeof(serverAddr));

    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(PORT);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    // Bind socket
    if (bind(
        serverSocket,
        (sockaddr*)&serverAddr,
        sizeof(serverAddr)
    ) == SOCKET_ERROR) {

        cerr << "Bind failed! Error: "
             << WSAGetLastError() << endl;

        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    // Listen for clients
    if (listen(serverSocket, 5) == SOCKET_ERROR) {

        cerr << "Listen failed!" << endl;

        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "HTTP Server Started Successfully!" << endl;
    cout << "Listening on port " << PORT << endl;
    cout << "Open http://localhost:8080 in your browser." << endl;

    // Accept client connections
    while (true) {

        clientSocket = accept(
            serverSocket,
            (sockaddr*)&clientAddr,
            &addrLen
        );

        if (clientSocket == INVALID_SOCKET) {
            cerr << "Client connection failed! Error: "
                 << WSAGetLastError() << endl;
            continue;
        }

        cout << "\nClient Connected!" << endl;

        bool keepAlive = true;

        while (keepAlive) {

            char buffer[8192] = {0};

            int bytes = recv(
                clientSocket,
                buffer,
                sizeof(buffer) - 1,
                0
            );

            if (bytes <= 0)
                break;

            string request(buffer, bytes);

            stringstream ss(request);

            string method, path, version;

            ss >> method >> path >> version;

            if (version != "HTTP/1.0" &&
                version != "HTTP/1.1") {

                string response = makeResponse(
                    "HTTP/1.1",
                    505,
                    "HTTP Version Not Supported",
                    "<h1>505 - HTTP Version Not Supported</h1>"
                );

                response.insert(
                    response.find("\r\n") + 2,
                    "Connection: close\r\n"
                );

                sendAll(clientSocket, response);
                break;
            }

            // Determine connection behavior
            string lowerRequest = request;

            transform(
                lowerRequest.begin(),
                lowerRequest.end(),
                lowerRequest.begin(),
                [](unsigned char c) {
                    return static_cast<char>(tolower(c));
                }
            );

            bool requestedClose =
                lowerRequest.find("connection: close") != string::npos;

            bool requestedKeepAlive =
                lowerRequest.find("connection: keep-alive") != string::npos;

            if (version == "HTTP/1.0")
                keepAlive = requestedKeepAlive && !requestedClose;
            else
                keepAlive = !requestedClose;

            // Process request
            string response = processRequest(request, version);

            if (keepAlive) {
                response.insert(
                    response.find("\r\n") + 2,
                    "Connection: keep-alive\r\n"
                );
            }
            else {
                response.insert(
                    response.find("\r\n") + 2,
                    "Connection: close\r\n"
                );
            }

            // Send response
            if (!sendAll(clientSocket, response)) {
                cerr << "Response sending failed!" << endl;
                break;
            }

            cout << "Response Sent Successfully!" << endl;
            cout << "HTTP Version: " << version << endl;

            if (keepAlive)
                cout << "Connection: Keep-Alive" << endl;
            else
                cout << "Connection: Close" << endl;

            if (!keepAlive)
                break;
        }

        // Close client socket
        closesocket(clientSocket);

        cout << "Client Disconnected!" << endl;
    }

    // Cleanup
    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
