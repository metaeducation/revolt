Rebol [
    title: "String Edits With a Bookmark"
    file: %strand-bookmark-edits.r
    description: --[
        A string's bookmark caches the byte offset of one codepoint index.
        Every edit must leave it valid (see
        Update_Strand_Bookmark_After_Edit_At() in %stub-strand.h).

        This makes 1500 edits at scattered positions to a string of 1, 2 and
        3 byte codepoints, and the same edits to a block of runes, checking
        after each edit that the two agree character by character.  A PICK
        after each edit keeps moving the bookmark.  The edits are INSERT,
        CHANGE, CHANGE:PART with growth, REMOVE, TAKE:PART, POKE and CLEAR.

        Then it makes 600 more edits through AS BLOB! of the string, at
        codepoint boundaries.  Those give a byte position, which has to be
        turned into a codepoint index (Strand_Index_At()), and that lookup
        uses and moves the bookmark too.

        A stale bookmark shows up as a character mismatch within the first
        few dozen edits.  A build with DEBUG_UTF8_EVERYWHERE=1 also checks
        each Strand_At() result and the bookmark after each Modify, but
        that build is much slower.
    ]--
]


chars: [#a #é #€ #b]
s: k: pos: len: c: j: op: n: b: null
s: copy -[]-
k: copy []

check: lambda [where] [
    if (length of s) <> (length of k) [
        panic ["length mismatch at" where (length of s) (length of k)]
    ]
    j: 1
    while [j <= length of k] [
        if (pick s j) <> (pick k j) [
            panic ["char mismatch at" where "index" j]
        ]
        j: j + 1
    ]
]

n: 0
while [n < 1500] [
    n: n + 1
    len: length of s
    pos: 1 + remainder (n * 37) (len + 1)
    c: pick chars (1 + remainder n 4)
    op: remainder (n * 7) 9
    case [
        len < 50 [insert at s pos c, insert at k pos c]
        op = 0 [insert at s pos c, insert at k pos c]
        op = 1 [insert at s pos -[xé€]-, insert at k pos spread [#x #é #€]]
        all [op = 2, pos <= len] [change at s pos c, change at k pos c]
        all [op = 3, pos <= len] [remove at s pos, remove at k pos]
        all [op = 4, pos <= len] [poke s pos c, poke k pos c]
        all [op = 5, pos < len] [take:part at s pos 2, take:part at k pos 2]
        all [op = 6, len > 120] [clear at s pos, clear at k pos]
        all [op = 7, pos <= len] [change:part at s pos -[€€€]- 1, change:part at k pos spread [#€ #€ #€] 1]
        <else> [if pos <= len [pick s pos]]
    ]
    if not empty? s [pick s (1 + remainder (n * 13) (length of s))]  ; moves bookmark
    check n
]
; Edits through AS BLOB!, so Modify has to turn byte offsets into indexes

bytes-before: lambda [pos] [length of as blob! copy:part s (pos - 1)]
char-bytes: lambda [c] [as blob! append copy -[]- c]

n: 0
while [n < 600] [
    n: n + 1
    len: length of s
    pos: 1 + remainder (n * 37) (len + 1)
    c: pick chars (1 + remainder n 4)
    b: skip (as blob! s) (bytes-before pos)
    op: remainder (n * 7) 3
    case [
        all [op = 1, pos <= len, len >= 50] [
            remove:part b (length of char-bytes pick s pos)
            remove at k pos
        ]
        all [op = 2, pos <= len] [
            change:part b (char-bytes c) (length of char-bytes pick s pos)
            change at k pos c
        ]
        <else> [insert b (char-bytes c), insert at k pos c]
    ]
    if not empty? s [pick s (1 + remainder (n * 13) (length of s))]
    check n
]

print "strand-bookmark-edits ok"
