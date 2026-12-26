Rebol [
    title: "Flex growth workload: str-append"
    file: %str-append.r
    description: "Prints num-flex-expanded and flex-memory from STATS:PROFILE"
]

s: copy -[]-
repeat 100000 [append s -[x]-]
p: stats:profile
print [p.num-flex-expanded p.flex-memory]
