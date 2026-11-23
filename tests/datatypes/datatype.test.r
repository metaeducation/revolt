; datatypes/datatype.r

(not kind? 1)

(kind! = type of frame!)

(
    for-each 'typename [
        frame! blob! bitset! block! kind! date! decimal!
        email! error! file! handle! integer!
        rune! map! module! object! pair! group!
        path! percent! port! text! tag!
        time! tuple! parameter! url! word!
    ][
        if not kind? get inside [] typename [
            panic [typename "is not a kind!"]
        ]
    ]
    ok
)

(any-utf8?:type text!)
(not any-utf8?:type integer!)
(not try any-utf8?:type "abc")
(any-list?:type block!)
