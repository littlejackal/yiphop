#include <vector>
#include <stddef.h>
#include "elapsedMillis.h"

bool elapsedMillisAudio::virtualTime = 0;
unsigned long elapsedMillisAudio::virtualMicros = 0;

bool elapsedMicrosAudio::virtualTime = 0;
unsigned long elapsedMicrosAudio::virtualMicros = 0;

Timer* elapsedMillis::timer = NULL;
std::vector<elapsedMillis*>& elapsedMillis::uninitializedObjects()
{
    static std::vector<elapsedMillis*> objects;
    return objects;
}
std::vector<unsigned long>& elapsedMillis::startValue()
{
    static std::vector<unsigned long> values;
    return values;
}

Timer* elapsedMicros::timer = NULL;
std::vector<elapsedMicros*>& elapsedMicros::uninitializedObjects()
{
    static std::vector<elapsedMicros*> objects;
    return objects;
}
std::vector<unsigned long>& elapsedMicros::startValue()
{
    static std::vector<unsigned long> values;
    return values;
}

Timer* elapsedMillisAudio::timer = NULL;
std::vector<elapsedMillisAudio*>& elapsedMillisAudio::uninitializedObjects()
{
    static std::vector<elapsedMillisAudio*> objects;
    return objects;
}
std::vector<unsigned long>& elapsedMillisAudio::startValue()
{
    static std::vector<unsigned long> values;
    return values;
}

Timer* elapsedMicrosAudio::timer = NULL;
std::vector<elapsedMicrosAudio*>& elapsedMicrosAudio::uninitializedObjects()
{
    static std::vector<elapsedMicrosAudio*> objects;
    return objects;
}
std::vector<unsigned long>& elapsedMicrosAudio::startValue()
{
    static std::vector<unsigned long> values;
    return values;
}
