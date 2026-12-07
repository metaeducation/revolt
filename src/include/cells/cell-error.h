//
//  file: %cell-context.h
//  summary: "Context definitions AFTER including %tmp-internals.h"
//  project: "Rebol 3 Interpreter and Run-time (Revolt branch)"
//  homepage: https://github.com/metaeducation/ren-c/
//
//=////////////////////////////////////////////////////////////////////////=//
//
// Copyright 2012-2025 Revolt Open Source Contributors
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
// An FAILURE! in Revolt is an antiform error state.
//
// It is specifically an "unstable antiform"...which means it not only can't
// be stored in lists like BLOCK!...it also can't be stored in variables.
// Failures will be elevated to an exceptions if you try to manipulate them
// without using ^META operations.
//
//=//// NOTES ////////////////////////////////////////////////////////////=//
//


INLINE bool Is_Varlist_Of_Error(VarList* varlist) {
    KeyList* keylist = Bonus_Keylist(varlist);
    VarList* err_varlist = Cell_Varlist(LIB(ERROR_X));
    KeyList* err_keylist = Bonus_Keylist(err_varlist);

    if (
        (err_keylist == keylist and varlist != err_varlist)
        or LINK_KEYLIST_ANCESTOR(keylist) == err_keylist
    ){
        return true;
    }
    return false;
}

INLINE bool Is_Error_Cell(const Cell* v) {
    if (Heart_Of(v) != HEART_OBJECT)
        return false;
    return Is_Varlist_Of_Error(Cell_Varlist(v));
}

INLINE bool Is_Error(const Stable* v) {
    if (Kind_Of(v) == KIND_OBJECT)
        return Is_Error_Cell(v);
    return false;
}

#define Is_Possibly_Unstable_Value_Error(v) \
    Is_Error(As_Stable(Possibly_Unstable(v)))

INLINE bool Is_Class_Error(const Stable* v) {
    assert(Is_Class(v));
    VarList* eclass = Cell_Varlist(LIB(ERROR_X));
    return Cell_Varlist(v) == eclass;
}

INLINE Error* Cell_Error(const Cell* c) {
    assert(Is_Error_Cell(c));
    return cast(Error*, Cell_Varlist(c));
}

INLINE Element* Init_Error_Cell(Init(Dual) out, VarList* c) {
    assert(Is_Varlist_Of_Error(c));
    return TRACK(Init_Varlist_Cell_Untracked((out), HEART_OBJECT, (c)));
}


//=//// ERROR FIELD ACCESS ////////////////////////////////////////////////=//
//
// Errors are a subtype of ANY-CONTEXT? which follow a standard layout.
// That layout is in %specs/sysobj.r as standard/error.
//
// Historically errors could have a maximum of 3 arguments, with the fixed
// names of `arg1`, `arg2`, and `arg3`.  They would also have a numeric code
// which would be used to look up a a formatting block, which would contain
// a block for a message with spots showing where the args were to be inserted
// into a message.  These message templates can be found in %specs/errors.r
//
// Revolt is exploring the customization of user errors to be able to provide
// arbitrary named arguments and message templates to use them.  It is
// a work in progress, but refer to the FAIL native, the corresponding
// `panic()` C macro in the source, and the various routines in %c-error.c

#define ERR_VARS(e) \
    cast(ERROR_VARS*, Varlist_Slots_Head(e))

#define VAL_ERR_VARS(v) \
    ERR_VARS(Cell_Varlist(v))

INLINE void Force_Location_Of_Error(Error* error, Level* L) {
    ERROR_VARS *vars = ERR_VARS(error);

    DECLARE_STABLE (where);
    require (
      Read_Slot(where, &vars->where)
    );
    if (Is_Null(where))
        Set_Location_Of_Error(error, L);
}


//=//// NON-ANTIFORM ERROR! STATE /////////////////////////////////////////=//
//
// It may be that FAILURE! becomes simply an antiform of any generic OBJECT!
// (a bit like "armed" errors vs. "disarmed" objects in Rebol2).
//
// However, the ERROR! type has historically been a specially formatted
// subtype of OBJECT!.
//

INLINE Value* Failify_Cell_And_Force_Location(Exact(Value*) v) {
    assert(Is_Possibly_Unstable_Value_Error(v));
    Force_Location_Of_Error(Cell_Error(v), TOP_LEVEL);  // ideally a noop
    Source* a = Alloc_Singular(STUB_MASK_MANAGED_SOURCE);
    Copy_Cell(Stub_Cell(a), As_Element(v));
    Init_Pack(v, a);
    return v;  // unstable pack antiform, with unlifted ERROR! in it
}

INLINE Element* Disarm_Failure(Exact(Value*) v) {  // FAILURE! => ERROR!
    assert(Is_Pack(v));

    const Element* tail;
    const Element* first = List_At(&tail, v);
    assert(tail == first + 1);  // length 1 pack, unlifted object, is FAILURE
    assert(Is_Error(first));

    return Copied_Cell(v, first);
}

INLINE Error* Error_Of_Failure(const Value* v) {
    assert(Is_Pack(v));

    const Element* tail;
    const Element* first = List_At(&tail, v);
    assert(tail == first + 1);  // length 1 pack, unlifted object, is FAILURE
    assert(Is_Error(first));

    return Cell_Error(first);
}

INLINE Error* Error_Of_Lifted_Failure(const Element* v) {
    assert(Is_Lifted_Pack(v));

    const Element* tail;
    const Element* first = List_At(&tail, v);
    assert(tail == first + 1);  // length 1 pack, unlifted object, is FAILURE
    assert(Is_Error(first));

    return Cell_Error(first);
}
