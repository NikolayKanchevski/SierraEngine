# Link stb, with its implementation built as part of it
SierraAddVendorLibrary(NAME stb DIRECTORY ../../../../vendor/stb SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/STB.cpp INCLUDE_DIRECTORIES . CONSUMER SierraEngineEditor PRIVATE)

target_sources(SierraEngineEditor PRIVATE
    AutoImageLoader.cpp
    AutoImageLoader.h
    STBImageLoader.cpp
    STBImageLoader.h
)