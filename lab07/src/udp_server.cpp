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

    SOCKET in = socket(AF_INET, SOCK_DGRAM, 0);
    if (in == INVALID_SOCKET)
    {
        std::cout << "Не удалось создать сокет: " << WSAGetLastError() << std::endl;
        WSACleanup();
        return 1;
    }

    sockaddr_in serverHint{};
    serverHint.sin_family = AF_INET;
    serverHint.sin_port = htons(54000);
    inet_pton(AF_INET, "127.0.0.1", &serverHint.sin_addr);

    if (bind(in, reinterpret_cast<sockaddr*>(&serverHint), sizeof(serverHint)) == SOCKET_ERROR)
    {
        std::cout << "Не удалось привязать сокет: " << WSAGetLastError() << std::endl;
        closesocket(in);
        WSACleanup();
        return 1;
    }

    DWORD timeout = 5000;
    setsockopt(in, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&timeout), sizeof(timeout));

    std::cout << "UDP сервер запущен на 127.0.0.1:54000" << std::endl;

    bool running = true;
    while (running)
    {
        sockaddr_in client{};
        int clientLength = sizeof(client);
        char buf[1024]{};

        int bytesIn = recvfrom(in, buf, sizeof(buf), 0, reinterpret_cast<sockaddr*>(&client), &clientLength);
        if (bytesIn == SOCKET_ERROR)
        {
            if (WSAGetLastError() == WSAETIMEDOUT)
            {
                std::cout << "Таймаут ожидания. Сервер завершает работу." << std::endl;
                break;
            }
            std::cout << "Ошибка приема: " << WSAGetLastError() << std::endl;
            break;
        }

        std::string message(buf, bytesIn);
        if (!message.empty() && message.back() == '\0')
        {
            message.pop_back();
        }
        char clientIp[INET_ADDRSTRLEN]{};
        inet_ntop(AF_INET, &client.sin_addr, clientIp, sizeof(clientIp));
        std::cout << "Сообщение от " << clientIp << ": " << message << std::endl;

        if (sendto(in, message.c_str(), static_cast<int>(message.size()) + 1, 0,
            reinterpret_cast<sockaddr*>(&client), clientLength) == SOCKET_ERROR)
        {
            std::cout << "Ошибка отправки ответа: " << WSAGetLastError() << std::endl;
            break;
        }

        if (message == "exit")
        {
            running = false;
        }
    }

    closesocket(in);
    WSACleanup();
    std::cout << "UDP сервер завершил работу" << std::endl;
    return 0;
}
