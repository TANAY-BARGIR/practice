// Write a program for error detection and correction for 7/8 bits ASCII codes using Hamming Codes or CRC. Demonstrate the packets captured traces using Wireshark Packet Analyzer Tool for peer to peer mode


#include <iostream>
#include <string>
#include <bitset>
#include <winsock2.h>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

string Hamming_Encode(string s)
{
    int len = s.length();
    int p = 4;
    int total = len + p;

    string res(total, '0');

    int k = 0;

    for (int i = 1; i <= total; i++)
    {
        if ((i & (i - 1)) != 0)
        {
            res[i - 1] = s[k++];
        }
    }

    for (int i = 0; i < p; i++)
    {
        int pos = 1 << i;
        int val = 0;

        for (int j = 1; j <= total; j++)
        {
            if ((j & pos) != 0 && j != pos)
            {
                val ^= (res[j - 1] - '0');
            }
        }

        res[pos - 1] = val + '0';
    }

    return res;
}

int main()
{
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    int decimal;

    cout << "Enter Decimal ASCII Value (0-127): ";
    cin >> decimal;

    if (decimal < 0 || decimal > 127)
    {
        cout << "Invalid ASCII value!" << endl;
        WSACleanup();
        return 1;
    }

    string s = bitset<8>(decimal).to_string();

    cout << "\nBinary ASCII: " << s << endl;

    string code = Hamming_Encode(s);

    cout << "Hamming Encoded: " << code << endl;

    int err;

    cout << "Enter error bit position (0 for none): ";
    cin >> err;

    if (err > 0 && err <= (int)code.length())
    {
        code[err - 1] = (code[err - 1] == '0') ? '1' : '0';
        cout << "Error introduced!" << endl;
    }
    else if (err != 0)
    {
        cout << "Invalid error position!" << endl;
        WSACleanup();
        return 1;
    }

    cout << "Sent Data: " << code << endl;

    SOCKET sock = socket(AF_INET, SOCK_STREAM, 0);

    if (sock == INVALID_SOCKET)
    {
        cout << "Socket creation failed!" << endl;
        WSACleanup();
        return 1;
    }

    sockaddr_in addr{};

    addr.sin_family = AF_INET;
    addr.sin_port = htons(8080);
    addr.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(sock, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR)
    {
        cout << "Connection failed!" << endl;
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    send(sock, code.c_str(), (int)code.length(), 0);

    cout << "Sent successfully!" << endl;

    closesocket(sock);
    WSACleanup();

    return 0;
}
                                                                                                                                                                                                                                                               
