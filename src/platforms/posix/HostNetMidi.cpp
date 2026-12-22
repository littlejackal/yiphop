// Network MIDI 2.0 over UDP (HostNetMidi.h). Section numbers are those of
// the specification, M2-124-UM v1.0.1.
#include "HostNetMidi.h"
#include "HostClock.h"
#include "HostUmp.h"
#include "yiphopLog.h"

#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/types.h>
#include <unistd.h>
#ifdef __sgi
#include <bstring.h> // select(2) on IRIX
#else
#include <sys/select.h>
#endif

#include <deque>
#include <string>
#include <vector>

namespace
{
const uint32_t kSignature = 0x4D494449; // "MIDI" (5.2)
const uint16_t kDefaultPort = 5673;     // the specification's example port
const size_t kMaxPacket = 1400;         // bytes (5.1.1)
const size_t kMaxDataWords = 64;        // UMP words in one UMP Data Command (7.1)
const size_t kFecRepeats = 2;           // earlier commands repeated in a packet (7.2.2)
const size_t kHistory = 64;             // commands kept for Retransmit Requests
const size_t kMaxPeers = 8;             // sessions this Host accepts

const uint64_t kMs = 1000;
const uint64_t kRepeatUs = 1000 * kMs;      // Invitation repeats (6.2: 0.3 to 2 s)
const uint64_t kInviteGiveUpUs = 10000 * kMs; // then Bye, and again later
const uint64_t kInviteAgainUs = 5000 * kMs;
const uint64_t kByeRepeatUs = 500 * kMs;
const uint64_t kByeGiveUpUs = 2000 * kMs;
const uint64_t kPingEveryUs = 5000 * kMs;
const int kPingMisses = 3;                 // pings unanswered before Bye (6.13)
const uint64_t kIdleFirstUs = 50 * kMs;    // first Zero Length command (7.2.1: <= 300 ms)
const uint64_t kGapWaitUs = 10 * kMs;      // before a Retransmit Request (7.2.3)
const uint64_t kRetransmitAgainUs = 50 * kMs;
const uint64_t kGapGiveUpUs = 300 * kMs;   // then go on without the missing commands

enum Command
{
    kInvitation = 0x01,
    kInvitationWithAuth = 0x02,
    kInvitationWithUserAuth = 0x03,
    kAccepted = 0x10,
    kPending = 0x11,
    kAuthRequired = 0x12,
    kUserAuthRequired = 0x13,
    kPing = 0x20,
    kPingReply = 0x21,
    kRetransmitRequest = 0x80,
    kRetransmitError = 0x81,
    kSessionReset = 0x82,
    kSessionResetReply = 0x83,
    kNak = 0x8F,
    kBye = 0xF0,
    kByeReply = 0xF1,
    kUmpData = 0xFF
};

// NAK reasons (6.15) and Bye reasons (6.16).
enum
{
    kNakNotSupported = 0x01,
    kNakNotExpected = 0x02,
    kNakMalformed = 0x03
};
enum
{
    kByeUser = 0x01,
    kByeTimeout = 0x04,
    kByeNotEstablished = 0x05,
    kByeNoPending = 0x06,
    kByeTooMany = 0x40,
    kByeCanceled = 0x80
};

uint32_t header(uint8_t code, size_t payloadWords, uint16_t data)
{
    return ((uint32_t)code << 24) | ((uint32_t)payloadWords << 16) | data;
}

// A string as payload words, NUL-padded (5.3).
void putString(std::vector<uint32_t>& words, const std::string& s)
{
    for (size_t i = 0; i < s.size(); i += 4)
    {
        uint32_t w = 0;
        for (size_t j = 0; j < 4; j++)
            w = (w << 8) | (i + j < s.size() ? (uint8_t)s[i + j] : 0);
        words.push_back(w);
    }
}

std::string getString(const uint32_t* words, size_t count)
{
    std::string s;
    for (size_t i = 0; i < count; i++)
    {
        for (int shift = 24; shift >= 0; shift -= 8)
        {
            char c = (char)((words[i] >> shift) & 0xFF);
            if (c == 0)
                return s;
            s += c;
        }
    }
    return s;
}

std::string addressText(const sockaddr_in& a)
{
    char buf[64];
    const uint8_t* ip = (const uint8_t*)&a.sin_addr.s_addr;
    snprintf(buf, sizeof(buf), "%u.%u.%u.%u:%u", ip[0], ip[1], ip[2], ip[3],
             (unsigned)ntohs(a.sin_port));
    return buf;
}

bool sameAddress(const sockaddr_in& a, const sockaddr_in& b)
{
    return a.sin_addr.s_addr == b.sin_addr.s_addr && a.sin_port == b.sin_port;
}

// Sequence numbers wrap at 0xFFFF (5.6): how far b is after a.
int seqAfter(uint16_t a, uint16_t b)
{
    return (int16_t)(uint16_t)(b - a);
}

int openSocket(uint16_t port)
{
    int s = socket(AF_INET, SOCK_DGRAM, 0);
    if (s < 0)
        return -1;
    sockaddr_in a;
    memset(&a, 0, sizeof(a));
    a.sin_family = AF_INET;
    a.sin_addr.s_addr = htonl(INADDR_ANY);
    a.sin_port = htons(port);
    if (bind(s, (sockaddr*)&a, sizeof(a)) != 0)
    {
        close(s);
        return -1;
    }
    fcntl(s, F_SETFL, fcntl(s, F_GETFL) | O_NONBLOCK);
    return s;
}

bool resolve(const std::string& host, uint16_t port, sockaddr_in& a)
{
    memset(&a, 0, sizeof(a));
    a.sin_family = AF_INET;
    a.sin_port = htons(port);
    unsigned long ip = inet_addr(host.c_str());
    if (ip != (unsigned long)INADDR_NONE)
    {
        a.sin_addr.s_addr = (in_addr_t)ip;
        return true;
    }
    struct hostent* h = gethostbyname(host.c_str());
    if (h == 0 || h->h_addrtype != AF_INET || h->h_addr_list[0] == 0)
        return false;
    memcpy(&a.sin_addr, h->h_addr_list[0], sizeof(a.sin_addr));
    return true;
}

struct Peer
{
    enum State
    {
        kIdle,        // a Host to invite later
        kInviting,    // Invitation sent, no reply yet
        kEstablished, // in a session
        kByeSent      // waiting for Bye Reply
    };

