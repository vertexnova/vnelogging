#==============================================================================
# 07_engine_compat_logging - Same init pattern as vnerhi / vnegfx samples
#==============================================================================

add_executable(07_EngineCompatLogging main.cpp)

target_link_libraries(07_EngineCompatLogging
    PRIVATE
        vne::logging
)

target_include_directories(07_EngineCompatLogging
    PRIVATE
        ${CMAKE_SOURCE_DIR}/include
        ${CMAKE_SOURCE_DIR}/src
)

target_compile_features(07_EngineCompatLogging PUBLIC cxx_std_20)
