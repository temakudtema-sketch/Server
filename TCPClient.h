#ifndef TCP_CLIENT_H
#define TCP_CLIENT_H

#define _WIN32_WINNT 0x0600
#define _CRT_SECURE_NO_WARNINGS

#include <iostream>
#include <string>
#include <signal.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

class TCPClient {
    int sock;
    string address;
    int port;
    struct sockaddr_in server;
    bool winsockInitialized;

public:
    TCPClient() : sock(-1), port(0), address(""), winsockInitialized(false) {
        WSADATA wsaData;
        if (WSAStartup(MAKEWORD(2, 2), &wsaData) == 0)
            winsockInitialized = true;
        else
            cerr << "WSAStartup failed" << endl;
    }

    ~TCPClient() {
        if (sock != -1) closesocket(sock);
        if (winsockInitialized) WSACleanup();
    }

    bool setup(string address, int port) {
        if (!winsockInitialized) return false;
        if (sock == -1) {
            sock = socket(AF_INET, SOCK_STREAM, 0);
            if (sock == INVALID_SOCKET) {
                cerr << "Could not create socket. Error: " << WSAGetLastError() << endl;
                return false;
            }
        }
        server.sin_family = AF_INET;
        server.sin_port = htons(port);

        if (inet_pton(AF_INET, address.c_str(), &server.sin_addr) == 1) {
            // IP-адрес
        }
        else {
            struct addrinfo hints, * res;
            memset(&hints, 0, sizeof hints);
            hints.ai_family = AF_INET;
            hints.ai_socktype = SOCK_STREAM;
            if (getaddrinfo(address.c_str(), NULL, &hints, &res) != 0) {
                cerr << "Failed to resolve hostname: " << address << endl;
                return false;
            }
            server.sin_addr = ((struct sockaddr_in*)res->ai_addr)->sin_addr;
            freeaddrinfo(res);
        }

        if (connect(sock, (struct sockaddr*)&server, sizeof(server)) == SOCKET_ERROR) {
            cerr << "Connection failed. Error: " << WSAGetLastError() << endl;
            closesocket(sock);
            sock = -1;
            return false;
        }
        return true;
    }

    bool Send(string data) {
        if (sock == -1) return false;
        int sent = send(sock, data.c_str(), data.size(), 0);
        if (sent == SOCKET_ERROR) {
            cerr << "Send failed. Error: " << WSAGetLastError() << endl;
            return false;
        }
        return true;
    }

    string read() {
        string result;
        char ch;
        while (true) {
            int received = recv(sock, &ch, 1, 0);
            if (received == SOCKET_ERROR) {
                cerr << "Receive failed. Error: " << WSAGetLastError() << endl;
                return "";
            }
            if (received == 0) break; // соединение закрыто
            if (ch == '\n') break;
            result += ch;
        }
        return result;
    }

    void exit() {
        if (sock != -1) {
            closesocket(sock);
            sock = -1;
        }
    }
};

#endif