    int sock;
    sockaddr_in addr;
    bool invited; // we are the Client: invite again when a session ends
    State state;
    std::string name;
    uint64_t nextUs;  // next Invitation or Bye repeat
    uint64_t sinceUs; // when inviting or Bye began

    uint16_t txSeq;
    std::deque<std::vector<uint32_t> > history; // sent UMP Data Commands
    int idleStep;                               // 0: no Zero Length commands due
    uint64_t idleNextUs;

    bool rxStarted;
    uint16_t rxNext;
    std::vector<std::pair<uint16_t, std::vector<uint32_t> > > early; // after a gap
    uint64_t gapSinceUs; // 0: no gap
    uint64_t retransmitNextUs;
    bool retransmitWorks;

    uint32_t pingId;
    bool pingOut;
    int pingMissed;
    uint64_t pingNextUs;

    Peer(int s, const sockaddr_in& a, bool asClient)
        : sock(s), addr(a), invited(asClient), state(kIdle), nextUs(0), sinceUs(0)
    {
        reset(0);
    }

    // A new session: sequence numbers from 0, buffers flushed (6.11).
    void reset(uint64_t now)
    {
        txSeq = 0;
        history.clear();
        idleStep = 0;
        idleNextUs = 0;
        rxStarted = false;
        rxNext = 0;
        early.clear();
        gapSinceUs = 0;
        retransmitNextUs = 0;
        retransmitWorks = true;
        pingId = 0;
        pingOut = false;
        pingMissed = 0;
        pingNextUs = now + kPingEveryUs;
    }
};

class NetMidi : public HostMidiThreadedBackend
{
  public:
    NetMidi();
    virtual ~NetMidi();
    bool open(const char* spec);

  protected:
    virtual void threadClose();
    virtual void inputFds(std::vector<int>& fds);
    virtual void writeOutput(const uint8_t* bytes, size_t count);
    virtual void readInput(std::vector<uint8_t>& in);
    virtual uint64_t tick(uint64_t nowUs);

