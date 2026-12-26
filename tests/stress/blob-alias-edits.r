Rebol [
    title: "BLOB! Edits of a String's Bytes"
    file: %blob-alias-edits.r
    description: --[
        AS BLOB! of a TEXT! gives a BLOB! that shares the string's bytes.
        Edits through that BLOB! must keep the string valid UTF-8 with no
        0 bytes, and keep its codepoint count and bookmark right.

        Edits that land on codepoint boundaries go through, and the string
        must come out right.  Edits that would split a codepoint, or that
        rearrange or overwrite non-ASCII bytes in place, must fail and leave
        the string unchanged.  Plain BLOB!s must be unaffected.

        Targets Modify_String_Or_Blob() (its BLOB! alias path) and the
        in-place operations in %t-binary.c: CLEAR, REVERSE, SORT, SHUFFLE,
        SWAP and ADD-TO-BINARY.
    ]--
]

s: b: x: n: null

fails-with: lambda [id [word!] code [block!]] [
    let e: sys.util/recover code
    all [error? e, id = e.id]
]

; Allowed edits must give the right string and length

s: copy -[aébc]- b: as blob! s
clear skip b 3
assert [s = -[aé]-, 2 = length of s]

s: copy -[aébc]- b: as blob! s
clear b
assert [empty? s]

s: copy -[aébc]- b: as blob! s
remove skip b 3
assert [s = -[aéc]-, 3 = length of s]

s: copy -[aébc]- b: as blob! s
take:part skip b 1 2
assert [s = -[abc]-, 3 = length of s]

s: copy -[aébc]- b: as blob! s
change skip b 3 #{5A}
assert [s = -[aéZc]-, 4 = length of s]

s: copy -[aébc]- b: as blob! s
reverse skip b 3
assert [s = -[aécb]-, 4 = length of s]

s: copy -[cba]- b: as blob! s
sort b
assert [s = -[abc]-]

s: copy -[abcd]- b: as blob! s
shuffle b
assert [4 = length of s, -[abcd]- = sort copy s]

s: copy -[ab]- b: as blob! s x: copy #{43}
swap b x
assert [s = -[Cb]-, x = #{61}, 2 = length of s]

; Refused edits must leave the string as it was

s: copy -[aébc]- b: as blob! s
assert [fails-with 'bad-utf8-bin-edit [clear skip b 2]]
assert [s = -[aébc]-, 4 = length of s]

s: copy -[aébc]- b: as blob! s
assert [fails-with 'bad-utf8-bin-edit [take skip b 2]]
assert [s = -[aébc]-, 4 = length of s]

s: copy -[aébc]- b: as blob! s
assert [fails-with 'bad-utf8-bin-edit [reverse b]]
assert [s = -[aébc]-]

s: copy -[cbé]- b: as blob! s
assert [fails-with 'bad-utf8-bin-edit [sort b]]
assert [s = -[cbé]-]

s: copy -[aé]- b: as blob! s
assert [fails-with 'bad-utf8-bin-edit [shuffle b]]
assert [s = -[aé]-]

s: copy -[aé]- b: as blob! s x: copy #{41}
assert [fails-with 'bad-utf8-bin-edit [swap skip b 1 x]]
assert [s = -[aé]-, x = #{41}]

s: copy -[ab]- b: as blob! s x: copy #{00}
assert [fails-with 'illegal-zero-byte [swap b x]]
assert [fails-with 'illegal-zero-byte [swap x b]]
assert [s = -[ab]-, x = #{00}]

s: copy -[ab]- b: as blob! s
assert [fails-with 'bad-utf8-bin-edit [add-to-binary b 1]]
assert [s = -[ab]-]

; CLEAR of a long string past its bookmark (PICK sets the bookmark)

s: copy -[xyz]-
repeat 40 [append s -[é]-]
b: as blob! s
pick s 30
clear skip b 7  ; x y z (3 bytes) and two é (4 bytes)
assert [5 = length of s, #z = pick s 3, #é = pick s 5]

; Plain BLOB!s are unaffected

b: copy #{0102FF}
reverse b
assert [b = #{FF0201}]
sort b
assert [b = #{0102FF}]
shuffle b
assert [#{0102FF} = sort copy b]
clear next b
assert [1 = length of b]
b: copy #{00FF}
add-to-binary b 1
assert [b = #{0100}]

print "blob-alias-edits ok"
