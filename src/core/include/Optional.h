#ifndef OPTIONAL_H_
#define OPTIONAL_H_

// C++98 stand-in for std::optional, for small value types.
template<typename T>
class Optional
{
  public:
    Optional() : present(false), stored() {}
    Optional(const T& v) : present(true), stored(v) {}

    bool has_value() const { return present; }
    const T& value() const { return stored; }
    const T& operator*() const { return stored; }

    // True when a value is present, so "if (opt)" works.
    operator const void*() const { return present ? this : 0; }

  private:
    bool present;
    T stored;
};

#endif
