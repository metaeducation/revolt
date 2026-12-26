Rebol [
    title: "Flex Capacity, Tail Reserve and Growth"
    file: %flex-reserve-and-growth.r
    description: --[
        Fills arrays, strings and binaries at sizes around the memory pool
        boundaries (0 to 257), then inserts, appends, removes and copies
        (including deep copies).  Also grows the data stack with deep
        recursion, and exercises COLLECT, object keylists, maps, and
        repeated head inserts into a string.

        Worth running on a build with DEBUG_POISON_FLEX_TAILS=0 as well as
        the normal checked build.  That build gives arrays the release-build
        tail reserve (none), while keeping all of the assertions, so it
        catches code that quietly depends on a spare slot past the end.
    ]--
]

b: c: d: s: bin: t: null

for-each 'n [0 1 2 3 4 5 7 8 9 15 16 17 31 32 33 63 64 65 127 128 129 255 256 257] [
    b: make block! n
    repeat n [append b n]
    insert b 'head
    append b 'tail
    assert [(n + 2) = length of b]
    c: copy b
    d: copy:deep reduce [b c]
    assert [(n + 2) = length of second d]
    remove b
    take:part c 2
    assert [(n + 1) = length of b, n = length of c]
    s: make text! n
    repeat n [append s "x"]
    assert [n = length of s]
    bin: make blob! n
    repeat n [append bin #{FF}]
    assert [n = length of bin]
]

deep: func [n] [return either n = 0 [0] [1 + deep n - 1]]
assert [2000 = deep 2000]

b: collect [repeat 1000 [keep spread [a b]]]
assert [2000 = length of b]

o: make object! []
repeat 200 [extend o (to word! join "f" form random 100000) 1]
m: to map! [a 1 b 2 c 3]
m.d: 4
assert [4 = length of m]

s: copy ""
repeat 500 [insert s "ab"]
assert [1000 = length of s]

b: copy []
repeat 5000 [append b 'x]
repeat 4900 [take b]
assert [100 = length of b]

s: copy ""
repeat 3000 [append s "ab"]
repeat 2000 [take s]
assert [4000 = length of s]

assert [parse "aaabbb" [some "a" some "b"]]
recycle
print "flex-reserve-and-growth ok"
