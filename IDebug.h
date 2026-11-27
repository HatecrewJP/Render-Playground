#include "Ix64.h"

#pragma once
#if DEBUG

struct IDebugContext{
	void(*DebugDisplayBuffer)(struct IScreenBuffer *Buffer);
	long long PerfCountFrequency;
	long long (*GetTime)(void);
};

/*
	long long TS1, TS2;
	float TimeElapsed;
	TS1 = DebugCTX->GetTime();
	TS2 = DebugCTX->GetTime();
	TimeElapsed = (float)((TS2 - TS1) * 1000) / (float)DebugCTX->PerfCountFrequency;
	printf("Setup: %f ms\n", TimeElapsed);
*/

#endif