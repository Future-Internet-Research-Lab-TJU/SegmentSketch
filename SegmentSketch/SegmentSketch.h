#ifndef SS_h
#define SS_h

#include <cstring>
#include <iostream>
#include <algorithm>
#include "BOBHash32.h"
#include "../function.h"
#include "LightPart.h"
#include "HeavyPart.h"
#include "SegmentPart.h"

class SegmentSketch
{
protected:
	LightPart *L;
	HeavyPart *H;
    SegmentPart *S;
	BOBHash32 *bobhash[HASH_NUM];
	uint32_t hashvalueS[HASH_NUM]; //存储哈希值
    uint32_t hashvalueLH[HASH_NUM];

public:
	SegmentSketch() {}
	SegmentSketch(uint64_t Memory) { Init(Memory); }
	~SegmentSketch() { Clear(); }

	void Init(uint64_t Memory) //KB * 1024 * 8 bit
	{
		L = new LightPart(L_MEM_RATIO * Memory);
        H = new HeavyPart(H_MEM_RATIO * Memory);
        S = new SegmentPart(S_MEM_RATIO * Memory);
		for (int i = 0; i < HASH_NUM; ++i)
			bobhash[i] = new BOBHash32(750 + i);
	}

	void Clear()
	{
		for (int i = 0; i < HASH_NUM; ++i)
		{
			if (bobhash[i])
				delete bobhash[i];
		}
        delete L;
        delete H;
        delete S;
	}

    //Insert
	bool Insert(uint32_t key, uint32_t len, uint64_t &counter)
	{
         // When each new time window arrives, set the persistence flag of the H aprt to on.
        if(counter % WINDOW_PACKETS_SIZE == 0)
            S->NewWindow();

        uint32_t nAddr = GetN(key);
        uint8_t hAddr = GetH(key);

        uint8_t SJudge;
        bool LJudge;
        bool HJudge;

        bool LInsert = false;
        bool pFlag, fFlag = false; 

        //Hash
        for(int i = 0; i < HASH_NUM; ++i)
        {
            hashvalueS[i] = bobhash[i]->run(reinterpret_cast<char*>(&nAddr), len);
            hashvalueLH[i] = hashvalueS[i] ^ key + hAddr;
        }

        SJudge = S->Insert(key, len, hashvalueS, LInsert, pFlag, fFlag);// Insert into S part first

        // If both flowsize and persistence are inserted normally.
        if(SJudge == 1)
        {
            ++counter;
            return true;
        }

        // If the minimum value at all three positions for flowsize insertion is 0, insert flowsize into CU and return the result.
        else if(SJudge == 2)
        {
            LJudge = L->Insert(key, len, hashvalueLH);
            LInsert = true;
            if(LJudge == false) // overflow in L part
                SJudge = S->InsertFlowsize(key, len, hashvalueS, fFlag);// re-insert S part

            // Persistence insertion is completed, and flowsize is inserted into B or CU.
            if((SJudge == 1 && pFlag == true) || (LJudge == true && pFlag == true))
            {
                ++counter;
                return true;
            }
        }
        // flow size or flow persistence in S part is overflow
        else if(SJudge == 0)
        {
            uint8_t flowsize = fFlag ? 0 : 1;
            uint8_t persistence = pFlag ? 0 : 1;
            HJudge = H->Insert(key, len, hashvalueLH[0], flowsize, persistence);
            if(HJudge == 1)
            {
                ++counter;
                return true;
            }
            else
                return false;
        }
        return false;
	}

    // Per-flow flow size estimation
	uint32_t QueryPerFlowsize(uint32_t key, uint32_t len)
	{
        uint8_t LQuery = L->Query(key, len);
        if(LQuery < 15)
            return LQuery;

        else if(LQuery == 15)
        {
            uint8_t SQuery = S->QueryFlowsize(key, len);
            if(SQuery < 255)
                return SQuery + 15;
            else if(SQuery == 255)
            {
                uint32_t HQuery = H->QueryFlowsize(key, len);
                return 15 + 255 + HQuery;
            }
        }
        return 0;
	}
    
    // Per-flow flow persistence estimation
    uint32_t QueryPerFlowPersistence(uint32_t key, uint32_t len)
    {
        uint8_t SQuery = S->QueryPersistence(key, len);
        if(SQuery < 255)
            return SQuery;
        else if(SQuery == 255)
        {
            uint32_t HQuery = H->QueryPersistence(key, len);
            return 255 + HQuery;
        }
        return 0;
    }

    // Segment average flow size estimation
    uint64_t QuerySegmentAverageFlowsize(uint32_t segmentkey, uint32_t len)
    {
        uint64_t flowsize = 0;
        uint32_t DIP;
        uint32_t hashvalue[HASH_NUM];
        for(int i = 0; i < HASH_NUM; ++i)
		{
			hashvalue[i] = bobhash[i]->run(reinterpret_cast<char*>(&segmentkey), len);
		}
        for(int i = 0; i < SEGMENT_LENGTH; ++i)
        {
            DIP = segmentkey + i;
            uint32_t SQueryFlowsize = S->QueryFlowsize(DIP, len, hashvalue);
            flowsize += SQueryFlowsize;
            uint32_t SQueryPersistence = S->QueryPersistence(DIP, len, hashvalue);
            if(SQueryFlowsize == 0 && SQueryPersistence == 0)
                continue;
            else if(SQueryFlowsize == 0 && SQueryPersistence > 0)
            {
                DIP = segmentkey + i;
                flowsize += L->Query(DIP, len, hashvalue);
            }
            else if(SQueryFlowsize > 0 && SQueryFlowsize < 255)
                flowsize += 15;
            else if(SQueryFlowsize == 255)
            {
                DIP = segmentkey + i;
                flowsize += (H->QueryFlowsize(DIP, len, hashvalue[0]));
            }
        }
        return flowsize / SEGMENT_LENGTH;
    }

