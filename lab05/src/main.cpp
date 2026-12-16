#include <array>
#include <chrono>
#include <functional>
#include <iostream>
#include <string>
#include <thread>
#include <windows.h>
#include "my_mutex.h"

const int DAYS = 5;
const int INITIAL_NUGGETS = 3000;
const int DEATH_LIMIT = 10000;

my_mutex table_mutex;
std::array<int, 3> dishes;
std::array<int, 3> eaten;
std::array<bool, 3> finished_eating;
int current_day;
int outcome;

void fat_guy(int id, int gluttony)
{
    for (int day = 1; day <= DAYS; ++day)
    {
        while (true)
        {
            bool done = false;
            {
                table_mutex.lock();
                if (outcome != 0)
                {
                    table_mutex.unlock();
                    return;
                }

                if (current_day == day && !finished_eating[id])
                {
                    if (eaten[id] > DEATH_LIMIT)
                    {
                        finished_eating[id] = true;
                    }
                    else
                    {
                        int amount = gluttony;
                        if (amount > dishes[id])
                        {
                            amount = dishes[id];
                        }

                        dishes[id] -= amount;
                        eaten[id] += amount;
                        finished_eating[id] = true;

                        if (dishes[id] == 0)
                        {
                            outcome = 1;
                        }
                    }

                    if (eaten[0] > DEATH_LIMIT && eaten[1] > DEATH_LIMIT && eaten[2] > DEATH_LIMIT)
                    {
                        outcome = 2;
                    }
                    done = true;
                }
                table_mutex.unlock();
            }

            if (done)
            {
                break;
            }
            std::this_thread::yield();
        }
    }
}

void cook(int efficiency_factor)
{
    for (int day = 1; day <= DAYS; ++day)
    {
        std::this_thread::sleep_for(std::chrono::seconds(1));

        {
            table_mutex.lock();
            if (outcome != 0)
            {
                table_mutex.unlock();
                return;
            }

            for (int i = 0; i < 3; ++i)
            {
                dishes[i] += efficiency_factor;
                finished_eating[i] = false;
            }
            current_day = day;
            table_mutex.unlock();
        }

        while (true)
        {
            bool all_finished = false;
            {
                table_mutex.lock();
                if (outcome != 0)
                {
                    table_mutex.unlock();
                    return;
                }

                all_finished = finished_eating[0] && finished_eating[1] && finished_eating[2];
                table_mutex.unlock();
            }

            if (all_finished)
            {
                break;
            }
            std::this_thread::yield();
        }
    }

    table_mutex.lock();
    if (outcome == 0)
    {
        outcome = 3;
    }
    table_mutex.unlock();
}

void run_scenario(const std::string& name, int gluttony, int efficiency_factor)
{
    dishes = {INITIAL_NUGGETS, INITIAL_NUGGETS, INITIAL_NUGGETS};
    eaten = {0, 0, 0};
    finished_eating = {false, false, false};
    current_day = 0;
    outcome = 0;

    std::cout << "Сценарий: " << name << std::endl;
    std::cout << "gluttony = " << gluttony
              << ", efficiency_factor = " << efficiency_factor << std::endl;

    std::thread cook_thread(cook, efficiency_factor);
    std::thread fat_guy1(fat_guy, 0, gluttony);
    std::thread fat_guy2(fat_guy, 1, gluttony);
    std::thread fat_guy3(fat_guy, 2, gluttony);

    cook_thread.join();
    fat_guy1.join();
    fat_guy2.join();
    fat_guy3.join();

    if (outcome == 1)
    {
        std::cout << "Исход: Кука уволили" << std::endl;
    }
    else if (outcome == 2)
    {
        std::cout << "Исход: Кук не получил зарплату" << std::endl;
    }
    else
    {
        std::cout << "Исход: Кук уволился сам" << std::endl;
    }
    std::cout << std::endl;
}

void increment_counter(int& counter)
{
    for (int i = 0; i < 1000000; ++i)
    {
        table_mutex.lock();
        ++counter;
        table_mutex.unlock();
    }
}

void check_mutex()
{
    int counter = 0;
    std::thread first(increment_counter, std::ref(counter));
    std::thread second(increment_counter, std::ref(counter));
    first.join();
    second.join();

    std::cout << "Проверка my_mutex: счётчик = " << counter << std::endl;
}

int main()
{
    SetConsoleOutputCP(CP_UTF8);

    run_scenario("Кука уволили", 5000, 1);
    run_scenario("Кук не получил зарплату", 2500, 3000);
    run_scenario("Кук уволился сам", 1, 1);

    check_mutex();
}
