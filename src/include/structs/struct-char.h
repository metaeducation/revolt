//
//  file: %struct-char.h
//  summary: "Utf8 structure definitions preceding %tmp-internals.h"
//  project: "Revolt Interpreter and Run-time"
//  homepage: https://github.com/metaeducation/ren-c/
//
//=////////////////////////////////////////////////////////////////////////=//
//
// Copyright 2012-2025 Revolt Open Source Contributors
//
// See README.md and CREDITS.md for more information
//
// Licensed under the Lesser GPL, Version 3.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
// https://www.gnu.org/licenses/lgpl-3.0.html
//
//=////////////////////////////////////////////////////////////////////////=//
//
// Revolt exchanges UTF-8 data with the outside world via "char*".  But within
// the core, Byte* is used for not-yet-validated bytes that are to be
// scanned as UTF-8, since it's less error-prone to do math on unsigned bytes.
//
// But there's a different datatype for accessing an already-validated string!
// The Utf8(*) type is used...signaling no error checking should need to be
// done while walking through the UTF-8 sequence.  It also protects against
// naive `char` accesses and single-byte incrementation of UTF-8 data.
//
// So for instance: instead of simply saying:
//
//     Codepoint* ptr = Strand_Head(string_flex);
//     Codepoint c = *ptr++;  // !!! invalid, treating UTF-8 like it's ASCII!
//
// ...one must instead write:
//
//     Utf8(*) ptr = Strand_Head(string_flex);
//     Codepoint c;
//     ptr = Utf8_Next(&c, ptr);  // ++ptr or ptr[n] will error in C++ build
//
// The code that runs behind the scenes is typical UTF-8 forward and backward
// scanning code, minus any need for error handling.
//

#if (! DEBUG_UTF8_EVERYWHERE)
  //
  // Plain build uses trivial expansion of Utf8(*) and Utf8(const*)
  //
  //          Utf8(*) cp; => Byte*  cp;
  //     Utf8(const*) cp; => Byte const* cp;  // same as `const Byte*`

    #define Utf8(star_or_const_star) \
        Byte star_or_const_star

    #define Utf8_As_Bytes(utf8)  known(Byte*, (utf8))
    #define Utf8_As_Chars(utf8)  cast(char*, known(Byte*, (utf8)))
    #define Bytes_As_Utf8(bytes)  known(Byte*, (bytes))
