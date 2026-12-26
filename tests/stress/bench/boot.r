Rebol [
    title: "Flex growth workload: boot"
    file: %boot.r
    description: "Prints num-flex-expanded and flex-memory from STATS:PROFILE"
]

p: stats:profile
print [p.num-flex-expanded p.flex-memory]