    //Segment total flow size estimation
    uint64_t QuerySegmentTotalFlowsize(uint32_t segmentkey, uint32_t len)
    {
        uint64_t flowsize = 0;
        uint32_t DIP;
        uint32_t hashvalue[HASH_NUM];
        for(int i = 0; i < HASH_NUM; ++i)
		{
			hashvalue[i] = bobhash[i]->run(reinterpret_cast<char*>(&segmentkey), len);
		}
        for(int i = 0; i < SEGMENT_LENGTH; ++i)
        {
            DIP = segmentkey + i;
            uint32_t SQueryFlowsize = S->QueryFlowsize(DIP, len, hashvalue);
            flowsize += SQueryFlowsize;
            uint32_t SQueryPersistence = S->QueryPersistence(DIP, len, hashvalue);
            if(SQueryFlowsize == 0 && SQueryPersistence == 0)
                continue;
            else if(SQueryFlowsize == 0 && SQueryPersistence > 0)
            {
                DIP = segmentkey + i;
                flowsize += L->Query(DIP, len, hashvalue);
            }
            else if(SQueryFlowsize > 0 && SQueryFlowsize < 255)
                flowsize += 15;
            else if(SQueryFlowsize == 255)
            {
                DIP = segmentkey + i;
                flowsize += (H->QueryFlowsize(DIP, len, hashvalue[0]));
            }
        }
        return flowsize;
    }

    //Segment max flow size estimation
    uint64_t QuerySegmentMaxFlowsize(uint32_t segmentkey, uint32_t len)
    {
        uint64_t MAXFLOWSIZE = 0;
        uint32_t DIP;
        uint32_t hashvalue[HASH_NUM];
        for(int i = 0; i < HASH_NUM; ++i)
		{
			hashvalue[i] = bobhash[i]->run(reinterpret_cast<char*>(&segmentkey), len);
		}
        for(int i = 0; i < SEGMENT_LENGTH; ++i)
        {
            DIP = segmentkey + i;
            uint32_t SQueryFlowsize = S->QueryFlowsize(DIP, len, hashvalue);
            uint32_t SQueryPersistence = S->QueryPersistence(DIP, len, hashvalue);
            if(SQueryFlowsize == 0 && SQueryPersistence == 0)
            {
                uint8_t LQuery = L->Query(DIP, len, hashvalue);
                if(LQuery > MAXFLOWSIZE)
                    MAXFLOWSIZE = LQuery;
            }
            else if(SQueryFlowsize > 0 && SQueryFlowsize < 255)
            {
                if(SQueryFlowsize > MAXFLOWSIZE)
                    MAXFLOWSIZE = SQueryFlowsize;
            }
            else if(SQueryFlowsize == 255)
            {
                uint64_t HQuery = H->QueryFlowsize(DIP, len, hashvalue[0]) + 255 + 15;
                if(HQuery > MAXFLOWSIZE)
                    MAXFLOWSIZE = HQuery;
            }
        }
        return MAXFLOWSIZE;
    }

    //Segment min flow size estimation
    uint64_t QuerySegmentMinFlowsize(uint32_t segmentkey, uint32_t len)
    {
        uint64_t MINFLOWSIZE = UINT64_MAX;
        uint32_t DIP;
        uint32_t hashvalue[HASH_NUM];
        for(int i = 0; i < HASH_NUM; ++i)
		{
			hashvalue[i] = bobhash[i]->run(reinterpret_cast<char*>(&segmentkey), len);
		}
        for(int i = 0; i < SEGMENT_LENGTH; ++i)
        {
           DIP = segmentkey + i;
            uint32_t SQueryFlowsize = S->QueryFlowsize(DIP, len, hashvalue);
            uint32_t SQueryPersistence = S->QueryPersistence(DIP, len, hashvalue);
            if(SQueryFlowsize == 0 && SQueryPersistence == 0)
            {
                uint8_t LQuery = L->Query(DIP, len, hashvalue);
                if(LQuery < MINFLOWSIZE)
                    MINFLOWSIZE = LQuery;
            }
            else if(SQueryFlowsize > 0 && SQueryFlowsize < 255)
            {
                if(SQueryFlowsize < MINFLOWSIZE)
                    MINFLOWSIZE = SQueryFlowsize;
            }
            else if(SQueryFlowsize == 255)
            {
                uint64_t HQuery = H->QueryFlowsize(DIP, len, hashvalue[0]) + 255 + 15;
                if(HQuery < MINFLOWSIZE)
                    MINFLOWSIZE = HQuery;
            }
        }
        return MINFLOWSIZE;
    }
};

#endif
