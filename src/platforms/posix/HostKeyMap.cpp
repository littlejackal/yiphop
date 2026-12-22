#include "HostKeyMap.h"

#include "HostWindow.h"
#include "core/interfaceDefs.h"
#include "yiphopLog.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

namespace
{
typedef HostInputEvent E;

// The controls, by the names the file uses, in the order it lists them.
struct Control
{
    const char* name;
    int target;
};

const Control kButtons[] = {
    { "button.screen1", interfaceButton0 },
    { "button.screen2", interfaceButton1 },
    { "button.screen3", interfaceButton2 },
    { "button.screen4", interfaceButton3 },
    { "button.screen5", interfaceButton4 },
    { "button.screen6", interfaceButton5 },
    { "button.screen7", interfaceButton6 },
    { "button.screen8", interfaceButton7 },
    { "button.left", interfaceButtonLeft },
    { "button.right", interfaceButtonRight },
    { "button.up", interfaceButtonUp },
    { "button.down", interfaceButtonDown },
    { "button.shift", interfaceButtonShift },
    { "button.play", interfaceButtonPlay },
    { "button.rec", interfaceButtonRec },
    { "button.insert", interfaceButtonInsert },
    { "button.delete", interfaceButtonDelete },
    { "button.copy", interfaceButtonCopy },
    { "button.fx1", interfaceButtonFx1 },
    { "button.fx2", interfaceButtonFx2 },
    { "button.pattern", interfaceButtonPattern },
    { "button.song", interfaceButtonSong },
    { "button.note", interfaceButtonNote },
    { "button.instr", interfaceButtonInstr },
    { "button.params", interfaceButtonParams },
    { "button.performance", interfaceButtonPerformance },
    { "button.file", interfaceButtonFile },
    { "button.config", interfaceButtonConfig },
    { "button.master", interfaceButtonMaster },
    { "button.sampleload", interfaceButtonSampleLoad },
    { "button.sampleplay", interfaceButtonSamplePlay },
    { "button.sampleedit", interfaceButtonSampleEdit },
    { "button.samplerec", interfaceButtonSampleRec },
    { "button.game", interfaceButtonGame },
    { "encoder.up", HostKeyMap::kEncoderUp },
    { "encoder.down", HostKeyMap::kEncoderDown },
    { "quit", HostKeyMap::kQuit },
};
const int kButtonCount = (int)(sizeof(kButtons) / sizeof(kButtons[0]));
const int kPadCount = 48;

struct KeyName
{
    int key;
    const char* name;  // in the file
    const char* label; // on the key panel
};

const KeyName kKeyNames[] = {
    { E::kKeySpace, "space", "Space" },
    { E::kKeyReturn, "return", "Return" },
    { E::kKeyTab, "tab", "Tab" },
    { E::kKeyBackspace, "backspace", "Bksp" },
    { E::kKeyDelete, "delete", "Del" },
    { E::kKeyEscape, "escape", "Esc" },
    { E::kKeyLeft, "left", "" }, // the arrow buttons say which way already
    { E::kKeyRight, "right", "" },
    { E::kKeyUp, "up", "" },
    { E::kKeyDown, "down", "" },
    { E::kKeyShift, "shift", "Shift" },
    { E::kKeyHome, "home", "Home" },
    { E::kKeyEnd, "end", "End" },
    { E::kKeyPageUp, "pageup", "PgUp" },
    { E::kKeyPageDown, "pagedown", "PgDn" },
    { E::kKeyF1, "f1", "F1" },
    { E::kKeyF2, "f2", "F2" },
    { E::kKeyF3, "f3", "F3" },
    { E::kKeyF4, "f4", "F4" },
    { E::kKeyF5, "f5", "F5" },
    { E::kKeyF6, "f6", "F6" },
    { E::kKeyF7, "f7", "F7" },
    { E::kKeyF8, "f8", "F8" },
    { E::kKeyF9, "f9", "F9" },
    { E::kKeyF10, "f10", "F10" },
    { E::kKeyF11, "f11", "F11" },
    { E::kKeyF12, "f12", "F12" },
    { ',', "comma", "," }, // the file separates keys with commas
};
const int kKeyNameCount = (int)(sizeof(kKeyNames) / sizeof(kKeyNames[0]));

std::string controlName(int target)
{
    if (target >= HostKeyMap::kPad && target < HostKeyMap::kPad + kPadCount)
    {
        char buf[16];
        snprintf(buf, sizeof(buf), "pad.%d", target - HostKeyMap::kPad + 1);
        return buf;
    }
    for (int i = 0; i < kButtonCount; i++)
        if (kButtons[i].target == target)
            return kButtons[i].name;
    return "";
}

int controlTarget(const std::string& name)
{
    int n;
    char extra;
    if (sscanf(name.c_str(), "pad.%d%c", &n, &extra) == 1 && n >= 1 && n <= kPadCount)
        return HostKeyMap::kPad + n - 1;
    for (int i = 0; i < kButtonCount; i++)
        if (name == kButtons[i].name)
            return kButtons[i].target;
    return HostKeyMap::kNone;
}

std::string keyName(int key, int modifiers)
{
    std::string s;
    if (modifiers & HostKeyMap::kCtrl)
        s += "ctrl+";
    if (modifiers & HostKeyMap::kAlt)
        s += "alt+";
    for (int i = 0; i < kKeyNameCount; i++)
        if (kKeyNames[i].key == key)
            return s + kKeyNames[i].name;
    s += (char)key;
    return s;
}

std::string trim(const std::string& s)
{
    size_t a = s.find_first_not_of(" \t\r");
    if (a == std::string::npos)
        return "";
    size_t b = s.find_last_not_of(" \t\r");
    return s.substr(a, b - a + 1);
}

std::string lower(std::string s)
{
    for (size_t i = 0; i < s.size(); i++)
        s[i] = (char)tolower((unsigned char)s[i]);
    return s;
}
} // namespace

