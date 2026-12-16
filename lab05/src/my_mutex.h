#pragma once

#include <atomic>
#include <thread>

class my_mutex
{
public:
    void lock()
    {
        while (true)
        {
            bool expected = false;
            if (locked.compare_exchange_strong(expected, true))
            {
                return;
            }
            std::this_thread::yield();
        }
    }

    void unlock()
    {
        locked.store(false);
    }

private:
    std::atomic<bool> locked{ false };
};