  private:
    void receivePacket(int sock, const sockaddr_in& from, const uint32_t* words, size_t count,
                 uint64_t now, std::vector<uint8_t>& in);
    void command(int sock, const sockaddr_in& from, Peer* peer, uint32_t head,
                 const uint32_t* payload, size_t length, uint64_t now, std::vector<uint8_t>& in);
    void receiveData(Peer& p, uint16_t seq, const uint32_t* umps, size_t count,
                     std::vector<uint8_t>& in);
    void skipGap(Peer& p, std::vector<uint8_t>& in);
    void retransmit(Peer& p, uint16_t seq, uint16_t count);
    void sendData(Peer& p, const uint32_t* umps, size_t count, uint64_t now, bool idle);
    void invite(Peer& p, uint64_t now);
    void bye(Peer& p, uint8_t reason, uint64_t now);
    void ended(Peer& p, uint64_t now);
    void sendPacket(int sock, const sockaddr_in& to, const std::vector<uint32_t>& words);
    void sendCommand(int sock, const sockaddr_in& to, uint32_t head,
                     const std::vector<uint32_t>& payload = std::vector<uint32_t>());
    Peer* find(int sock, const sockaddr_in& a);
    std::vector<uint32_t> namePayload(uint8_t& nameWords) const;

    int hostSock;
    int clientSock;
    uint16_t hostPort;
    std::string endpointName;
    std::string productId;
    std::vector<Peer*> peers;
    std::vector<uint8_t> received; // from tick(), for readInput()
};

NetMidi::NetMidi() : hostSock(-1), clientSock(-1), hostPort(kDefaultPort)
{
    char host[256];
    if (gethostname(host, sizeof(host)) != 0)
        host[0] = 0;
    host[sizeof(host) - 1] = 0;
    char* dot = strchr(host, '.');
    if (dot != 0)
        *dot = 0;
    // UMP Endpoint Name: UTF-8, at most 98 bytes; Product Instance Id:
    // ASCII 32-126, at most 42 bytes (6.4).
    endpointName = host[0] != 0 ? std::string("yiphop on ") + host : std::string("yiphop");
    if (endpointName.size() > 98)
        endpointName.resize(98);
    productId = std::string("yiphop-") + (host[0] != 0 ? host : "host");
    for (size_t i = 0; i < productId.size(); i++)
    {
        if ((uint8_t)productId[i] < 32 || (uint8_t)productId[i] > 126)
            productId[i] = '-';
    }
    if (productId.size() > 42)
        productId.resize(42);
}

NetMidi::~NetMidi()
{
    close();
    for (size_t i = 0; i < peers.size(); i++)
        delete peers[i];
    if (hostSock >= 0)
        ::close(hostSock);
    if (clientSock >= 0)
        ::close(clientSock);
}

bool NetMidi::open(const char* spec)
{
    std::vector<std::pair<std::string, uint16_t> > hosts;
    std::string list = spec != 0 ? spec : "";
    size_t pos = 0;
    while (pos <= list.size() && !list.empty())
    {
        size_t comma = list.find(',', pos);
        std::string item = list.substr(pos, comma == std::string::npos ? std::string::npos
                                                                        : comma - pos);
        pos = comma == std::string::npos ? list.size() + 1 : comma + 1;
        if (item.empty())
            continue;
        size_t colon = item.rfind(':');
        std::string portText = colon == std::string::npos ? item : item.substr(colon + 1);
        char* end = 0;
        long port = strtol(portText.c_str(), &end, 10);
        if (portText.empty() || *end != 0 || port < 0 || port > 65535 ||
            (colon != std::string::npos && (colon == 0 || port == 0)))
        {
            yiphopLog("yiphop: network MIDI: \"%s\" is not a port or ADDRESS:PORT",
                      item.c_str());
            return false;
        }
        if (colon == std::string::npos)
            hostPort = (uint16_t)port;
        else
            hosts.push_back(std::make_pair(item.substr(0, colon), (uint16_t)port));
    }

    if (hostPort != 0)
    {
        hostSock = openSocket(hostPort);
        if (hostSock < 0)
        {
            yiphopLog("yiphop: network MIDI: cannot listen on UDP port %u (%s)",
                      (unsigned)hostPort, strerror(errno));
            return false;
        }
        yiphopLog("yiphop: network MIDI: \"%s\" listening on UDP port %u",
                  endpointName.c_str(), (unsigned)hostPort);
    }
    if (!hosts.empty())
    {
        // One port for all the Hosts we invite, apart from the Host's own
        // (3.3).
        clientSock = openSocket(0);
        if (clientSock < 0)
        {
            yiphopLog("yiphop: network MIDI: no UDP socket (%s)", strerror(errno));
            return false;
        }
    }
    for (size_t i = 0; i < hosts.size(); i++)
    {
        sockaddr_in a;
        if (!resolve(hosts[i].first, hosts[i].second, a))
        {
            yiphopLog("yiphop: network MIDI: cannot find \"%s\"", hosts[i].first.c_str());
            return false;
        }
        peers.push_back(new Peer(clientSock, a, true));
        yiphopLog("yiphop: network MIDI: inviting %s", addressText(a).c_str());
    }
    if (hostSock < 0 && clientSock < 0)
    {
        yiphopLog("yiphop: network MIDI: no port to listen on and no Host to invite");
        return false;
    }
    return start();
}

Peer* NetMidi::find(int sock, const sockaddr_in& a)
{
    for (size_t i = 0; i < peers.size(); i++)
    {
        if (peers[i]->sock == sock && sameAddress(peers[i]->addr, a))
            return peers[i];
    }
    return 0;
}

std::vector<uint32_t> NetMidi::namePayload(uint8_t& nameWords) const
{
    std::vector<uint32_t> payload;
    putString(payload, endpointName);
    nameWords = (uint8_t)payload.size();
    putString(payload, productId);
    return payload;
}

void NetMidi::sendPacket(int sock, const sockaddr_in& to, const std::vector<uint32_t>& words)
{
    uint8_t bytes[kMaxPacket + 512];
    size_t n = 0;
    uint32_t sig = htonl(kSignature);
    memcpy(bytes, &sig, 4);
    n = 4;
    for (size_t i = 0; i < words.size() && n + 4 <= sizeof(bytes); i++, n += 4)
    {
        uint32_t w = htonl(words[i]);
        memcpy(bytes + n, &w, 4);
    }
    // UDP: a full socket buffer drops the packet, as the network would.
    sendto(sock, (const char*)bytes, n, 0, (const sockaddr*)&to, sizeof(to));
}

void NetMidi::sendCommand(int sock, const sockaddr_in& to, uint32_t head,
                          const std::vector<uint32_t>& payload)
{
    std::vector<uint32_t> words;
    words.push_back(head | ((uint32_t)payload.size() << 16));
    words.insert(words.end(), payload.begin(), payload.end());
    sendPacket(sock, to, words);
}

void NetMidi::inputFds(std::vector<int>& fds)
{
    if (hostSock >= 0)
        fds.push_back(hostSock);
    if (clientSock >= 0)
        fds.push_back(clientSock);
}

void NetMidi::readInput(std::vector<uint8_t>& in)
{
    // What tick() let through after giving up on a gap.
    in.insert(in.end(), received.begin(), received.end());
    received.clear();
    uint64_t now = hostClockUs();
    int socks[2] = { hostSock, clientSock };
    uint8_t buf[2048];
    std::vector<uint32_t> words;
    for (int k = 0; k < 2; k++)
    {
        if (socks[k] < 0)
            continue;
        for (;;)
        {
            sockaddr_in from;
            socklen_t fromLen = sizeof(from);
            ssize_t n = recvfrom(socks[k], (char*)buf, sizeof(buf), 0, (sockaddr*)&from, &fromLen);
            if (n < 0)
                break; // EAGAIN: nothing more; anything else: try at the next wake
            if (n < 4 || (n % 4) != 0 || fromLen < (socklen_t)sizeof(from) ||
                from.sin_family != AF_INET)
                continue;
            words.resize((size_t)n / 4);
            for (size_t i = 0; i < words.size(); i++)
            {
                uint32_t w;
                memcpy(&w, buf + i * 4, 4);
                words[i] = ntohl(w);
            }
            if (words[0] != kSignature)
                continue; // not ours (5.2)
            receivePacket(socks[k], from, &words[1], words.size() - 1, now, in);
        }
    }
}

void NetMidi::receivePacket(int sock, const sockaddr_in& from, const uint32_t* words, size_t count,
                      uint64_t now, std::vector<uint8_t>& in)
{
    size_t i = 0;
    while (i < count)
    {
        uint32_t head = words[i];
        size_t length = (head >> 16) & 0xFF;
        if (i + 1 + length > count)
            break; // cut short: the rest is ignored
        Peer* peer = find(sock, from);
        if (peer != 0)
            peer->pingMissed = 0; // it is still there
        command(sock, from, peer, head, words + i + 1, length, now, in);
        i += 1 + length;
    }
}

void NetMidi::command(int sock, const sockaddr_in& from, Peer* peer, uint32_t head,
                      const uint32_t* payload, size_t length, uint64_t now,
                      std::vector<uint8_t>& in)
{
    uint8_t code = (uint8_t)(head >> 24);
    uint8_t data1 = (uint8_t)(head >> 8);
    uint16_t data = (uint16_t)head;
    bool established = peer != 0 && peer->state == Peer::kEstablished;
    switch (code)
    {
    case kPing: // in every state, from anyone (6.13, 8)
        if (length >= 1)
        {
            std::vector<uint32_t> id(1, payload[0]);
            sendCommand(sock, from, header(kPingReply, 0, 0), id);
        }
        return;
    case kPingReply:
        if (peer != 0 && length >= 1 && peer->pingOut && payload[0] == peer->pingId)
            peer->pingOut = false;
        return;
    case kBye: // answered even without a session (6.16)
        sendCommand(sock, from, header(kByeReply, 0, 0));
        if (peer != 0 && peer->state != Peer::kIdle)
        {
            std::string text = getString(payload, length);
            yiphopLog("yiphop: network MIDI: %s (%s) ended the session (reason %u%s%s)",
                      peer->name.c_str(), addressText(from).c_str(), (unsigned)data1,
                      text.empty() ? "" : ": ", text.c_str());
            ended(*peer, now);
        }
        return;
    case kByeReply:
        if (peer != 0 && peer->state == Peer::kByeSent)
            ended(*peer, now);
        return;
    case kNak:
        if (length >= 1)
        {
            uint8_t refused = (uint8_t)(payload[0] >> 24);
            if (peer != 0 && refused == kRetransmitRequest)
            {
                peer->retransmitWorks = false;
                skipGap(*peer, in);
            }
            yiphopLog("yiphop: network MIDI: %s refused command %02X (reason %u)",
                      addressText(from).c_str(), (unsigned)refused, (unsigned)data1);
        }
        return;
    case kInvitation:
    case kInvitationWithAuth:
    case kInvitationWithUserAuth:
    {
        if (sock != hostSock)
        {
            std::vector<uint32_t> nak(1, head);
            sendCommand(sock, from, header(kNak, 0, (uint16_t)(kNakNotExpected << 8)), nak);
            return;
        }
        if (peer == 0)
        {
            if (peers.size() >= kMaxPeers)
            {
                sendCommand(sock, from, header(kBye, 0, (uint16_t)(kByeTooMany << 8)));
                return;
            }
            peer = new Peer(sock, from, false);
            peers.push_back(peer);
        }
        if (peer->state != Peer::kEstablished)
        {
            size_t nameWords = data1;
            if (nameWords > length)
                nameWords = length;
            peer->name = getString(payload, nameWords);
            if (peer->name.empty())
                peer->name = "a client";
            peer->state = Peer::kEstablished;
            peer->reset(now);
            yiphopLog("yiphop: network MIDI: session with %s (%s)", peer->name.c_str(),
                      addressText(from).c_str());
        }
        uint8_t nameWords;
        std::vector<uint32_t> reply = namePayload(nameWords);
        sendCommand(sock, from, header(kAccepted, 0, (uint16_t)(nameWords << 8)), reply);
        return;
    }
    case kAccepted:
        if (peer != 0 && peer->state == Peer::kInviting)
        {
            size_t nameWords = data1;
            if (nameWords > length)
                nameWords = length;
            peer->name = getString(payload, nameWords);
            if (peer->name.empty())
                peer->name = "a host";
            peer->state = Peer::kEstablished;
            peer->reset(now);
            yiphopLog("yiphop: network MIDI: session with %s (%s)", peer->name.c_str(),
                      addressText(from).c_str());
        }
        else if (!established)
            sendCommand(sock, from, header(kBye, 0, (uint16_t)(kByeNoPending << 8)));
        return;
    case kPending: // keep inviting (6.6)
        return;
    case kAuthRequired:
    case kUserAuthRequired:
        if (peer != 0 && peer->state == Peer::kInviting)
        {
            yiphopLog("yiphop: network MIDI: %s asks for authentication, which yiphop "
                      "does not do",
                      addressText(from).c_str());
            bye(*peer, kByeCanceled, now);
        }
        return;
    case kUmpData:
    case kRetransmitRequest:
    case kRetransmitError:
    case kSessionReset:
    case kSessionResetReply:
        if (!established)
        {
            sendCommand(sock, from, header(kBye, 0, (uint16_t)(kByeNotEstablished << 8)));
            return;
        }
        if (code == kUmpData)
            receiveData(*peer, data, payload, length, in);
        else if (code == kRetransmitRequest)
            retransmit(*peer, data, length >= 1 ? (uint16_t)(payload[0] >> 16) : 0);
        else if (code == kRetransmitError)
            skipGap(*peer, in);
        else if (code == kSessionReset)
        {
            sendCommand(sock, from, header(kSessionResetReply, 0, 0));
            peer->reset(now);
        }
        // A Session Reset Reply: yiphop sends no Session Reset, so ignored.
        return;
    default:
    {
        std::vector<uint32_t> nak(1, head);
        sendCommand(sock, from, header(kNak, 0, (uint16_t)(kNakNotSupported << 8)), nak);
        return;
    }
    }
}

// UMP Data in sequence order (7.2): duplicates (FEC repeats among them)
// dropped, commands after a gap held until it is filled or given up.
void NetMidi::receiveData(Peer& p, uint16_t seq, const uint32_t* umps, size_t count,
                          std::vector<uint8_t>& in)
{
    if (!p.rxStarted)
    {
        p.rxStarted = true;
        p.rxNext = seq;
    }
    int ahead = seqAfter(p.rxNext, seq);
    if (ahead < 0)
        return; // already taken
    if (ahead > 0)
    {
        for (size_t i = 0; i < p.early.size(); i++)
        {
            if (p.early[i].first == seq)
                return;
        }
        if (p.early.size() >= kHistory)
        {
            skipGap(p, in);
            receiveData(p, seq, umps, count, in);
            return;
        }
        p.early.push_back(std::make_pair(seq, std::vector<uint32_t>(umps, umps + count)));
        if (p.gapSinceUs == 0)
        {
            p.gapSinceUs = hostClockUs();
            p.retransmitNextUs = p.gapSinceUs + kGapWaitUs;
        }
        return;
    }
    umpToMidi1(umps, count, in);
    p.rxNext++;
    // Take what was held, as far as it now runs on.
    bool more = true;
    while (more)
    {
        more = false;
        for (size_t i = 0; i < p.early.size(); i++)
        {
            if (p.early[i].first == p.rxNext)
            {
                std::vector<uint32_t>& w = p.early[i].second;
                if (!w.empty())
                    umpToMidi1(&w[0], w.size(), in);
                p.early.erase(p.early.begin() + i);
                p.rxNext++;
                more = true;
                break;
            }
        }
    }
    if (p.early.empty())
        p.gapSinceUs = 0;
}

// Go on without the missing commands: on from the first one held.
void NetMidi::skipGap(Peer& p, std::vector<uint8_t>& in)
{
    if (p.early.empty())
    {
        p.gapSinceUs = 0;
        return;
    }
    size_t first = 0;
    for (size_t i = 1; i < p.early.size(); i++)
    {
        if (seqAfter(p.early[first].first, p.early[i].first) < 0)
            first = i;
    }
    yiphopLog("yiphop: network MIDI: %d UMP Data Commands from %s lost",
              seqAfter(p.rxNext, p.early[first].first), p.name.c_str());
    std::pair<uint16_t, std::vector<uint32_t> > next = p.early[first];
    p.early.erase(p.early.begin() + first);
    p.rxNext = next.first;
    p.gapSinceUs = 0;
    receiveData(p, next.first, next.second.empty() ? 0 : &next.second[0], next.second.size(),
                in);
}

void NetMidi::retransmit(Peer& p, uint16_t seq, uint16_t count)
{
    size_t from = p.history.size();
    for (size_t i = 0; i < p.history.size(); i++)
    {
        if ((uint16_t)p.history[i][0] == seq)
        {
            from = i;
            break;
        }
    }
    if (from == p.history.size())
    {
        uint16_t first = p.history.empty() ? p.txSeq : (uint16_t)p.history.front()[0];
        std::vector<uint32_t> payload(1, (uint32_t)first << 16);
        sendCommand(p.sock, p.addr, header(kRetransmitError, 0, 0x01 << 8), payload);
        return;
    }
    size_t to = count == 0 ? p.history.size() : from + count;
    if (to > p.history.size())
        to = p.history.size();
    std::vector<uint32_t> words;
    for (size_t i = from; i < to; i++)
    {
        if (!words.empty() && (words.size() + p.history[i].size() + 1) * 4 > kMaxPacket)
        {
            sendPacket(p.sock, p.addr, words);
            words.clear();
        }
        words.insert(words.end(), p.history[i].begin(), p.history[i].end());
    }
    if (!words.empty())
        sendPacket(p.sock, p.addr, words);
}

void NetMidi::sendData(Peer& p, const uint32_t* umps, size_t count, uint64_t now, bool idle)
{
    std::vector<uint32_t> cmd;
    cmd.push_back(header(kUmpData, count, p.txSeq));
    cmd.insert(cmd.end(), umps, umps + count);
    p.txSeq++;
    std::vector<uint32_t> words;
    size_t repeats = p.history.size() < kFecRepeats ? p.history.size() : kFecRepeats;
    for (size_t i = p.history.size() - repeats; i < p.history.size(); i++)
        words.insert(words.end(), p.history[i].begin(), p.history[i].end());
    words.insert(words.end(), cmd.begin(), cmd.end());
    sendPacket(p.sock, p.addr, words);
    p.history.push_back(cmd);
    if (p.history.size() > kHistory)
        p.history.pop_front();
    if (!idle)
    {
        p.idleStep = 1;
        p.idleNextUs = now + kIdleFirstUs;
    }
}

void NetMidi::writeOutput(const uint8_t* bytes, size_t count)
{
    std::vector<uint32_t> umps;
    midi1ToUmp(bytes, count, umps);
    if (umps.empty())
        return;
    uint64_t now = hostClockUs();
    for (size_t k = 0; k < peers.size(); k++)
    {
        Peer& p = *peers[k];
        if (p.state != Peer::kEstablished)
            continue;
        // At most 64 words a command, without splitting a UMP (7.1).
        size_t i = 0;
        while (i < umps.size())
        {
            size_t n = 0;
            while (i + n < umps.size())
            {
                size_t size = (size_t)umpWords(umps[i + n]);
                if (n + size > kMaxDataWords)
                    break;
                n += size;
            }
            sendData(p, &umps[i], n, now, false);
            i += n;
        }
    }
}

void NetMidi::invite(Peer& p, uint64_t now)
{
    uint8_t nameWords;
    std::vector<uint32_t> payload = namePayload(nameWords);
    // Capabilities 0: no authentication (6.4).
    sendCommand(p.sock, p.addr, header(kInvitation, 0, (uint16_t)(nameWords << 8)), payload);
    p.nextUs = now + kRepeatUs;
}

void NetMidi::bye(Peer& p, uint8_t reason, uint64_t now)
{
    sendCommand(p.sock, p.addr, header(kBye, 0, (uint16_t)(reason << 8)));
    p.state = Peer::kByeSent;
    p.sinceUs = now;
    p.nextUs = now + kByeRepeatUs;
}

// The session is over: a Host we invited is invited again later; a Client
// that invited us is forgotten.
void NetMidi::ended(Peer& p, uint64_t now)
{
    p.reset(now);
    p.state = Peer::kIdle;
    p.nextUs = now + (p.invited ? kInviteAgainUs : 0);
    p.sinceUs = 0;
    if (!p.invited)
    {
        for (size_t i = 0; i < peers.size(); i++)
        {
            if (peers[i] == &p)
            {
                peers.erase(peers.begin() + i);
                break;
            }
        }
        delete &p;
    }
}

uint64_t NetMidi::tick(uint64_t now)
{
    uint64_t wait = 0;
    std::vector<uint8_t> scratch;
    for (size_t k = 0; k < peers.size();)
    {
        Peer* p = peers[k];
        size_t before = peers.size();
        switch (p->state)
        {
        case Peer::kIdle:
            if (p->invited && now >= p->nextUs)
            {
                p->state = Peer::kInviting;
                p->sinceUs = now;
                invite(*p, now);
            }
            break;
        case Peer::kInviting:
            if (now - p->sinceUs >= kInviteGiveUpUs)
            {
                // Bye (Invitation Canceled), then try again later (6.4).
                sendCommand(p->sock, p->addr, header(kBye, 0, (uint16_t)(kByeCanceled << 8)));
                p->state = Peer::kIdle;
                p->nextUs = now + kInviteAgainUs;
            }
            else if (now >= p->nextUs)
                invite(*p, now);
            break;
        case Peer::kByeSent:
            if (now - p->sinceUs >= kByeGiveUpUs)
                ended(*p, now);
            else if (now >= p->nextUs)
            {
                sendCommand(p->sock, p->addr, header(kBye, 0, 0));
                p->nextUs = now + kByeRepeatUs;
            }
            break;
        case Peer::kEstablished:
            if (now >= p->pingNextUs)
            {
                if (p->pingOut && ++p->pingMissed >= kPingMisses)
                {
                    yiphopLog("yiphop: network MIDI: %s (%s) stopped answering",
                              p->name.c_str(), addressText(p->addr).c_str());
                    bye(*p, kByeTimeout, now);
                    break;
                }
                p->pingId = (uint32_t)now ^ 0x5A5A0000u;
                p->pingOut = true;
                std::vector<uint32_t> id(1, p->pingId);
                sendCommand(p->sock, p->addr, header(kPing, 0, 0), id);
                p->pingNextUs = now + kPingEveryUs;
            }
            if (p->idleStep != 0 && now >= p->idleNextUs)
            {
                // Zero Length commands (7.2.1): three at the first interval,
                // carrying the FEC repeats, then further apart, then none.
                sendData(*p, 0, 0, now, true);
                p->idleStep++;
                uint64_t interval = p->idleStep <= 3 ? kIdleFirstUs
                                                     : kIdleFirstUs << (p->idleStep - 2);
                if (interval > 5000 * kMs)
                    p->idleStep = 0;
                else
                    p->idleNextUs = now + interval;
            }
            if (p->gapSinceUs != 0 && now >= p->retransmitNextUs)
            {
                if (!p->retransmitWorks || now - p->gapSinceUs >= kGapGiveUpUs)
                {
                    // tick() cannot hand bytes on: readInput() does, at
                    // once (the wait below is 1 us).
                    skipGap(*p, received);
                }
                else
                {
                    uint16_t firstHeld = p->early[0].first;
                    for (size_t i = 1; i < p->early.size(); i++)
                    {
                        if (seqAfter(firstHeld, p->early[i].first) < 0)
                            firstHeld = p->early[i].first;
                    }
                    std::vector<uint32_t> payload(
                      1, (uint32_t)(uint16_t)seqAfter(p->rxNext, firstHeld) << 16);
                    sendCommand(p->sock, p->addr, header(kRetransmitRequest, 0, p->rxNext),
                                payload);
                    p->retransmitNextUs = now + kRetransmitAgainUs;
                }
            }
            break;
        }
        if (peers.size() < before)
            continue; // p was deleted
        uint64_t next = 0;
        if (p->state == Peer::kEstablished)
        {
            next = p->pingNextUs;
            if (p->idleStep != 0 && p->idleNextUs < next)
                next = p->idleNextUs;
            if (p->gapSinceUs != 0 && p->retransmitNextUs < next)
                next = p->retransmitNextUs;
        }
        else if (p->state != Peer::kIdle || p->invited)
            next = p->nextUs;
        if (next != 0)
        {
            uint64_t w = next > now ? next - now : 1;
            if (wait == 0 || w < wait)
                wait = w;
        }
        k++;
    }
    return received.empty() ? wait : 1;
}

void NetMidi::threadClose()
{
    // Bye to every session, and a short wait for the replies (6.16).
    uint64_t now = hostClockUs();
    bool waiting = false;
    for (size_t k = 0; k < peers.size(); k++)
    {
        if (peers[k]->state == Peer::kEstablished || peers[k]->state == Peer::kInviting)
        {
            bye(*peers[k], peers[k]->state == Peer::kInviting ? kByeCanceled : kByeUser, now);
            waiting = true;
        }
    }
    uint64_t until = now + 300 * kMs;
    std::vector<uint8_t> ignored;
    while (waiting && hostClockUs() < until)
    {
        fd_set readSet;
        FD_ZERO(&readSet);
        int maxFd = -1;
        int socks[2] = { hostSock, clientSock };
        for (int i = 0; i < 2; i++)
        {
            if (socks[i] >= 0)
            {
                FD_SET(socks[i], &readSet);
                if (socks[i] > maxFd)
                    maxFd = socks[i];
            }
        }
        struct timeval tv;
        tv.tv_sec = 0;
        tv.tv_usec = 50000;
        select(maxFd + 1, &readSet, 0, 0, &tv);
        readInput(ignored);
        waiting = false;
        for (size_t k = 0; k < peers.size(); k++)
        {
            if (peers[k]->state == Peer::kByeSent)
                waiting = true;
        }
    }
}
} // namespace

HostMidiBackend* createNetMidi(const char* port)
{
    NetMidi* backend = new NetMidi;
    if (!backend->open(port))
    {
        delete backend;
        return 0;
    }
    return backend;
}
