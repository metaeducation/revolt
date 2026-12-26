Rebol [
    title: "Flex growth workload: interleave"
    file: %interleave.r
    description: "Prints num-flex-expanded and flex-memory from STATS:PROFILE"
]

ss: copy []
repeat 20 [append ss copy -[]-]
repeat 5000 [for-each s ss [append s -[xy]-]]
p: stats:profile
print [p.num-flex-expanded p.flex-memory]
