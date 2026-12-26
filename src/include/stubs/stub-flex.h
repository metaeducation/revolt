//
//  file: %stub-flex.h
//  summary: "Flex definitions AFTER %tmp-internals.h"
//  project: "Rebol 3 Interpreter and Run-time (Revolt branch)"
//  homepage: https://github.com/metaeducation/ren-c/
//
//=////////////////////////////////////////////////////////////////////////=//
//
// Copyright 2012-2024 Revolt Open Source Contributors
// Copyright 2012 REBOL Technologies
// REBOL is a trademark of REBOL Technologies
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
// This file contains the basic API for dealing with a Flex.  It's similar
// to a resizable vector or array in other languages...though its
// implementation is currently more like a "deque" (double-ended-queue):
//
//   https://en.wikipedia.org/wiki/Double-ended_queue
//
// In any case, it is an abstraction which represents a contiguous region of
// memory containing equally-sized elements...but with several additional
// features that are specific to the needs of Rebol.  These features allow
// storing of a byte representing the "Flavor" of a Flex, as well as several
// hidden pointers (Misc, Link) and many Flags (Leader, Info).
//
// (see %struct-flex.h for a more detailed explanation of the implementation.)
//
//=//// NOTES //////////////////////////////////////////////////////////////=//
//
// * One particularly powerful feature that distinguishes Revolt's Flex
//   implementation from the R3-Alpha "REBSER" counterpart is that if you
//   build the code as C++, the `const` qualifier is used to systemically
//   enforce explicit requests to gain mutable access to data.
//


//=//// FLEX ACCESSIBILITY ////////////////////////////////////////////////=//
//
// An inaccessible Flex is one which may still have extant references, but
// the data is no longer available.  Some internal mechanics can create this
// situation, such as EVAL of a FRAME! which steals the memory of the frame
// to execute it...leaving the old stub as inaccessible.  There is also a
// FREE operation that users can use to manually throw away data.
//
// It would be costly if all Flex access operations had to check the
// accessibility bit.  Instead, the general pattern is that code that extracts
// Flex from a cell, e.g. Cell_Array(), performs a check to make sure that
// the Flex is accessible at the time of extraction.  Subsequent access of
// the extracted Flex is then unchecked.
//
// When the GC runs, it canonizes all inaccessible Flexes to a single canon
// inaccessible stub.  This compacts memory of references that have expired.
//
// 1. Setting the header to just BASE and UNREADABLE (plus the taste byte)
//    gives a first byte of 11000000, which is BASE_BYTE_DIMINISHING (0xC0).
//    That's illegal as UTF-8, and distinct from BASE_BYTE_FREE (0xF6).  The
//    canon inaccessible Stub also has the MARKED bit, making it 0xC1, which
//    is BASE_BYTE_DIMINISHED.  See %struct-base.h.
//

INLINE bool Not_Stub_Readable(const Stub* s) {
    if (Is_Base_Readable(s))
        return false;
    BaseByte b = BASE_BYTE(s);
    assert(b == BASE_BYTE_DIMINISHING or b == BASE_BYTE_DIMINISHED);
    UNUSED(b);
    return true;
}

#if CPLUSPLUS_11  // cast(Flex*, stub) of diminished Stub would assert
    bool Not_Stub_Readable(const Flex*) = delete;
#endif

#define Is_Stub_Readable(s) \
    (not Not_Stub_Readable(s))

#define STUB_MASK_DIMINISHING \
    (BASE_FLAG_BASE | BASE_FLAG_UNREADABLE | STUB_MASK_TASTE)

INLINE Stub* Set_Stub_Unreadable(Stub* s) {
    assert(Is_Base_Readable(s));
    s->header.bits = STUB_MASK_DIMINISHING;
    assert(BASE_BYTE(s) == BASE_BYTE_DIMINISHING);  // [1]

    Corrupt_If_Needful(s->link.corrupt);
    Corrupt_If_Needful(s->misc.corrupt);
    Corrupt_If_Needful(s->content);
    Corrupt_If_Needful(s->info.corrupt);

    return s;
}


//=//// FLEX "FLAG" BITS //////////////////////////////////////////////////=//
//
// See definitions of FLEX_FLAG_XXX.
//
// Using token pasting macros achieves some brevity, but also helps to avoid
// mixups with FLEX_INFO_XXX!
//

