#include <iostream>
#include <windows.h>
#include <string>
#include <thread>
#include <mutex>
#include <time.h>

std::mutex output_mutex;

unsigned long long factorial(int number)
{
    unsigned long long result = 1;

    for (int i = 2; i <= number; i++)
    {
        result *= i;
    }

    return result;
}

void Func(const std::string& name)
{
    const int count = 10000000;
    volatile int number = 10;
    unsigned long long sum = 0;

    for (int i = 0; i < count; i++)
    {
        sum += factorial(number);
    }

    std::lock_guard<std::mutex> lock(output_mutex);
    std::cout << name << ": 10! = " << factorial(number) << std::endl;
    std::cout << name << ": контрольная сумма = " << sum << std::endl;
}

double run_parallel()
{
    clock_t start = clock();

    std::thread thread1(Func, "t1");
    std::thread thread2(Func, "t2");

    thread1.join();
    thread2.join();

    clock_t end = clock();
    return static_cast<double>(end - start) / CLOCKS_PER_SEC;
}

double run_sequential()
{
    clock_t start = clock();

    Func("t1");
    Func("t2");

    clock_t end = clock();
    return static_cast<double>(end - start) / CLOCKS_PER_SEC;
}

int main()
{
    SetConsoleOutputCP(CP_UTF8);

    std::cout << "Параллельные потоки" << std::endl;
    double parallel_seconds = run_parallel();
    std::cout << "Время: " << parallel_seconds << " секунд" << std::endl;

    std::cout << "Последовательные вызовы" << std::endl;
    double sequential_seconds = run_sequential();
    std::cout << "Время: " << sequential_seconds << " секунд" << std::endl;
}
