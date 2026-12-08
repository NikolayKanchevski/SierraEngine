SierraAddVendorLibrary(NAME rapidyaml DIRECTORY ../../../vendor/rapidyaml TARGETS ryml INCLUDE_DIRECTORIES src ext/c4core/src CONSUMER SierraEngineEditor PRIVATE)

target_sources(SierraEngineEditor PRIVATE
    YAMLSerializer.cpp
    YAMLSerializer.h
)