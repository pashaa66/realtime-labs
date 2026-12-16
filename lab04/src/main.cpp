#include <array>
#include <chrono>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>
#include <windows.h>

const int DAYS = 5;
const int INITIAL_NUGGETS = 3000;
const int DEATH_LIMIT = 10000;

std::mutex table_mutex;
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
                std::lock_guard<std::mutex> lock(table_mutex);
                if (outcome != 0)
                {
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
            std::lock_guard<std::mutex> lock(table_mutex);
            if (outcome != 0)
            {
                return;
            }

            for (int i = 0; i < 3; ++i)
            {
                dishes[i] += efficiency_factor;
                finished_eating[i] = false;
            }
            current_day = day;
        }

        while (true)
        {
            bool all_finished = false;
            {
                std::lock_guard<std::mutex> lock(table_mutex);
                if (outcome != 0)
                {
                    return;
                }

                all_finished = finished_eating[0] && finished_eating[1] && finished_eating[2];
            }

            if (all_finished)
            {
                break;
            }
            std::this_thread::yield();
        }
    }

    std::lock_guard<std::mutex> lock(table_mutex);
    if (outcome == 0)
    {
        outcome = 3;
    }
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

int main()
{
    SetConsoleOutputCP(CP_UTF8);

    run_scenario("Кука уволили", 5000, 1);
    run_scenario("Кук не получил зарплату", 2500, 3000);
    run_scenario("Кук уволился сам", 1, 1);
}
