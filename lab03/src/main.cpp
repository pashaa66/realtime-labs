#include <functional>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>
#include <windows.h>

int coins = 101;
std::string next_thief = "Боб";
std::mutex coins_mutex;

void coin_sharing(std::string name, int& thief_coins, int& companion_coins)
{
    while (true)
    {
        std::lock_guard<std::mutex> lock(coins_mutex);

        if (coins == 0 || (coins == 1 && thief_coins == companion_coins))
        {
            break;
        }

        if (next_thief == name && thief_coins <= companion_coins)
        {
            --coins;
            ++thief_coins;
            next_thief = name == "Боб" ? "Том" : "Боб";

            if (name == "Боб")
            {
                std::cout << "Боб: " << thief_coins << ", Том: " << companion_coins;
            }
            else
            {
                std::cout << "Боб: " << companion_coins << ", Том: " << thief_coins;
            }
            std::cout << ", осталось: " << coins << std::endl;
        }
    }
}

int main(int argc, char* argv[])
{
    SetConsoleOutputCP(CP_UTF8);

    if (argc > 1)
    {
        coins = std::stoi(argv[1]);
    }

    int Bob_coins = 0;
    int Tom_coins = 0;

    std::thread Bob(coin_sharing, "Боб", std::ref(Bob_coins), std::ref(Tom_coins));
    std::thread Tom(coin_sharing, "Том", std::ref(Tom_coins), std::ref(Bob_coins));

    Bob.join();
    Tom.join();

    std::cout << "Итого: Боб " << Bob_coins << ", Том " << Tom_coins
              << ", покойнику " << coins << std::endl;
}
