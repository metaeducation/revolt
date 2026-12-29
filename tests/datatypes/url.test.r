; datatypes/url.r
;
; TAG! has taken over the textual form of URL while URL! is now structured
; like an object.

(tag? <http://www.fm.tul.cz/~ladislav/rebol>)
(not tag? 1)
(tag! = type of <http://www.fm.tul.cz/~ladislav/rebol>)

~bad-make-arg~ !! (make url! "http://example.com")
~scan-invalid~ !! (to url! "")

("<http://>" = mold <http://>)
("<http://a%2520b>" = mold <http://a%2520b>)

; Revolt consideres URL!s to be literal/decoded forms
; https://trello.com/c/F59eH4MQ
; #2011
(
    url1: transcode:one "<http://a.b.c/d?e=f%26>"
    url2: transcode:one "<http://a.b.c/d?e=f&>"
    all [
        not equal? url1 url2
        url1 = <http://a.b.c/d?e=f%26>
        url2 = <http://a.b.c/d?e=f&>
    ]
)

; Revolt expands the delimiters that are legal in URLs unescaped
; https://github.com/metaeducation/ren-c/issues/1046
;
(
    b: transcode:one "[<http://example.com/abc{def}>]"
    all [
        (length of b) = 1
        (as text! first b) = "http://example.com/abc{def}"
    ]
)

[#2380 (
    url: decode-url <http://example.com/get?q=ščř#kovtička>
    all [
        url.scheme = 'http  ; Note: DECODE-URL returns BLOCK! with 'http
        url.user = null
        (lift get meta $url.pass) = '~<no-user>~
        url.host = "example.com"
        url.port-id = null
        url.path = "/get?q=ščř"
        url.tag = "kovtička"
    ]
)(
    url: decode-url <http://švéd:břéťa@example.com:8080/get?q=ščř#kovtička>
    all [
        url.scheme = 'http
        url.user = "švéd"
        url.pass = "břéťa"
        url.host = "example.com"
        url.port-id = 8080
        url.path = "/get?q=ščř"
        url.tag = "kovtička"
    ]
)(
    url: decode-url <http://host?query>
    all [
        url.scheme = 'http
        url.user = null
        (lift get meta $url.pass) = '~<no-user>~
        url.host = "host"
        url.port-id = null
        url.path = "?query"
        url.tag = null
    ]
)]

; There is logic in DECODE-URL which discerns IP addresses from hostnames and
; makes the IP addresses into TUPLE!, so you know not to do domain lookup
; on them.  It follows this rule from RFC-1738:
;
;    "The rightmost domain label will never start with a
;     digit, though, which syntactically distinguishes all
;     domain names from the IP addresses."
[(
    url: decode-url <http://10.20.30.40:8000/this/is/an/ip?address>
    all [
        url.scheme = 'http
        url.user = null
        (lift get meta $url.pass) = '~<no-user>~
        tuple? url.host
        url.host = 10.20.30.40
        url.port-id = 8000
        url.path = "/this/is/an/ip?address"
        url.tag = null
    ]
)(
    url: decode-url <http://10.20.30.40a:8000/this/is/a?hostname>
    all [
        url.scheme = 'http
        url.user = null
        (lift get meta $url.pass) = '~<no-user>~
        text? url.host
        url.host = "10.20.30.40a"
        url.port-id = 8000
        url.path = "/this/is/a?hostname"
        url.tag = null
    ]
)]

; a:b:c is now a CHAIN! and foo::bar is considered a CHAIN! not a URL.
;
; Note the URL! form was used by the JavaScript extension for
; `write log::console "Whatever"` which would now have to be
; `write <log::console> "Whatever"`
;
(chain? foo::bar)

(8 = length of <http://a>)
(8 = size of <http://a>)
(11 = size of <http://😺>)
