# libelfin Examples CMake Configuration

# Example executables
set(EXAMPLES
    dump-lines
    dump-sections
    dump-segments
    dump-syms
    dump-tree
    find-pc
)

foreach(example ${EXAMPLES})
    add_executable(${example} ${example}.cc)
    target_link_libraries(${example} PRIVATE dwarf++ elf++)
    # Headers are in elf/ and dwarf/ subdirectories
    target_include_directories(${example} PRIVATE 
        ${CMAKE_CURRENT_SOURCE_DIR}/../elf
        ${CMAKE_CURRENT_SOURCE_DIR}/../dwarf
    )
endforeach()

# Install examples
install(TARGETS ${EXAMPLES}
    RUNTIME DESTINATION bin
    COMPONENT examples
    OPTIONAL
)
