Rebol [
    title: "Remake_Flex() Callers"
    file: %flex-remake.r
    description: --[
        Remake_Flex() reallocates a Flex in place, keeping or dropping its
        content.  Its two callers are the mold buffer (shrunk back down
        after a large MOLD) and map hashlists (rebuilt as a map grows).
        This makes a 400K mold and a 3000-key map, then grows strings,
        binaries and blocks past their in-Stub size.
    ]--
]

big: copy []
repeat 20000 [append big -[some text to mold]-]
m: mold big
s: mold [a b c]
assert [s = "[a b c]"]
mp: to map! []
i: k: null
repeat 3000 [k: join -[k]- form 1 + any [i 0]  i: 1 + any [i 0]  mp.(k): i]
assert [3000 = select mp -[k3000]-]
assert [1 = select mp -[k1]-]
t: copy -[]-
repeat 100 [append t -[ab]-]
b: copy #{}
repeat 100 [append b #{01}]
a: copy []
repeat 100 [append a 1]
recycle
assert [200 = length of t, 100 = length of b, 100 = length of a]
print "flex-remake ok"
