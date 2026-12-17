#include <iostream>
#include <string>
#include <WS2tcpip.h>

int main()
{
    WSADATA data;
    int wsOk = WSAStartup(MAKEWORD(2, 2), &data);
    if (wsOk != 0)
    {
        std::cout << "Не удалось запустить WinSock: " << wsOk << std::endl;
        return 1;
    }

    SOCKET out = socket(AF_INET, SOCK_DGRAM, 0);
    if (out == INVALID_SOCKET)
    {
        std::cout << "Не удалось создать сокет: " << WSAGetLastError() << std::endl;
        WSACleanup();
        return 1;
    }

    sockaddr_in server{};
    server.sin_family = AF_INET;
    server.sin_port = htons(54000);
    inet_pton(AF_INET, "127.0.0.1", &server.sin_addr);

    DWORD timeout = 5000;
    setsockopt(out, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&timeout), sizeof(timeout));

    std::cout << "UDP клиент. Введите сообщение, exit для выхода." << std::endl;
    std::string message;
    bool running = true;
    while (running && std::getline(std::cin, message))
    {
        int sendOk = sendto(out, message.c_str(), static_cast<int>(message.size()) + 1, 0,
            reinterpret_cast<sockaddr*>(&server), sizeof(server));
        if (sendOk == SOCKET_ERROR)
        {
            std::cout << "Ошибка отправки: " << WSAGetLastError() << std::endl;
            break;
        }

        char buf[1024]{};
        sockaddr_in from{};
        int fromLength = sizeof(from);
        int bytesIn = recvfrom(out, buf, sizeof(buf), 0, reinterpret_cast<sockaddr*>(&from), &fromLength);
        if (bytesIn == SOCKET_ERROR)
        {
            if (WSAGetLastError() == WSAETIMEDOUT)
            {
                std::cout << "Таймаут ожидания ответа." << std::endl;
            }
            else
            {
                std::cout << "Ошибка приема: " << WSAGetLastError() << std::endl;
            }
            break;
        }

        std::string response(buf, bytesIn);
        if (!response.empty() && response.back() == '\0')
        {
            response.pop_back();
        }
        std::cout << "Ответ сервера: " << response << std::endl;
        if (message == "exit")
        {
            running = false;
        }
    }

    closesocket(out);
    WSACleanup();
    std::cout << "UDP клиент завершил работу" << std::endl;
    return 0;
}