HostKeyMap::HostKeyMap()
{
    addDefaults();
}

void HostKeyMap::bind(int key, int modifiers, int target)
{
    Binding b = { key, modifiers, target };
    bindings.push_back(b);
}

// docs/DESKTOP-KEYS.md. The first key of a control is the one the key
// panel prints.
void HostKeyMap::addDefaults()
{
    static const char* const kPadRows[4] = { "1234567890-=", "qwertyuiop[]", "asdfghjkl;'\\", "zxcvbnm,./" };
    for (int row = 0; row < 4; row++)
        for (int col = 0; kPadRows[row][col] != 0; col++)
            bind((unsigned char)kPadRows[row][col], kPlain, kPad + row * 12 + col);
    // The last two pads, which the zxcv row has no keys for.
    bind(E::kKeyHome, kPlain, kPad + 46);
    bind(E::kKeyEnd, kPlain, kPad + 47);

    for (int i = 0; i < 8; i++)
        bind(E::kKeyF1 + i, kPlain, interfaceButton0 + i);
    bind(E::kKeyLeft, kPlain, interfaceButtonLeft);
    bind(E::kKeyRight, kPlain, interfaceButtonRight);
    bind(E::kKeyUp, kPlain, interfaceButtonUp);
    bind(E::kKeyDown, kPlain, interfaceButtonDown);
    bind(E::kKeyShift, kPlain, interfaceButtonShift);
    bind(E::kKeySpace, kPlain, interfaceButtonPlay);
    bind(E::kKeyReturn, kPlain, interfaceButtonRec);
    bind(E::kKeyTab, kPlain, interfaceButtonInsert);
    bind(E::kKeyBackspace, kPlain, interfaceButtonDelete);
    bind(E::kKeyDelete, kPlain, interfaceButtonDelete);
    bind('c', kCtrl, interfaceButtonCopy);
    bind('1', kAlt, interfaceButtonFx1);
    bind(E::kKeyF9, kPlain, interfaceButtonFx1);
    bind('2', kAlt, interfaceButtonFx2);
    bind(E::kKeyF10, kPlain, interfaceButtonFx2);

    // The mode buttons with Alt, by initial where possible.
    bind('p', kAlt, interfaceButtonPattern);
    bind('s', kAlt, interfaceButtonSong);
    bind('n', kAlt, interfaceButtonNote);
    bind('i', kAlt, interfaceButtonInstr);
    bind('a', kAlt, interfaceButtonParams);
    bind('o', kAlt, interfaceButtonPerformance);
    bind('f', kAlt, interfaceButtonFile);
    bind('c', kAlt, interfaceButtonConfig);
    bind('m', kAlt, interfaceButtonMaster);
    bind('l', kAlt, interfaceButtonSampleLoad);
    bind('y', kAlt, interfaceButtonSamplePlay);
    bind('e', kAlt, interfaceButtonSampleEdit);
    bind('r', kAlt, interfaceButtonSampleRec);
    bind('g', kAlt, interfaceButtonGame);

    bind(E::kKeyPageUp, kPlain, kEncoderUp);
    bind(E::kKeyUp, kAlt, kEncoderUp);
    bind(E::kKeyPageDown, kPlain, kEncoderDown);
    bind(E::kKeyDown, kAlt, kEncoderDown);
    bind('q', kCtrl, kQuit);
}

