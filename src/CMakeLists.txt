add_library(EasyMinigames SHARED
    armwrestling.cpp
    blackjack.cpp
    cards.cpp
    fivefingerfillet.cpp
    horseshoes.cpp
    liarsdice.cpp
    main.cpp
    overlay.cpp
    poker.cpp
    scripthook.cpp
)

set_target_properties(EasyMinigames PROPERTIES PREFIX "" SUFFIX ".asi")
target_compile_definitions(EasyMinigames PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)

if(MINGW)
    target_compile_options(EasyMinigames PRIVATE -Wall -Wextra)
    target_link_options(EasyMinigames PRIVATE -static -s)
endif()
