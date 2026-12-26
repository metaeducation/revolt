Rebol [
    title: "Flex growth workload: map"
    file: %map.r
    description: "Prints num-flex-expanded and flex-memory from STATS:PROFILE"
]

i: k: null
mp: to map! []
repeat 5000 [i: 1 + any [i 0]  mp.(join -[k]- form i): i]
p: stats:profile
print [p.num-flex-expanded p.flex-memory]