bool HostKeyMap::parseKey(const std::string& text, int& key, int& modifiers)
{
    std::string s = trim(text);
    modifiers = kPlain;
    for (;;)
    {
        std::string l = lower(s);
        if (l.compare(0, 4, "alt+") == 0 && s.size() > 4)
        {
            modifiers |= kAlt;
            s = s.substr(4);
        }
        else if (l.compare(0, 7, "option+") == 0 && s.size() > 7) // the Mac's name
        {
            modifiers |= kAlt;
            s = s.substr(7);
        }
        else if (l.compare(0, 5, "ctrl+") == 0 && s.size() > 5)
        {
            modifiers |= kCtrl;
            s = s.substr(5);
        }
        else
            break;
    }
    std::string l = lower(s);
    for (int i = 0; i < kKeyNameCount; i++)
        if (l == kKeyNames[i].name)
        {
            key = kKeyNames[i].key;
            return true;
        }
    // A character as typed (letters in lower case: keys come that way).
    if (s.size() == 1 && s[0] > ' ' && (unsigned char)s[0] < 127)
    {
        key = (unsigned char)tolower((unsigned char)s[0]);
        return true;
    }
    return false;
}

int HostKeyMap::lookup(int key, int modifiers) const
{
    for (size_t i = 0; i < bindings.size(); i++)
        if (bindings[i].key == key && bindings[i].modifiers == modifiers)
            return bindings[i].target;
    return kNone;
}

// What the key is called on this machine's keyboard.
#ifdef __APPLE__
static const char kAltLabel[] = "Option ";
#else
static const char kAltLabel[] = "Alt ";
#endif

std::string HostKeyMap::label(int target) const
{
    for (size_t i = 0; i < bindings.size(); i++)
    {
        const Binding& b = bindings[i];
        if (b.target != target)
            continue;
        std::string name;
        bool special = false;
        for (int k = 0; k < kKeyNameCount; k++)
            if (kKeyNames[k].key == b.key)
            {
                name = kKeyNames[k].label;
                special = true;
            }
        if (!special) // a character: upper case after a modifier ("Alt M")
            name = std::string(1, (char)(b.modifiers != kPlain ? toupper(b.key) : b.key));
        if (b.modifiers == kPlain)
            return name;
        if (name.empty()) // an arrow, which alone has no label: "Alt Up"
        {
            name = keyName(b.key, kPlain);
            name[0] = (char)toupper((unsigned char)name[0]);
        }
        std::string mods = (b.modifiers & kCtrl) ? "Ctrl " : "";
        if (b.modifiers & kAlt)
            mods += kAltLabel;
        return mods + name;
    }
    return "";
}

std::string HostKeyMap::text() const
{
    std::string out =
        "# yiphop keyboard map: which key works which control.\n"
        "#\n"
        "# One line per control: control = key, key, ...  (\"none\": no key).\n"
        "# Keys: a character as typed (a, 1, -, [, ;, ...; \"comma\" for ,),\n"
        "# space, return, tab, backspace, delete, escape, left, right, up, down,\n"
        "# shift, home, end, pageup, pagedown, f1 ... f12; with alt+ or ctrl+ in\n"
        "# front for Alt (Option on the Mac; option+ is the same) or Ctrl (also\n"
        "# Command on the Mac). The first key of a control is the one the key\n"
        "# panel prints.\n"
        "#\n"
        "# A control left out keeps its default keys, unless another line takes\n"
        "# them. Delete this file to get the defaults back.\n"
        "\n";
    std::vector<int> targets;
    for (int p = 0; p < kPadCount; p++)
        targets.push_back(kPad + p);
    for (int i = 0; i < kButtonCount; i++)
        targets.push_back(kButtons[i].target);
    for (size_t t = 0; t < targets.size(); t++)
    {
        std::string keys;
        for (size_t i = 0; i < bindings.size(); i++)
        {
            if (bindings[i].target != targets[t])
                continue;
            if (!keys.empty())
                keys += ", ";
            keys += keyName(bindings[i].key, bindings[i].modifiers);
        }
        out += controlName(targets[t]) + " = " + (keys.empty() ? "none" : keys) + "\n";
    }
    return out;
}

