#include <iostream>
#include <string>
#include <windows.h>

int main()
{
    SetConsoleOutputCP(CP_UTF8);

    std::string s = "01234";

    for (unsigned int i = s.size() - 1; i >= 0; i--)
    {
        std::cout << s[i] << std::endl;
    }
}
