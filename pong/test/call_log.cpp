#include "call_log.h"

Call callLog[CALL_LOG_SIZE];
int callCount = 0;

bool fakeStartHostResult = true;
bool fakeClientConnected = false;
bool fakeClientTimedOut = false;

// For testing determines if specified funciton by flag was called
// returns true or false accordingly
bool called(Call c)
{
    for (int i = 0; i < callCount; i++)
    {
        if (callLog[i] == c)
            return true;
    }
    return false;
}

// For testing, determines if current function were called in correct order
// using flags
// returns boolean accordingly
bool calledInOrder(const Call *seq, int n)
{
    if (callCount != n)
        return false;
    for (int i = 0; i < n; i++)
    {
        if (callLog[i] != seq[i])
            return false;
    }
    return true;
}
