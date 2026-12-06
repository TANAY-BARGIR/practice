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

string CRC_Encode(string s, string gen) {
    string padded = s + string(gen.length() - 1, '0');
    string rem = xorDiv(padded, gen);
    return s + rem;
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    string s;
    string gen = "1011";
    cout << "Enter binary string: ";
    cin >> s;

    string code = CRC_Encode(s, gen);
    cout << "Encoded: " << code << endl;

    int err;
    cout << "Enter error bit position (0 for none): ";
    cin >> err;

    if (err > 0 && err <= (int)code.length()) {
        code[err - 1] = (code[err - 1] == '0') ? '1' : '0';
        cout << "Sent: " << code << endl;
    }

    SOCKET sock = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(8080);
    addr.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(sock, (struct sockaddr *)&addr, sizeof(addr)) == SOCKET_ERROR) {
        cout << "Connection failed" << endl;
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    send(sock, code.c_str(), code.length(), 0);
    cout << "Sent successfully" << endl;

    closesocket(sock);
    WSACleanup();
    return 0;
}
