#ifndef TopPart_h
#define TopPart_h

#include <cstring>
#include <algorithm>
#include <iostream>
#include "BOBHash32.h"
#include "../function.h"
#include "param.h"

using namespace std;

// If a hash collision occurs, the matching position is allowed to shift backward by three bits.
#define moveSize 3

// Each bucket contains a flow key, a flow size counter, and a persistence counter.
struct HeavyBucket
{
    uint32_t flowkey;
    uint32_t flowsizeCounter;
    uint32_t persistenceCounter;
};

class HeavyPart
{
protected:
    HeavyBucket *hBucket;
	BOBHash32 *bobhash;
	int index;
    int length;

public:
	HeavyPart() {}
	HeavyPart(uint64_t Memory) { Init(Memory); }
	~HeavyPart() { Clear(); }

	void Init(uint64_t Memory) //KB * 1024 * 8 bit
	{
        length = Memory / sizeof(HeavyBucket);
        hBucket = new HeavyBucket[length];
        memset(hBucket, 0, sizeof(HeavyBucket) * length);
		bobhash = new BOBHash32(750);
	}

	void Clear()
	{
		delete[] hBucket;
		if (bobhash)
			delete bobhash;
	}

    // Insert
	// Return 1 indicates that the insertion is successful
	bool Insert(uint32_t key, uint32_t len, uint32_t hashvalue, uint32_t flowsize = 0, uint32_t persistence = 0)
	{
		index = hashvalue % length;
        if (hBucket[index].flowkey == 0)
        {
            hBucket[index].flowkey = key;
            hBucket[index].flowsizeCounter = flowsize;
            hBucket[index].persistenceCounter = persistence;
            return true;
        }

        // Flow key matching
        else if(hBucket[index].flowkey == key)
        {
            hBucket[index].flowsizeCounter += flowsize;
            hBucket[index].persistenceCounter += persistence;
            return true;
        }
        //Consider hash collisions
        else if(hBucket[index].flowkey != key && hBucket[index].flowkey != 0)
        {
            for(int i = 1; i <= moveSize; ++i)
            {
                index = (index + i) % length;
                if (hBucket[index].flowkey == 0)
                {
                    hBucket[index].flowkey = key;
                    hBucket[index].flowsizeCounter = flowsize;
                    hBucket[index].persistenceCounter = persistence;
                    return true;
                }
                else if(hBucket[index].flowkey == key)
                {
                    hBucket[index].flowsizeCounter += flowsize;
                    hBucket[index].persistenceCounter += persistence;
                    return true;
                }
            }
            return false;
        }
        // No conditions are met after matching $movesize$ positions.
        else
            return false;
	}

    // Query
    uint32_t QueryFlowsize(uint32_t key, uint32_t len)
    {
        uint32_t nAddr = GetN(key);
        uint8_t hAddr = GetH(key);
        
        index = (bobhash->run(reinterpret_cast<char*>(&nAddr), len) ^ key + hAddr) % length;
        
        if (hBucket[index].flowkey == key)
            return hBucket[index].flowsizeCounter;
        else if(hBucket[index].flowkey != 0)
        {
            for(int i = 1; i <= moveSize; i++)
            {
                index = (index + i) % length;
                if (hBucket[index].flowkey == key)
                    return hBucket[index].flowsizeCounter;
            }
        }
        return 0;
    }
    uint32_t QueryFlowsize(uint32_t key, uint32_t len, uint32_t hashvalue)
    {
        uint32_t nAddr = GetN(key);
        uint8_t hAddr = GetH(key);
        index = hashvalue % length;
        if (hBucket[index].flowkey == key)
            return hBucket[index].flowsizeCounter;
        else if(hBucket[index].flowkey != 0)
        {
            for(int i = 1; i <= moveSize; i++)
            {
                index = (index + i) % length;
                if (hBucket[index].flowkey == key)
                    return hBucket[index].flowsizeCounter;
            }
        }
        return 0;
    }

    uint32_t QueryPersistence(uint32_t key, uint32_t len)
    {
        uint32_t nAddr = GetN(key); 
        uint8_t hAddr = GetH(key);
        index = (bobhash->run(reinterpret_cast<char*>(&nAddr), len) ^ key + hAddr) % length;
        if (hBucket[index].flowkey == key)
            return hBucket[index].persistenceCounter;
        else if(hBucket[index].flowkey != 0)
        {
            for(int i = 1; i <= moveSize; ++i)
            {
                index = (index + i) % length;
                if (hBucket[index].flowkey == key)
                    return hBucket[index].persistenceCounter;
            }
        }
        return 0;
    }
};

#endif