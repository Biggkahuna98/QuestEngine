include(GenerateExportHeader)

# quest_add_module(Core PUBLIC_DEPENDENCIES ... PRIVATE_DEPENDENCIES ...)
function(quest_add_module NAME)
    cmake_parse_arguments(ARG "" "" "PUBLIC_DEPENDENCIES;PRIVATE_DEPENDENCIES" ${ARGN})

    set(target Quest${NAME})
    string(TOUPPER ${NAME} upper)
    file(GLOB_RECURSE sources CONFIGURE_DEPENDS Public/*.h Private/*.h Private/*.cpp)

    if (QUEST_STATIC_MODULES)
        add_library(${target} STATIC ${sources})
    else()
        add_library(${target} SHARED ${sources})
    endif()
    add_library(Quest::${NAME} ALIAS ${target})

    # Create the Export header for the module
    set(generated ${CMAKE_CURRENT_BINARY_DIR}/Generated)
    generate_export_header(${target}
        BASE_NAME QUEST_${upper}
        EXPORT_FILE_NAME ${generated}/Quest/${NAME}/Export.h
    )

    target_include_directories(${target}
        PUBLIC Public ${generated}
        PRIVATE Private
    )

    target_link_libraries(${target}
        PUBLIC ${ARG_PUBLIC_DEPENDENCIES}
        PRIVATE ${ARG_PRIVATE_DEPENDENCIES}
    )

    # Hide symbols by default
    set_target_properties(${target} PROPERTIES
        CXX_VISIBILITY_PRESET hidden
        VISIBILITY_INLINES_HIDDEN ON
    )
endfunction()

# quest_add_application(Sandbox DEPENDENCIES ...)
function(quest_add_application NAME)
    cmake_parse_arguments(ARG "" "" "DEPENDENCIES" ${ARGN})

    file (GLOB_RECURSE sources CONFIGURE_DEPENDS Private/*.h Private/*.cpp)

    if (QUEST_STATIC_MODULES)
        add_library(${NAME} STATIC ${sources})
    else()
        # MODULE means a library that is only loaded at runtime
        add_library(${NAME} MODULE ${sources})
    endif()

    target_include_directories(${NAME} PRIVATE Private)
    target_link_libraries(${NAME} PRIVATE Quest::Engine ${ARG_DEPENDENCIES})

    set_target_properties(${NAME} PROPERTIES
        PREFIX ""
        CXX_VISIBILITY_PRESET hidden
        VISIBILITY_INLINES_HIDDEN ON
    )
endfunction()