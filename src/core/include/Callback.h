#ifndef CALLBACK_H_
#define CALLBACK_H_

#include <stddef.h>

// C++98 stand-in for std::function: a callback is either a plain function,
// or a function that also receives a context pointer (for state that a C++11
// lambda would have captured). Up to four arguments.
//
//   Callback<bool(const char*)> filter(isWavFile);       // plain function
//   Callback<void(int)> done(onDone, &state);            // onDone(void* ctx, int)
//   if (filter) filter("a.wav");

template<typename Signature>
class Callback;

template<typename R>
class Callback<R()>
{
  public:
    typedef R (*Plain)();
    typedef R (*WithContext)(void*);

    Callback() : plain(NULL), withContext(NULL), context(NULL) {}
    Callback(Plain f) : plain(f), withContext(NULL), context(NULL) {}
    Callback(WithContext f, void* ctx) : plain(NULL), withContext(f), context(ctx) {}

    // True when set, so "if (callback)" works.
    operator const void*() const { return (plain != NULL || withContext != NULL) ? this : NULL; }

    R operator()() const { return plain ? plain() : withContext(context); }

  private:
    Plain plain;
    WithContext withContext;
    void* context;
};

template<typename R, typename A1>
class Callback<R(A1)>
{
  public:
    typedef R (*Plain)(A1);
    typedef R (*WithContext)(void*, A1);

    Callback() : plain(NULL), withContext(NULL), context(NULL) {}
    Callback(Plain f) : plain(f), withContext(NULL), context(NULL) {}
    Callback(WithContext f, void* ctx) : plain(NULL), withContext(f), context(ctx) {}

    // True when set, so "if (callback)" works.
    operator const void*() const { return (plain != NULL || withContext != NULL) ? this : NULL; }

    R operator()(A1 a1) const { return plain ? plain(a1) : withContext(context, a1); }

  private:
    Plain plain;
    WithContext withContext;
    void* context;
};

template<typename R, typename A1, typename A2>
class Callback<R(A1, A2)>
{
  public:
    typedef R (*Plain)(A1, A2);
    typedef R (*WithContext)(void*, A1, A2);

    Callback() : plain(NULL), withContext(NULL), context(NULL) {}
    Callback(Plain f) : plain(f), withContext(NULL), context(NULL) {}
    Callback(WithContext f, void* ctx) : plain(NULL), withContext(f), context(ctx) {}

    // True when set, so "if (callback)" works.
    operator const void*() const { return (plain != NULL || withContext != NULL) ? this : NULL; }

    R operator()(A1 a1, A2 a2) const { return plain ? plain(a1, a2) : withContext(context, a1, a2); }

  private:
    Plain plain;
    WithContext withContext;
    void* context;
};

template<typename R, typename A1, typename A2, typename A3>
class Callback<R(A1, A2, A3)>
{
  public:
    typedef R (*Plain)(A1, A2, A3);
    typedef R (*WithContext)(void*, A1, A2, A3);

    Callback() : plain(NULL), withContext(NULL), context(NULL) {}
    Callback(Plain f) : plain(f), withContext(NULL), context(NULL) {}
    Callback(WithContext f, void* ctx) : plain(NULL), withContext(f), context(ctx) {}

    // True when set, so "if (callback)" works.
    operator const void*() const { return (plain != NULL || withContext != NULL) ? this : NULL; }

    R operator()(A1 a1, A2 a2, A3 a3) const { return plain ? plain(a1, a2, a3) : withContext(context, a1, a2, a3); }

  private:
    Plain plain;
    WithContext withContext;
    void* context;
};

template<typename R, typename A1, typename A2, typename A3, typename A4>
class Callback<R(A1, A2, A3, A4)>
{
  public:
    typedef R (*Plain)(A1, A2, A3, A4);
    typedef R (*WithContext)(void*, A1, A2, A3, A4);

    Callback() : plain(NULL), withContext(NULL), context(NULL) {}
    Callback(Plain f) : plain(f), withContext(NULL), context(NULL) {}
    Callback(WithContext f, void* ctx) : plain(NULL), withContext(f), context(ctx) {}

    // True when set, so "if (callback)" works.
    operator const void*() const { return (plain != NULL || withContext != NULL) ? this : NULL; }

    R operator()(A1 a1, A2 a2, A3 a3, A4 a4) const { return plain ? plain(a1, a2, a3, a4) : withContext(context, a1, a2, a3, a4); }

  private:
    Plain plain;
    WithContext withContext;
    void* context;
};

#endif
