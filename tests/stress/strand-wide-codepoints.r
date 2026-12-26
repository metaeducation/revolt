Rebol [
    title: "Strings of Wide Codepoints"
    file: %strand-wide-codepoints.r
    description: --[
        Builds a string of 4-byte codepoints (U+10FFFF) mixed with ASCII,
        changes characters to codepoints of a different encoded size (which
        shifts the bytes after them), and takes from the head.  Then checks
        that codepoints UTF-8 can't hold (surrogates, and anything over
        U+10FFFF) are refused when making a RUNE!.
    ]--
]

t: e: null

t: copy ""
repeat 200 [append t make-char 1114111, append t "x"]
assert [400 = length of t]
repeat 50 [change at t 100 #e, change at t 101 make-char 128512]
assert [400 = length of t]
assert [#e = pick t 100, 128512 = codepoint of pick t 101]
take:part t 150
assert [250 = length of t, 1114111 = codepoint of first t]

for-each [id code] [
    no-utf8-surrogates [make rune! 55296]
    no-utf8-surrogates [make rune! 57343]
    codepoint-too-high [make rune! 1114112]
][
    e: sys.util/recover code
    assert [error? e, id = e.id]
]
recycle
print "strand-wide-codepoints ok"