#define Get_Flex_Flag(f,name) \
    ((known(Flex*, (f))->header.bits & FLEX_FLAG_##name) != 0)

#define Not_Flex_Flag(f,name) \
    ((known(Flex*, (f))->header.bits & FLEX_FLAG_##name) == 0)

#define Set_Flex_Flag(f,name) \
    (known(Flex*, (f))->header.bits |= FLEX_FLAG_##name)

#define Clear_Flex_Flag(f,name) \
    (known(Flex*, (f))->header.bits &= (~ FLEX_FLAG_##name))


//=//// FLEX "INFO" BITS (or INODE) ///////////////////////////////////////=//
//
// See definitions of FLEX_INFO_XXX.
//
// Using token pasting macros helps avoid mixups with FLEX_FLAG_XXX!
//
// Not all Flex Stubs have info bits, as some use Stub.node to store a GC
// markable Base.
//
// 1. See mutability notes on Set_Flex_Flag()/Get_Flex_Flag().  The same
//    applies to the info flags.
//
// 2. We check that the info is being used for bits, not an "INODE".
//    Assume Flavor has INFO_NEEDS_MARK right.
//
#if NO_CPLUSPLUS_11
    #define FLEX_INFO(f) \
        m_cast(Flex*, known(Flex*, (f)))->info.flags  // [1]
#else
    INLINE uintptr_t &FLEX_INFO(const Flex* f) {
        assert(Not_Stub_Flag(f, INFO_NEEDS_MARK));  // [2]
        return m_cast(Flex*, f)->info.flags;  // [1]
    }
#endif

#define Get_Flex_Info(f,name) \
    ((FLEX_INFO(f) & FLEX_INFO_##name) != 0)

#define Not_Flex_Info(f,name) \
    ((FLEX_INFO(f) & FLEX_INFO_##name) == 0)

#define Set_Flex_Info(f,name) \
    FLEX_INFO(f) |= FLEX_INFO_##name

#define Clear_Flex_Info(f,name) \
    FLEX_INFO(f) &= ~FLEX_INFO_##name


//=//// USED_BYTE (same location as MIRROR_BYTE) //////////////////////////=//
//
// This byte is used by non-dynamic Flex to store the small lengths.  Arrays
// do not use it (they indicate the length 0 or 1 by whether the cell is
// poison when non-dynamic).
//
// See MIRROR_BYTE() for the application of this to source arrays.
//

#define USED_BYTE(f) \
    SECOND_BYTE(&FLEX_INFO(f))


//=//// FLEX CAPACITY AND TOTAL SIZE //////////////////////////////////////=//
//
// See documentation of `bias` and `rest` in %struct-stub.h
//
// In R3-Alpha, the bias was not a full REBLEN but was limited in range to
// 16 bits or so.  This means 16 info bits are likely available if needed
// for a dynamic Flex...though it would complicate the logic for biasing
// to have to notice when you TAKE 65535 units from the head of a larger
// Flex and need to allocate a new pointer (though this needs to be
// done anyway, otherwise memory is wasted).
//
// (Only the top 16 bits of the bonus slot are used for the bias.  The low
// 16 bits are deliberately left free, in case some other use comes along.)
//
// Add_Flex_Bias() and Subtract_Flex_Bias() move the head of the content
// along with the bias: adding moves the data pointer forward over units that
// become unused capacity at the head, and subtracting gives them back.  No
// data moves, and the length isn't changed (callers adjust that).
//

INLINE bool Is_Flex_Biased(const Flex* f) {
    assert(Get_Stub_Flag(f, DYNAMIC));
    return not Is_Stub_Varlist(f);
}

INLINE Length Flex_Bias(const Flex* f) {
    if (not Is_Flex_Biased(f))
        return 0;
    return (BONUS_FLEX_BIAS(f) >> 16) & 0xffff;
}

#define MAX_FLEX_BIAS 0x1000

INLINE void Set_Flex_Bias(Flex* f, REBLEN bias) {
    assert(Is_Flex_Biased(f));
    BONUS_FLEX_BIAS(f) = (BONUS_FLEX_BIAS(f) & 0xffff) | (bias << 16);
}

INLINE void Add_Flex_Bias(Flex* f, Length units) {
    assert(Flex_Bias(f) + units <= 0xffff);
    Set_Flex_Bias(f, Flex_Bias(f) + units);
    f->content.dynamic.data += Flex_Wide(f) * units;
    f->content.dynamic.rest -= units;
}

INLINE void Subtract_Flex_Bias(Flex* f, Length units) {
    assert(Flex_Bias(f) >= units);
    Set_Flex_Bias(f, Flex_Bias(f) - units);
    f->content.dynamic.data -= Flex_Wide(f) * units;
    f->content.dynamic.rest += units;
}

INLINE Length Flex_Rest(const Flex* f) {
    if (Get_Stub_Flag(f, DYNAMIC))
        return f->content.dynamic.rest;

    if (Stub_Holds_Cells(f))
        return 1;  // capacity of singular non-dynamic arrays is exactly 1

    assert(sizeof(f->content) % Flex_Wide(f) == 0);
    return sizeof(f->content) / Flex_Wide(f);
}

INLINE Size Flex_Total(const Flex* f)
  { return (Flex_Rest(f) + Flex_Bias(f)) * Flex_Wide(f); }


//=//// NUMBER OF WIDTH-SIZED UNITS "USED" IN FLEX ////////////////////////=//
//
// There is an optimization based on STUB_FLAG_DYNAMIC that allows data
// which is sizeof(Cell) or smaller to fit directly in the Flex Stub.
//
// 1. If a Flex is dynamically allocated out of the memory pools, then
//    without the data itself taking up the StubContent, there's room for a
//    full used count in the content.
//
// 2. A non-dynamic Array can store one or zero cells in the StubContent.
//    We report the units used as being 0 if it's the distinguished case of
//    a poisoned cell (added benefit: catches stray writes).
//
// 3. Other non-dynamic Flexes are short, and so they use a byte out of the
//    Flex Info to store the units used.  (This byte is currently free for
//    other purposes in cases [1] and [2].)
//

INLINE Length Flex_Used(const Flex* f) {
    if (Get_Stub_Flag(f, DYNAMIC))
        return f->content.dynamic.used;  // length stored in header [1]
    if (Stub_Holds_Cells(f)) {
        if (Is_Cell_Poisoned(&f->content.fixed.cell))  // empty singular [2]
            return 0;
        return 1;  // one-element singular array [2]
    }
    return USED_BYTE(f);  // small Flex length < sizeof(StubContent) [3]
}

INLINE Length Flex_Dynamic_Used(const Flex* f) {
    assert(Get_Stub_Flag(f, DYNAMIC));
    return f->content.dynamic.used;
}


//=//// TAIL RESERVE ///////////////////////////////////////////////////////=//
//
// Some Flexes need units allocated past Flex_Used() that aren't part of the
// content.  This is the one place that says how many, and both allocation
// (Make_Flex_Into(), expansion, Remake_Flex()) and the capacity tests below
// use it...so callers ask for the capacity they need for *content* only.
//
// 1. Byte-size Flexes reserve a byte at the tail.  A Strand keeps a '\0'
//    there.  Any Binary may later be aliased as a Strand (e.g. AS TEXT!),
//    which would need room for that '\0', so they reserve it too.
//
// 2. Dynamic Arrays aren't terminated, but checked builds poison the cell
//    at the tail to catch out-of-bounds accesses.  Release builds don't, so
//    they don't reserve anything.
//
// 3. A non-dynamic ("singular") Array's capacity is its single cell, and
//    its length is encoded by whether that cell is poisoned.  No tail.
//
// 4. Other Flexes (lists of pointers, keylists, hashlists...) are never
//    terminated.
//
INLINE Length Tail_Reserve_For_Flavor(Flavor flavor, bool dynamic) {
    if (flavor >= MIN_FLAVOR_BYTESIZE)
        return 1;  // [1]
    if (flavor <= MAX_FLAVOR_HOLDS_CELLS)
        return dynamic ? DEBUG_POISON_FLEX_TAILS : 0;  // [2] [3]
    return 0;  // [4]
}

#define Flex_Tail_Reserve(f) \
    Tail_Reserve_For_Flavor(Stub_Flavor(f), Get_Stub_Flag((f), DYNAMIC))

#define Flex_Fits(f,n) \
    ((Flex_Used(f) + (n) + Flex_Tail_Reserve(f)) <= Flex_Rest(f))

#define Is_Flex_Full(f) \
    (not Flex_Fits((f), 1))

#define Flex_Available_Space(f) \
    (Flex_Rest(f) - (Flex_Used(f) + Flex_Tail_Reserve(f)))


//=//// FLEX DATA ACCESSORS ///////////////////////////////////////////////=//
//
// 1. Callers like Cell_Strand() or Cell_Array() are expected to test for
//    BASE_FLAG_UNREADABLE and panic before ever calling these routines.
//
// 2. Because these inline functions are called so often, Flex_Data_At()
//    doesn't call Flex_Data() (which would cost a call in checked builds).
//    Both use the Flex_Data_Unchecked() macro instead.
//
// 3. Note that Flex indexing in C is zero based.  So as far as Flex is
//    concerned, `Flex_Head(T, s)` is the same as `Flex_At(T, s, 0)`
//

#define Flex_Data_Unchecked(f) /* [2] */ \
    (Get_Stub_Flag((f), DYNAMIC) \
        ? raw_cast(Byte*, (f)->content.dynamic.data) \
        : raw_cast(Byte*, &(f)->content))

MUTABLE_IF_C(void*, INLINE) Flex_Data(CONST_IF_C(Flex*) flex)
{
    CONSTABLE(Flex*) f = m_cast(Flex*, flex);

    impossible(not Is_Base_Readable(flex));  // slow assert, assume valid [1]
    return Flex_Data_Unchecked(f);
}

#define Flex_Bytes(flex)  raw_cast(Byte*, Flex_Data(flex))

MUTABLE_IF_C(void*, INLINE) Flex_Data_At(
    Byte w,
    CONST_IF_C(Flex*) flex,
    REBLEN i
){
    CONSTABLE(Flex*) f = m_cast(Flex*, flex);

  #if RUNTIME_CHECKS
    if (w != Flex_Wide(f)) {
        if (BASE_BYTE(f) == BASE_BYTE_FREE)
            printf("Flex_Data_At() asked on free PoolUnit\n");
        else if (Not_Base_Readable(f))
            printf("Flex_Data_At() asked on diminished Flex\n");
        else
            printf(
                "Flex_Data_At() asked %d on width=%d\n",
                w,
                i_cast(int, Flex_Wide(f))
            );
        crash (f);
    }
  #endif

    assert(i <= Flex_Used(f));

    return ((w) * (i)) + Flex_Data_Unchecked(f);  // [2]
}

#define Flex_At(T,f,i) \
    raw_cast(T*, Flex_Data_At(sizeof(T), (f), (i)))  // zero-based [3]

#if RUNTIME_CHECKS
    #define Flex_Head(T,f) \
        Flex_At(T, (f), 0)  // Flex_Data() doesn't check width, _At() does
#else
    #define Flex_Head(T,f) \
        raw_cast(T*, Flex_Data(f))  // slightly faster, but no width check
#endif

#define Flex_Head_Dynamic(T,f) \
    raw_cast(T*, (f)->content.dynamic.data)  // faster if you know it's dynamic

#define Flex_Data_Tail(w,f) \
    Flex_Data_At((w), (f), Flex_Used(f))

#define Flex_Tail(T,f) \
    raw_cast(T*, Flex_Data_Tail(sizeof(T), (f)))

MUTABLE_IF_C(void*, INLINE) Flex_Data_Last(
    size_t wide,
    CONST_IF_C(Flex*) flex
){
    CONSTABLE(Flex*) f = m_cast(Flex*, flex);
    assert(Flex_Used(f) != 0);
    return Flex_Data_At(wide, f, Flex_Used(f) - 1);
}

#define Flex_Last(T,f) \
    raw_cast(T*, Flex_Data_Last(sizeof(T), (f)))


//=//// FLEX TERMINATION //////////////////////////////////////////////////=//
//
// R3-Alpha had a concept of termination which was that all Flexes had one
// full-sized unit at their tail which was set to zero bytes.  Revolt moves
// away from this concept...it only has terminating '\0' on UTF-8 Strings,
// a reserved terminating *position* on Blobs (in case they become
// aliased as UTF-8 Strings), and the checked build terminates Arrays in order
// to catch out-of-bounds accesses more easily:
//
// https://forum.rebol.info/t/1445
//
// A Flex's tail is in one of two states:
//
// * TERMINATED: what Term_Flex_If_Necessary() writes, and what
//   Assert_Flex_Term_If_Needed() checks.  "Terminated" means the tail holds
//   whatever its invariant requires, which isn't always '\0'.  A Strand has
//   '\0'.  When the build has DEBUG_POISON_FLEX_TAILS, a Binary has a poison
//   byte [1] and a dynamic Array has a poisoned Cell.  Nothing else has a
//   tail invariant.
//
// * POISONED: what Set_Flex_Used() leaves.  This is the same as TERMINATED,
//   except that a Strand gets the poison byte too.  Set_Flex_Used() is for
//   code that is going to write the content and then terminate it itself
//   (e.g. Term_Strand_Len_Size(), which also updates the codepoint count).
//   Poisoning the Strand's tail catches code that forgets to do that.
//
// The memory routines that change a Flex's length or move its data around
// (Expand_Flex_At_Index_And_Update_Used(), Expand_Flex_Tail_And_Update_Used(),
// Remove_Flex_Units_And_Update_Used(), Unbias_Flex()) leave the tail
// TERMINATED, so their callers don't need to re-terminate.  (A Strand's codepoint
// count is still the caller's job.)
//
// 1. A Binary alias of a String must have all modifications keep it as valid
//    UTF-8, and it must maintain a `\0` terminator.  Because all Binary
//    are candidates for being aliased as String, they reserve a byte at
//    their tail.  This debug setting helps ensure that Blobs are setting
//    the '\0' tail intentionally when appropriate by poisoning the byte.
//
// 2. There's a difference with how byte buffers are handled vs. Array, in
//    that Arrays have to be expanded before they are written to, so that
//    the Cells are formatted.  Byte strings don't have that requirement,
//    so the code isn't stylized to set the used size first and then put
//    data into the buffer.  So it wouldn't do any good to put a poison
//    byte at the head of a Flex allocation and expect to be able to see
//    it before the termination.  Review if callers can/should be changed.
//

#if DEBUG_POISON_FLEX_TAILS
    #define ONE_IF_POISON_TAILS 1

    #define BINARY_BAD_UTF8_TAIL_BYTE 0xFE  // Blobs reserve tail byte [1]

    INLINE void Poison_Flex_Tail_If_Debug(Flex* f) {
        if (Stub_Holds_Bytes(f))  // Strands too, see POISONED above
            *Flex_Tail(Byte, f) = BINARY_BAD_UTF8_TAIL_BYTE;
        else if (Stub_Holds_Cells(f) and Get_Stub_Flag(f, DYNAMIC))
            Poison_Cell(Flex_Tail(Cell, f));
    }

    INLINE void Unpoison_Flex_Tail_If_Debug(Flex* f) {
        if (Stub_Holds_Cells(f) and Get_Stub_Flag(f, DYNAMIC)) {
            Cell* tail = Flex_Tail(Cell, f);
            assert(Is_Cell_Poisoned(tail));
            Erase_Cell(tail);
        }
        else {
            // byte tails can't be checked here [2]
        }
    }
#else
    #define ONE_IF_POISON_TAILS 0

    #define Poison_Flex_Tail_If_Debug(f) NOOP
    #define Unpoison_Flex_Tail_If_Debug(f) NOOP
#endif

INLINE void Term_Flex_If_Necessary(Flex* f) {  // leave tail TERMINATED
    if (Is_Stub_Strand(f))
        *Flex_Tail(Byte, f) = '\0';
    else
        Poison_Flex_Tail_If_Debug(f);
}

#if NO_RUNTIME_CHECKS
    #define Assert_Flex_Term_If_Needed(f)  NOOP
#else
    #define Assert_Flex_Term_If_Needed(f) \
        Assert_Flex_Term_Core(f)
#endif

#define Note_Flex_Maybe_Term(f) \
    possibly(f)  // no-op, validates expr


//=//// SETTING FLEX LENGTH/SIZE //////////////////////////////////////////=//
//
// There are four ways to set the length, which differ in what they do to
// the tail (see FLEX TERMINATION above):
//
// * Set_Flex_Len() sets the length and leaves the tail TERMINATED.  It's for
//   any Flex but a Strand, whose length in codepoints has to be updated
//   along with its size (see Term_Strand_Len_Size()).
//
// * Term_Flex_Used() is the same, but works on a Strand too, leaving its
//   codepoint count to the caller.  The memory routines use it.
//
// * Set_Flex_Used() leaves the tail POISONED.  It's for code working on
//   bytes that will write the terminator itself.  (For any Flex that isn't
//   byte-sized, POISONED and TERMINATED are the same.)
//
// * Set_Flex_Used_Internal() only stores the length, for the memory
//   routines that take care of the tail themselves.
//
// 1. Right now FLEX_FLAG_FIXED_SIZE merely means they can't expand, but
//    they set the flag before initializing things like termination and the
//    length.  If this routine were to disallow it, then the flag wouldn't
//    be passed into Flex creation but could only be added afterward.
//
// 2. UTF-8 Strings maintain a length in codepoints (in misc.num_codpoints),
//    plus the size in bytes (as "used").  It's expected that both will be
//    updated together--see Term_Strand_Len_Size().  But sometimes the used
//    field is updated solo by a Binary-based routine in an intermediate step.
//    That's okay so long as the length is not consulted before the String
//    handling code finalizes it.  DEBUG_UTF8_EVERYWHERE makes violations
//    obvious by corrupting the length.

INLINE void Set_Flex_Used_Internal(Flex* f, Count used) {
    /* assert(Not_Flex_Flag(s, FIXED_SIZE)); */  // [1]
    if (Get_Stub_Flag(f, DYNAMIC))
        f->content.dynamic.used = used;  // USED_BYTE() acts as MIRROR_BYTE()
    else {
        assert(used < Size_Of(f->content));

        if (Stub_Holds_Cells(f)) {  // content used by cell, no room for length
            if (used == 0)
                Poison_Cell(&f->content.fixed.cell);  // poison means 0 used
            else {
                assert(used == 1);  // any non-poison will mean length 1
                if (not Is_Cell_Poisoned(&f->content.fixed.cell)) {
                    // it was already length 1, leave the cell alone
                } else
                    Erase_Cell(&f->content.fixed.cell);
            }
        }
        else
            USED_BYTE(f) = used;
    }

  #if DEBUG_UTF8_EVERYWHERE
    if (Is_Stub_Non_Symbol(f)) {
        Corrupt_If_Needful(MISC_STRAND_NUM_CODEPOINTS(f));  // catch violators [2]
        Touch_Stub_If_Debug(f);
    }
  #endif
}

INLINE void Set_Flex_Used(Flex* f, Count used) {
    Unpoison_Flex_Tail_If_Debug(f);
    Set_Flex_Used_Internal(f, used);
    Poison_Flex_Tail_If_Debug(f);
}

INLINE void Term_Flex_Used(Flex* f, Count used) {  // tail TERMINATED
    Unpoison_Flex_Tail_If_Debug(f);
    Set_Flex_Used_Internal(f, used);
    Term_Flex_If_Necessary(f);
}

INLINE void Set_Flex_Len(Flex* f, Length len) {
    assert(not Is_Stub_Strand(f));  // use _Len_Size() instead [2]
    Term_Flex_Used(f, len);
}

#if CPLUSPLUS_11  // catch cases when calling on Strand* directly
    INLINE void Set_Flex_Len(Strand* s, Length len) = delete;
#endif

// Optimized expand when at tail (but, does not reterminate)
//
INLINE Result(None) Expand_Flex_Tail_And_Update_Used(Flex* f, REBLEN delta) {
    if (Flex_Fits(f, delta))
        Term_Flex_Used(f, Flex_Used(f) + delta);  // tail TERMINATED either way
    else {
        trap (
          Expand_Flex_At_Index_And_Update_Used(f, Flex_Used(f), delta)
        );
    }
    return none;
}


//=//// PUSHING ONE UNIT //////////////////////////////////////////////////=//
//
// Several Flexes are used as stacks or lists of fixed-size items that aren't
// Cells: g_gc.manuals, the GC's mark stack and guard list, the mold stack,
// the dispatcher table.  Push_Uninitialized_Unit_To_Flex() makes room for one
// more item if there isn't any, adds one to the length, and gives back the
// address of the new item for the caller to fill in.
//
// 1. Arrays have their own pushing routines, which format the new Cell, and
//    a Strand's length in codepoints would have to be kept up to date.
//
// 2. Room for 8 more is asked for, though Grown_Flex_Capacity() usually
//    gives more than that.
//
INLINE Result(void*) Push_Uninitialized_Unit_To_Flex(Flex* f) {
    assert(not Stub_Holds_Cells(f) and not Is_Stub_Strand(f));  // [1]

    if (Is_Flex_Full(f)) {
        trap (
          Extend_Flex_If_Necessary_But_Dont_Change_Used(f, 8)  // [2]
        );
    }

    Length used = Flex_Used(f);
    Set_Flex_Len(f, used + 1);
    return Flex_Data_At(Flex_Wide(f), f, used);
}


//=//// FLEX CREATION /////////////////////////////////////////////////////=//
//
// If the data is tiny enough, it will be fit into the Flex Stub itself.
// A Small Flex will be allocated from a memory pool.
// A Large Flex will be allocated from system memory.
//
// An unmanaged Flex is normally "tracked": it's added to g_gc.manuals, so it
// can be found and freed if a panic() unwinds past the code that made it.
// Make_Untracked_Flex() skips that, for the few Flexes whose lifetimes are
// handled some other way (g_gc.manuals itself, a Strand's BookmarkList).
// Like Make_Untracked_Stub(), it's easy to leak with...use with care.
//
// 1. A size too big to allocate always needs dynamic memory (it can't fit in
//    the Stub), so Flex_Data_Alloc() is where it gets refused.  (The fit test
//    is done in 64 bits so a huge capacity can't wrap around on 32-bit
//    platforms and look small enough to fit in the Stub.)  Its failure
//    is handled by freeing the Stub that was already prepared.
//
// 2. It is more efficient if you know a Flex is going to become managed to
//    create it in the managed state.  But be sure no evaluations are called
//    before it's made reachable by the GC, or use Push_Lifeguard().
//
// 3. The capacity asked for is for content.  Any tail reserve is added
//    here, once it's known whether the Flex will be dynamic.
//
// 4. The Flex isn't in g_gc.manuals yet, so it can't be freed with
//    Free_Unmanaged_Flex() (which would look for it in that list).  It is
//    freed the way GC_Kill_Flex() would, which isn't defined until later.
//
INLINE Result(Flex*) Make_Untracked_Flex_Into(
    Flags flags,
    Result(void*) preallocated,
    REBLEN capacity
){
    require (
      void* pre = preallocated
    );

    Flavor flavor = Flavor_From_Flags(flags);
    assert(flavor != FLAVOR_0 and flavor <= MAX_FLAVOR);

    size_t wide = Wide_For_Flavor(flavor);  // too-big is checked by [1]

    assume (
      Flex* s = raw_downcast Prep_Stub(flags, pre)
    );

    if (
        (flags & STUB_FLAG_DYNAMIC)  // inlining will constant fold
        or (
            (i_cast(REBU64, capacity) + Tail_Reserve_For_Flavor(flavor, false))
                * wide > sizeof(s->content)  // [1]
        )
    ){
        Set_Stub_Flag(s, DYNAMIC);
        capacity += Tail_Reserve_For_Flavor(flavor, true);  // [3]

        Flex_Data_Alloc(s, capacity) except (Error* e) {  // e.g. too big [1]
            Clear_Base_Managed_Bit(s);
            Set_Stub_Unreadable(s);
            GC_Kill_Stub(s);

            return_fail (e);
        }

      #if DEBUG_COLLECT_STATS
        g_mem.flex_memory += capacity * wide;
      #endif
    }

    return s;
}

INLINE Result(Flex*) Make_Flex_Into(
    Flags flags,
    Result(void*) preallocated,
    REBLEN capacity
){
    trap (
      Flex* s = Make_Untracked_Flex_Into(flags, preallocated, capacity)
    );

    if (flags & BASE_FLAG_MANAGED)  // more efficient if managed [2]
        return s;

    void* slot = Push_Uninitialized_Unit_To_Flex(g_gc.manuals) except (
        Error* e
    ){
        GC_Kill_Stub(Diminish_Stub(s));  // not in g_gc.manuals [4]
        return_fail (e);
    }
    *cast(Flex**, slot) = s;  // will need to find/remove from this list later

    return s;
}

#define Make_Flex(flags, capacity) \
    Make_Flex_Into((flags), Alloc_Stub(), (capacity))

#define Make_Untracked_Flex(flags, capacity) \
    Make_Untracked_Flex_Into((flags), Alloc_Stub(), (capacity))

//=//// FLEX MONITORING ///////////////////////////////////////////////////=//
//
// This once used a Flex flag in checked builds to tell whether a Flex was
// monitored or not.  But Flex flags are scarce, so the feature was scaled
// back to just monitoring a single node.  It could also track a list--but the
// point is just that stealing a flag is wasteful.
//
#if DEBUG_MONITOR_FLEX
    INLINE void Debug_Monitor_Flex(void *p) {
        printf("Adding monitor to %p on TICK %" PRIu64 "\n", p, TICK);
        fflush(stdout);
        g_mem.monitoring = cast(Flex*, p);
    }
#endif
