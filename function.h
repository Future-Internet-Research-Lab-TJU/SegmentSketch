#ifndef IPToInt_test_h
#define IPToInt_test_h


#include <iostream>
#include <string>
#include <sstream>
#include <cstdint>
#include <iomanip>

inline std::string ipToString(uint32_t ip)
{
    return std::to_string((ip >> 24) & 0xFF) + "." +
    std::to_string((ip >> 16) & 0xFF) + "." +
    std::to_string((ip >> 8) & 0xFF) + "." + 
    std::to_string(ip & 0xFF);
}

inline uint32_t ipToInt(const std::string& ip) 
{
    std::istringstream iss(ip);
    std::string byte;
    uint32_t result = 0;
    int shift = 24;
    while (std::getline(iss, byte, '.')) {
        result += (std::stoi(byte) << shift);
        shift -= 8;
    }
    return result;
}

inline uint32_t GetN(uint32_t DIP)
{
    return DIP & 0xFFFFFF00;
}

inline uint8_t GetH(uint32_t DIP)
{
    return DIP & 0x000000FF;
}

#endif