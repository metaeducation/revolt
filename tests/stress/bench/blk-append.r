Rebol [
    title: "Flex growth workload: blk-append"
    file: %blk-append.r
    description: "Prints num-flex-expanded and flex-memory from STATS:PROFILE"
]

b: copy []
repeat 50000 [append b 1]
p: stats:profile
print [p.num-flex-expanded p.flex-memory]
