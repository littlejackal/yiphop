#ifndef HOST_KEY_MAP_H_
#define HOST_KEY_MAP_H_

#include <string>
#include <vector>

// Which key works which control. The defaults are the
// table in docs/DESKTOP-KEYS.md; a text file (.config.kbd in the data
// folder, or --keys FILE) can change them, one line per control:
//
//   button.master = alt+m
//   button.delete = backspace, delete
//   pad.25 = none
//
// A line gives that control exactly the keys listed ("none": no key).
// Controls not in the file keep their default keys, except keys the file
// gives to another control. When the file does not exist it is written
// with the whole default map, ready to edit.
class HostKeyMap
{
  public:
    // Modifiers of a binding: none, Alt (Option), Ctrl (Command on the Mac).
    enum Modifier
    {
        kPlain = 0,
        kAlt = 1,
        kCtrl = 2
    };
    // What a key does: a Tracker button (its interfaceDefs.h number), a pad
    // (kPad + pad number), the encoder, or quit. kNone: nothing.
    enum
    {
        kNone = -1,
        kPad = 100,
        kEncoderUp = 200,
        kEncoderDown = 201,
        kQuit = 300
    };

    HostKeyMap(); // the defaults

    // Reads path, or writes the defaults there when it does not exist.
    // Problems in the file are logged and skipped. False only if an
    // existing file cannot be read.
    bool load(const std::string& path);

    // The target of key (HostInputEvent::Key or ASCII) with modifiers.
    int lookup(int key, int modifiers) const;

    // The label of a target's first key, as the key panel prints it
    // ("Alt M", on the Mac "Option M"; "Space", "q"); "" when it has none.
    std::string label(int target) const;

    // "alt+m" -> key and modifiers; false if not a key name.
    static bool parseKey(const std::string& name, int& key, int& modifiers);

  private:
    struct Binding
    {
        int key;
        int modifiers;
        int target;
    };
    std::vector<Binding> bindings;

    void addDefaults();
    void bind(int key, int modifiers, int target);
    std::string text() const;
};

#endif
