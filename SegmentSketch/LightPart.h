#ifndef LPart
#define LPart

#include <cstring>
#include <algorithm>
#include <iostream>
#include "BOBHash32.h"
#include "../function.h"
#include "param.h"

using namespace std;

class LightPart
{
protected:
	uint32_t length;
	uint8_t *counters[HASH_NUM]; 
	BOBHash32 *bobhash[HASH_NUM];

public:
	LightPart() {}
	LightPart(uint64_t Memory) { Init(Memory); }
	~LightPart() { Clear(); }

	void Init(uint64_t Memory)
	{
		length = Memory / HASH_NUM / sizeof(uint8_t) * 2;
		for (int i = 0; i < HASH_NUM; ++i)
		{
			counters[i] = new uint8_t[length];
			memset(counters[i], 0, length * sizeof(uint8_t) / 2);
			bobhash[i] = new BOBHash32(750 + i);
		}
	}

	void Clear()
	{
		for (int i = 0; i < HASH_NUM; ++i)
		{
			delete[] counters[i];
			if (bobhash[i])
				delete bobhash[i];
		}
	}

	// Return 1 indicates that the insertion is successful
	// Return 0 means overflow before insertion
	bool Insert(uint32_t key, uint32_t len, uint32_t *hashvalue)
	{
        uint64_t counterIndex[HASH_NUM]; //Global counter index
        uint64_t indexInCounter[HASH_NUM]; //4-bit intra-counter index
        uint64_t value[HASH_NUM]; //Counter value
        uint32_t minVal = 15;
		bool judge = false;

        for(int i = 0; i < HASH_NUM; ++i)
		{
            counterIndex[i] = hashvalue[i] % length / 2; 
            indexInCounter[i] = hashvalue[i] % length % 2; 
            value[i] = GetFourBit(counters[i][counterIndex[i]], indexInCounter[i]); 
            //Find the minimum counter value
            if(value[i] < minVal)
                minVal = value[i];
		}

		if(minVal < tau_1)
		{
			for(int i = 0; i < HASH_NUM; ++i)
            {
                if(value[i] == minVal) //If the counter value is equal to the minimum value, increment the counter value by 1.
                {
				    switch (indexInCounter[i])
                    {
                        case 0:
                            counters[i][counterIndex[i]] = (counters[i][counterIndex[i]] & 0xf) + ((minVal + 1) << 4);
                            break;
                        case 1: 
                            counters[i][counterIndex[i]] = (counters[i][counterIndex[i]] & 0xf0) + (minVal) + 1;
                            break;
                    }
                }
            }
			judge = true;
		}
		return judge;
	}

    // Return the minimum counter value among the 3 rows.
	uint8_t Query(uint32_t key, uint16_t len)
	{
		uint32_t hashvalue[HASH_NUM];

        uint32_t nAddr = GetN(key);
        uint8_t hAddr = GetH(key); 

        uint64_t counterIndex[HASH_NUM];
        uint64_t indexInCounter[HASH_NUM]; 
        uint64_t value[HASH_NUM]; 
        uint32_t minVal = tau_1;
        for(int i = 0; i < HASH_NUM; ++i)
        {
			hashvalue[i] = bobhash[i]->run(reinterpret_cast<char*>(&nAddr), len) ^ key + hAddr;
            counterIndex[i] = hashvalue[i] % length / 2; 
            indexInCounter[i] = hashvalue[i] % length % 2; 
            value[i] = GetFourBit(counters[i][counterIndex[i]], indexInCounter[i]); 
            
            if(value[i] < minVal)
                minVal = value[i];
        }
		return minVal;
	}

	uint8_t Query(uint32_t key, uint16_t len, uint32_t *hashvalue)
	{
        uint32_t nAddr = GetN(key);
        uint8_t hAddr = GetH(key); 

		uint32_t index_value[HASH_NUM];
        uint64_t counterIndex[HASH_NUM]; 
        uint64_t indexInCounter[HASH_NUM]; 
        uint64_t value[HASH_NUM];
        uint32_t minVal = tau_1;
        for(int i = 0; i < HASH_NUM; ++i)
        {
            index_value[i] = hashvalue[i] ^ key + hAddr;
			counterIndex[i] = hashvalue[i] % length / 2;
            indexInCounter[i] = hashvalue[i] % length % 2;
            value[i] = GetFourBit(counters[i][counterIndex[i]], indexInCounter[i]);
            
            if(value[i] < minVal)
                minVal = value[i];
        }
		return minVal;
	}
};

#endif