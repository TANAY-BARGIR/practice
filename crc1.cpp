#include <iostream>
#include <string>
#include <winsock2.h>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

string xorDiv(string data, string gen) {
    int n = gen.length();
    string temp = data.substr(0, n);

    for (int i = n; i <= (int)data.length(); i++) {
        if (temp[0] == '1') {
            for (int j = 0; j < n; j++) {
                temp[j] = (temp[j] == gen[j]) ? '0' : '1';
            }
        }
        temp = temp.substr(1);
        if (i < (int)data.length()) {
            temp += data[i];
        }
    }
    return temp;
}

string CRC_Decode(string rx, string gen) {
    string rem = xorDiv(rx, gen);
    bool err = false;

    for (char c : rem) {
        if (c == '1') {
            err = true;
            break;
        }
    }

    if (!err) {
        cout << "No error" << endl;
    } else {
        cout << "Error detected (Remainder: " << rem << ")" << endl;
        bool fixed = false;

        for (int i = 0; i < (int)rx.length(); i++) {
            string test = rx;
            test[i] = (test[i] == '0') ? '1' : '0';
            string testRem = xorDiv(test, gen);

            bool ok = true;
            for (char c : testRem) {
                if (c == '1') {
                    ok = false;
                    break;
                }
            }

            if (ok) {
                cout << "Corrected at position: " << (i + 1) << endl;
                rx = test;
                cout << "Corrected code: " << rx << endl;
                fixed = true;
                break;
            }
        }

        if (!fixed) {
            cout << "Multi-bit error cannot be corrected" << endl;
        }
    }

    return rx.substr(0, rx.length() - (gen.length() - 1));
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
        string gen = "1011";
        cout << "Received: " << rx << endl;

        string data = CRC_Decode(rx, gen);
        int decimal = stoi(data, nullptr, 2);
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
