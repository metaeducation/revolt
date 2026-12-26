Rebol [
    title: "Flex growth workload: many-small"
    file: %many-small.r
    description: "Prints num-flex-expanded and flex-memory from STATS:PROFILE"
]

s: null
c: copy []
repeat 10000 [s: copy -[]- repeat 10 [append s -[ab]-] append c s]
p: stats:profile
print [p.num-flex-expanded p.flex-memory]
