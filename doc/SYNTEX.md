[title]
    # Comment Line
    #*
        Comment Lines
        "title:" equals "str title:".
        str is default value.
    *#
    @t title,
    @t int obj
[end]

[title.subtitle]
    title: "subtitle0"
    int obj:0,
    @t float x:0.0
[end]

[title.subtitle.subsubtitle]
    title:"title content",
    int len:11,
    bool open:true,
    int obj:0,
    list list_data: [1,2,3],
    float x:1.0
[end]

[object]
    bool isObj:true
[end]

[object.one]
    int id:0,
    float x:0.0,
    title:"one"
[end]