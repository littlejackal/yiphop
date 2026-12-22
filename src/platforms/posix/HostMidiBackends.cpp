#include "HostMidiBackends.h"

void HostMidiLoopback::writeOutput(const uint8_t* bytes, size_t count)
{
    wire.insert(wire.end(), bytes, bytes + count);
}

void HostMidiLoopback::readInput(std::vector<uint8_t>& in)
{
    in.insert(in.end(), wire.begin(), wire.end());
    wire.clear();
}

HostMidiBackend* createMidiLoopback(const char* port)
{
    (void)port;
    HostMidiLoopback* backend = new HostMidiLoopback;
    if (!backend->start())
    {
        delete backend;
        return 0;
    }
    return backend;
}
