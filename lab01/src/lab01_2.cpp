#include <iostream>
#include <windows.h>
#include <time.h>

unsigned long long factorial(int number)
{
    unsigned long long result = 1;

    for (int i = 2; i <= number; i++)
    {
        result *= i;
    }

    return result;
}

int main()
{
    SetConsoleOutputCP(CP_UTF8);

    const int count = 10000000;
    volatile int number = 10;
    unsigned long long sum = 0;

    clock_t start = clock();

    for (int i = 0; i < count; i++)
    {
        sum += factorial(number);
    }

    clock_t end = clock();
    double seconds = static_cast<double>(end - start) / CLOCKS_PER_SEC;

    std::cout << "10! = " << factorial(number) << std::endl;
    std::cout << "Контрольная сумма: " << sum << std::endl;
    std::cout << "Повторений: " << count << std::endl;
    std::cout << "Время: " << seconds << " секунд" << std::endl;
}
