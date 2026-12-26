Rebol [
    title: "HIJACK With No Hijacker, Then GC"
    file: %hijack-unimplemented-gc.r
    description: --[
        HIJACK of a function with ^void (no hijacker) leaves a details
        array whose slot past the archetype was once left erased.  The swap
        gives that array to the original function, and the next RECYCLE
        reached the erased cell and crashed.  The slot is now unreadable,
        which the GC skips.  Calling the unimplemented function must raise
        an error, and the saved copy must still work.
    ]--
]

foo: func [x] [return x + 1]
another-foo: foo/
old-foo: hijack foo/ ^void
recycle
e: sys.util/recover [another-foo 1]
assert [error? e]
assert [11 = old-foo 10]
recycle
print "hijack-unimplemented-gc ok"
