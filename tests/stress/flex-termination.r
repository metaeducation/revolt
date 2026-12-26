Rebol [
    title: "Flex Tail Termination Through Each Memory Path"
    file: %flex-termination.r
    description: --[
        The Flex memory routines must leave the tail TERMINATED (see
        %stub-flex.h): '\0' for a string, and the poison for a BLOB! or
        array in poisoning builds.  This sends TEXT!, BLOB!, BITSET! and
        BLOCK! through each path that changes a length: in-place and
        reallocating expansion, head (bias) removal, middle removal, removal
        to the end, and partial copies.  Checked builds assert the tail
        state, so a wrong path crashes here.
    ]--
]

s: copy -[abcdefghijklmnopqrstuvwxyz]-
repeat 5 [append s s]
n: length of s
take:part s 10
remove:part skip s 20 30
insert skip s 5 -[XYZ]-
change:part skip s 2 -[1234567890]- 3
t: copy:part skip s 3 40
assert [40 = length of t]
assert [(n - 30) = length of s]
b: copy #{000102030405060708090A0B0C0D0E0F} repeat 6 [append b b]
take:part b 7
remove:part skip b 3 4
insert b #{DEADBEEF}
c: copy:part skip b 2 9
assert [9 = length of c]
bs: make bitset! 8
bs.1000: okay
assert [bs.1000]
assert [not bs.999]
x: copy -[]-
repeat 2000 [insert x -[q]-  if 0 = remainder length of x 7 [take x]]
blk: copy []
repeat 300 [append blk 1]
take:part blk 200
remove:part skip blk 10 20
insert blk spread [a b c]
assert [83 = length of blk]
recycle
print "flex-termination ok"
