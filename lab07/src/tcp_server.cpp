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

    SOCKET listening = socket(AF_INET, SOCK_STREAM, 0);
    if (listening == INVALID_SOCKET)
    {
        std::cout << "Не удалось создать сокет: " << WSAGetLastError() << std::endl;
        WSACleanup();
        return 1;
    }

    sockaddr_in server{};
    server.sin_family = AF_INET;
    server.sin_port = htons(54000);
    inet_pton(AF_INET, "127.0.0.1", &server.sin_addr);

    if (bind(listening, reinterpret_cast<sockaddr*>(&server), sizeof(server)) == SOCKET_ERROR)
    {
        std::cout << "Не удалось привязать сокет: " << WSAGetLastError() << std::endl;
        closesocket(listening);
        WSACleanup();
        return 1;
    }

    if (listen(listening, SOMAXCONN) == SOCKET_ERROR)
    {
        std::cout << "Не удалось начать прослушивание: " << WSAGetLastError() << std::endl;
        closesocket(listening);
        WSACleanup();
        return 1;
    }

    std::cout << "TCP сервер ждет подключение на 127.0.0.1:54000" << std::endl;
    fd_set readSet;
    FD_ZERO(&readSet);
    FD_SET(listening, &readSet);
    timeval timeout{};
    timeout.tv_sec = 5;

    int ready = select(0, &readSet, nullptr, nullptr, &timeout);
    if (ready == 0)
    {
        std::cout << "Таймаут ожидания подключения." << std::endl;
        closesocket(listening);
        WSACleanup();
        return 0;
    }
    if (ready == SOCKET_ERROR)
    {
        std::cout << "Ошибка ожидания подключения: " << WSAGetLastError() << std::endl;
        closesocket(listening);
        WSACleanup();
        return 1;
    }

    SOCKET client = accept(listening, nullptr, nullptr);
    closesocket(listening);
    if (client == INVALID_SOCKET)
    {
        std::cout << "Не удалось принять подключение: " << WSAGetLastError() << std::endl;
        WSACleanup();
        return 1;
    }

    std::cout << "TCP клиент подключен" << std::endl;
    bool running = true;
    while (running)
    {
        FD_ZERO(&readSet);
        FD_SET(client, &readSet);
        timeout.tv_sec = 5;
        timeout.tv_usec = 0;

        ready = select(0, &readSet, nullptr, nullptr, &timeout);
        if (ready == 0)
        {
            std::cout << "Таймаут ожидания сообщения." << std::endl;
            break;
        }
        if (ready == SOCKET_ERROR)
        {
            std::cout << "Ошибка ожидания сообщения: " << WSAGetLastError() << std::endl;
            break;
        }

        char buf[1024]{};
        int bytesIn = recv(client, buf, sizeof(buf), 0);
        if (bytesIn <= 0)
        {
            std::cout << "Клиент отключился" << std::endl;
            break;
        }

        std::string message(buf, bytesIn);
        if (!message.empty() && message.back() == '\0')
        {
            message.pop_back();
        }
        std::cout << "Сообщение клиента: " << message << std::endl;
        if (send(client, message.c_str(), static_cast<int>(message.size()) + 1, 0) == SOCKET_ERROR)
        {
            std::cout << "Ошибка отправки ответа: " << WSAGetLastError() << std::endl;
            break;
        }

        if (message == "exit")
        {
            running = false;
        }
    }

    closesocket(client);
    WSACleanup();
    std::cout << "TCP сервер завершил работу" << std::endl;
    return 0;
}
