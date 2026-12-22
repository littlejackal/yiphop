product yiphop
    id "yiphop VERSION_NAME, music tracker"
    image sw
        id "yiphop Software"
        version VERSION_NUMBER
        order 9999
        subsys base default
            id "yiphop Music Tracker"
            replaces yiphop.sw.base 0 oldvers
            prereq (
                eoe.sw.base 0 maxint
                c++_eoe.sw.lib 0 maxint
                x_eoe.sw.eoe 0 maxint
                dmedia_eoe.sw.audio 0 maxint
                dmedia_eoe.sw.lib 0 maxint
            )
            exp yiphop.sw.base
        endsubsys
    endimage
endproduct
