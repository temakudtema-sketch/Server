#define _CRT_SECURE_NO_WARNINGS
#include "TCPClient.h"

using namespace std;

TCPClient tcp;
bool running = true;

// Поток для приёма сообщений от сервера
DWORD WINAPI ReceiveThread(LPVOID lpParam) {
    while (running) {
        string msg = tcp.read();   // блокируется до получения строки
        if (msg.empty()) {
            cerr << "\nConnection lost." << endl;
            running = false;
            break;
        }
        cout << "\rServer: " << msg << "\n> ";
        fflush(stdout);
    }
    return 0;
}

void sig_exit(int s) {
    running = false;
    tcp.exit();
    exit(0);
}

int main() {
    signal(SIGINT, sig_exit);

    if (!tcp.setup("172.20.10.5", 11999)) {
        cerr << "Failed to connect to server." << endl;
        return 1;
    }
    cout << "Connected. Type messages and press Enter. Ctrl+C to exit." << endl;

    // Запускаем поток приёма
    HANDLE hRecv = CreateThread(NULL, 0, ReceiveThread, NULL, 0, NULL);
    if (hRecv == NULL) {
        cerr << "Failed to create receive thread." << endl;
        return 1;
    }

    // Основной поток отправляет сообщения
    string input;
    while (running) {
        cout << "> ";
        getline(cin, input);
        if (!running) break;
        if (input.empty()) continue;
        if (!tcp.Send(input + "\n")) {
            cerr << "Send failed." << endl;
            break;
        }
    }

    running = false;
    tcp.exit();
    WaitForSingleObject(hRecv, INFINITE);
    return 0;
}