#else
  // Debug mode uses templates to expand Utf8(*) and Utf8(const*) into pointer
  // classes.  This technique allows the simple C compilation too:
  //
  //   http://blog.hostilefork.com/kinda-smart-pointers-in-c/
  //
  // NOTE: If the core is built in this mode, it changes the interface of the
  // core, such that extensions using the internal API that are built without
  // it will be binary-incompatible.
  //
  // NOTE: THE NON-INLINED OVERHEAD IS RATHER HIGH IN UNOPTIMIZED BUILDS!
  // Checked builds don't inline these classes and functions.  So traversing
  // strings involves a lot of constructing objects and calling methods that
  // call methods.  Hence these classes are used only in non-debug (and
  // hopefully) optimized builds, where the inlining makes it equivalent to
  // the C version.  That allows for the compile-time type checking but no
  // added runtime overhead.

    template<typename T> struct ValidatedUtf8;
    #define Utf8(star_or_const_star) \
        ValidatedUtf8<Utf8Byte star_or_const_star>

  // 0. The underlying pointer for a const* ValidatedUtf8 may be mutable if
  //    it was constructed mutable.
  //
  // 1. These constructors are explicit because we want conversions from char*
  //    and Byte* to require an explicit cast, to convey that "yes, I'm sure
  //    these bytes are valid UTF-8".
  //
  // 2. GCC is more willing to perform conversions to void* if you have
  //    something that converts to char* or Byte*.  This leads to ambiguities,
  //    so in order to compile with GCC we can't convert void* implicitly.
  //
  // 3. We want to implicitly convert from Utf8(*) to Byte* or char* where
  //    possible, because there's no harm in passing already validated UTF-8
  //    to functions that are expecting char* or Byte*.  GCC's willingness
  //    to do conversions it shouldn't leads to the ambiguity problems in [2],
  //    so we have to narrow it down to prefer either Byte* or char* as the
  //    implicit conversion target, but not both.  (We choose Byte*.)
  //
  // 4. In C++11 mode, GCC gives "reinterpret cast is not a constexpr" when
  //    you use raw_cast()...which expands to a C-style parentheses cast, but
  //    that's the error it gives.
  //
  // 5. Wrapping the pointer in a class means incrementing or decrementing
  //    that pointer is disabled by default.  That's a good thing--since we
  //    want clients to go through helper routines that do decoding.  But we
  //    still want to do pointer comparison without needing to cast, and C++
  //    sadly makes us write this all out.  Each operator is a const member
  //    taking a Utf8(const*) by value (one pointer, and a Utf8(*) converts to
  //    it as its base class), a const Byte*, or a Byte*.  The Byte* versions
  //    are needed: comparing a Utf8(*) to a Byte* with only the const Byte*
  //    version is ambiguous with the built-in Byte* comparison reached by the
  //    implicit conversion [3], since each needs a conversion the other
  //    doesn't.  Then nullptr would be ambiguous between the two pointer
  //    versions, so it gets its own.
  //
  // 6. Utf8_As_Bytes() and Utf8_As_Chars() call these methods, so they only
  //    accept a Utf8(*) or Utf8(const*) (a plain Byte* has no members).  The
  //    result keeps the constness of what was passed in.  (Calling cast
  //    operators can't do that: the call explicitly names the constness).

    template<>
    struct ValidatedUtf8<const Byte*> {
        NEEDFUL_DECLARE_WRAPPED_FIELD (const Utf8Byte*, p);  // mutable? [0]

        ValidatedUtf8 () = default;
        ValidatedUtf8 (std::nullptr_t) : p (nullptr) {}

        explicit ValidatedUtf8 (const Utf8Byte* p)  // [1]
            : p (p) {}
        explicit ValidatedUtf8 (const char *cstr)  // [1]
            : p (raw_cast(Utf8Byte*, cstr)) {}

        operator const void*() const = delete;  // don't add, GCC ambiguity [2]

        constexpr operator const Utf8Byte*() const { return p; }  // [3]

        /*constexpr [4]*/ operator const char*() const  // [3]
          { return raw_cast(char*, p); }

        explicit operator bool() const
          { return p != nullptr; }  // if() uses

        const Utf8Byte* As_Bytes() const  // [6]
          { return p; }

        const char* As_Chars() const  // [6]
          { return raw_cast(const char*, p); }

        Size operator-(Utf8(const*) rhs) const  // [5]
          { return p - rhs.p; }
        Size operator-(const Byte* rhs) const
          { return p - rhs; }
        Size operator-(Byte* rhs) const
          { return p - rhs; }

        bool operator==(Utf8(const*) rhs) const { return p == rhs.p; }  // [5]
        bool operator!=(Utf8(const*) rhs) const { return p != rhs.p; }
        bool operator<(Utf8(const*) rhs) const { return p < rhs.p; }
        bool operator>(Utf8(const*) rhs) const { return p > rhs.p; }
        bool operator<=(Utf8(const*) rhs) const { return p <= rhs.p; }
        bool operator>=(Utf8(const*) rhs) const { return p >= rhs.p; }

        bool operator==(const Byte* rhs) const { return p == rhs; }
        bool operator!=(const Byte* rhs) const { return p != rhs; }
        bool operator<(const Byte* rhs) const { return p < rhs; }
        bool operator>(const Byte* rhs) const { return p > rhs; }
        bool operator<=(const Byte* rhs) const { return p <= rhs; }
        bool operator>=(const Byte* rhs) const { return p >= rhs; }

        bool operator==(Byte* rhs) const { return p == rhs; }
        bool operator!=(Byte* rhs) const { return p != rhs; }
        bool operator<(Byte* rhs) const { return p < rhs; }
        bool operator>(Byte* rhs) const { return p > rhs; }
        bool operator<=(Byte* rhs) const { return p <= rhs; }
        bool operator>=(Byte* rhs) const { return p >= rhs; }

        bool operator==(std::nullptr_t) const { return p == nullptr; }
        bool operator!=(std::nullptr_t) const { return p != nullptr; }
    };

    template<>
    struct ValidatedUtf8<Utf8Byte*> : public ValidatedUtf8<const Utf8Byte*> {
        NEEDFUL_OVERRIDE_WRAPPED_FIELD_TYPE (Utf8Byte*);

        ValidatedUtf8 () = default;
        ValidatedUtf8 (std::nullptr_t)
            : ValidatedUtf8<const Utf8Byte*>(nullptr) {}

        explicit ValidatedUtf8 (Utf8Byte* bp)  // [1]
            : ValidatedUtf8<const Utf8Byte*> (bp) {}
        explicit ValidatedUtf8 (char *cstr)  // [1]
            : ValidatedUtf8<const Utf8Byte*> (cast(Utf8Byte*, cstr)) {}

        operator const void*() const = delete;  // don't add, GCC ambiguity [2]

        explicit constexpr operator const Utf8Byte*() const  // [3]
          { return const_cast<Utf8Byte*>(p); }
        constexpr operator Utf8Byte*() const  // [3]
          { return const_cast<Utf8Byte*>(p); }

        explicit /*constexpr [4]*/ operator const char*() const  // [3]
          { return raw_cast(char*, p); }
        /*constexpr [4]*/ operator char*() const  // [3]
          { return raw_cast(char*, const_cast<Utf8Byte*>(p)); }

        Utf8Byte* As_Bytes() const  // hides base version [6]
          { return const_cast<Utf8Byte*>(p); }

        char* As_Chars() const  // hides base version [6]
          { return raw_cast(char*, const_cast<Utf8Byte*>(p)); }
    };

    #define Utf8_As_Bytes(utf8)  (utf8).As_Bytes()  // [6]
    #define Utf8_As_Chars(utf8)  (utf8).As_Chars()  // [6]
    #define Bytes_As_Utf8(bytes)  cast(Utf8(*), known(Byte*, bytes))
#endif
