#include <iostream>
#include <string>
#include <winsock2.h>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

string Hamming_Decode(string rx) {
    int total = rx.length();
    int p = 4;
    int err = 0;

    for (int i = 0; i < p; i++) {
        int pos = 1 << i;
        int val = 0;

        for (int j = 1; j <= total; j++) {
            if ((j & pos) != 0) {
                val ^= (rx[j - 1] - '0');
            }
        }
        if (val != 0) {
            err += pos;
        }
    }

    if (err != 0 && err <= total) {
        cout << "Error at position: " << err << endl;
        rx[err - 1] = (rx[err - 1] == '0') ? '1' : '0';
        cout << "Corrected code: " << rx << endl;
    } else {
        cout << "No error" << endl;
    }

    string data = "";
    for (int i = 1; i <= total; i++) {
        if ((i & (i - 1)) != 0) {
            data += rx[i - 1];
        }
    }
    return data;
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET sfd, cfd;
    struct sockaddr_in addr;
    int len = sizeof(addr);
    char buf[1024] = {0};

    sfd = socket(AF_INET, SOCK_STREAM, 0);

    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(8080);

    bind(sfd, (struct sockaddr *)&addr, sizeof(addr));
    listen(sfd, 3);
    cout << "Waiting for connection..." << endl;

    cfd = accept(sfd, (struct sockaddr *)&addr, &len);

    int n = recv(cfd, buf, 1024, 0);
    if (n > 0) {
        string rx(buf, n);
        cout << "Received: " << rx << endl;

        string data = Hamming_Decode(rx);
        int decimal  = stoi(data, nullptr, 2);
        char ch = static_cast<char>(decimal);

        cout << "Data: " << data << endl;
        cout << "Decimal ASCII: " << decimal << endl;
        cout << "ASCII: " << ch << endl;
    }

    closesocket(cfd);
    closesocket(sfd);
    WSACleanup();
    return 0;
}