bool HostKeyMap::load(const std::string& path)
{
    FILE* f = fopen(path.c_str(), "rb");
    if (f == 0)
    {
        f = fopen(path.c_str(), "wb");
        if (f == 0)
        {
            yiphopLog("keys: cannot write %s; using the default keys", path.c_str());
            return true;
        }
        std::string t = text();
        fwrite(t.data(), 1, t.size(), f);
        fclose(f);
        yiphopLog("keys: wrote the default keyboard map to %s", path.c_str());
        return true;
    }
    std::string content;
    char buf[4096];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), f)) > 0)
        content.append(buf, n);
    fclose(f);

    // The file's bindings, and the controls it names.
    std::vector<Binding> fromFile;
    std::vector<int> named;
    int lineNo = 0, problems = 0;
    size_t pos = 0;
    while (pos < content.size())
    {
        size_t e = content.find('\n', pos);
        std::string line = trim(content.substr(pos, e == std::string::npos ? std::string::npos : e - pos));
        pos = e == std::string::npos ? content.size() : e + 1;
        lineNo++;
        if (line.empty() || line[0] == '#')
            continue;
        size_t eq = line.find('=');
        int target = eq == std::string::npos ? kNone : controlTarget(lower(trim(line.substr(0, eq))));
        if (target == kNone)
        {
            yiphopLog("keys: %s:%d: not a control: %s", path.c_str(), lineNo, line.c_str());
            problems++;
            continue;
        }
        named.push_back(target);
        std::string keys = line.substr(eq + 1);
        if (lower(trim(keys)) == "none")
            continue;
        size_t k = 0;
        while (k <= keys.size())
        {
            size_t c = keys.find(',', k);
            std::string one = trim(keys.substr(k, c == std::string::npos ? std::string::npos : c - k));
            k = c == std::string::npos ? keys.size() + 1 : c + 1;
            Binding b;
            if (!parseKey(one, b.key, b.modifiers))
            {
                yiphopLog("keys: %s:%d: not a key: \"%s\"", path.c_str(), lineNo, one.c_str());
                problems++;
                continue;
            }
            b.target = target;
            // A key named twice: the later line wins.
            for (size_t i = 0; i < fromFile.size(); i++)
                if (fromFile[i].key == b.key && fromFile[i].modifiers == b.modifiers)
                {
                    yiphopLog("keys: %s:%d: %s was already given to %s", path.c_str(), lineNo,
                              keyName(b.key, b.modifiers).c_str(), controlName(fromFile[i].target).c_str());
                    fromFile.erase(fromFile.begin() + i);
                    problems++;
                    break;
                }
            fromFile.push_back(b);
        }
    }

    // Defaults for the controls the file leaves out, without the keys it
    // gives to others; then the file's.
    std::vector<Binding> merged;
    for (size_t i = 0; i < bindings.size(); i++)
    {
        const Binding& d = bindings[i];
        bool keep = true;
        for (size_t t = 0; t < named.size() && keep; t++)
            keep = named[t] != d.target;
        for (size_t j = 0; j < fromFile.size() && keep; j++)
            keep = !(fromFile[j].key == d.key && fromFile[j].modifiers == d.modifiers);
        if (keep)
            merged.push_back(d);
    }
    merged.insert(merged.end(), fromFile.begin(), fromFile.end());
    bindings = merged;
    yiphopLog("keys: %s: %d controls set%s", path.c_str(), (int)named.size(),
              problems != 0 ? " (with problems, see above)" : "");
    return true;
}
