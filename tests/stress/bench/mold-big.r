Rebol [
    title: "Flex growth workload: mold-big"
    file: %mold-big.r
    description: "Prints num-flex-expanded and flex-memory from STATS:PROFILE"
]

m: null
big: copy []
repeat 2000 [append big -[some text to mold]-]
repeat 5 [m: mold big]
p: stats:profile
print [p.num-flex-expanded p.flex-memory]
