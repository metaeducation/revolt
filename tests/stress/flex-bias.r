Rebol [
    title: "Flex Head Removal and Bias"
    file: %flex-bias.r
    description: --[
        Removing from the head of a Flex can absorb the removal by moving
        the data pointer forward (the "bias") instead of sliding the
        content.  This drives BLOCK!, BLOB! and TEXT! through that: single
        takes that build up bias, head inserts that reuse it, large removals
        that exceed MAX_FLEX_BIAS (and the old 16-bit limit), and draining
        to empty.  Targets Remove_Flex_Units_And_Update_Used(),
        Add_Flex_Bias(), Subtract_Flex_Bias() and Unbias_Flex().
    ]--
]

i: null
blk: copy []
repeat 10000 [append blk i: 1 + any [i 0]]
repeat 5000 [take blk]
assert [5001 = first blk]
assert [5000 = length of blk]
insert blk 5000
insert blk 4999
assert [4999 = first blk]
assert [10000 = last blk]
take:part blk 3000
assert [7999 = first blk]

bin: copy #{}
repeat 20000 [append bin #{00010203}]
take:part bin 70000
assert [10000 = length of bin]
assert [#{00010203} = copy:part bin 4]
repeat 2500 [take:part bin 4]
assert [empty? bin]
append bin #{AABB}
assert [bin = #{AABB}]

s: copy -[]-
repeat 5000 [append s -[abcd]-]
repeat 3000 [take s]
assert [17000 = length of s]
assert [#"a" = first s]
insert s -[xyz]-
assert ["xyzabcd" = copy:part s 7]
take:part s 17003
assert [empty? s]
append s -[ok]-
assert [s = "ok"]

i: null
q: copy []
repeat 20000 [append q 1  take q]
assert [empty? q]
recycle
print "flex-bias ok"
