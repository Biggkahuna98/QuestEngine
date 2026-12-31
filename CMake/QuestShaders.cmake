find_program(SLANGC_EXECUTABLE slangc
        HINTS ${CMAKE_SOURCE_DIR}/ThirdParty/Engine/slang/bin $ENV{VULKAN_SDK}/bin
        REQUIRED
)

set(QUEST_SHADER_DIRECTORY ${CMAKE_SOURCE_DIR}/Engine/Resources/Shaders)
set(QUEST_SHADER_CACHE_DIRECTORY ${CMAKE_SOURCE_DIR}/Engine/Resources/ShaderCache)

# quest_add_shaders(Launch Triangle.slang ...)
# Compiles files from Engine/Resources/Shaders to Engine/Resources/ShaderCache/<name>.spv when the target is built
function(quest_add_shaders TARGET)
    set(sources)
    set(outputs)
    foreach(source IN LISTS ARGN)
        cmake_path(ABSOLUTE_PATH source BASE_DIRECTORY ${QUEST_SHADER_DIRECTORY})
        cmake_path(GET source STEM name)
        set(output ${QUEST_SHADER_CACHE_DIRECTORY}/${name}.spv)
        set(depfile ${CMAKE_CURRENT_BINARY_DIR}/${name}.d)

        add_custom_command(
                OUTPUT ${output}
                COMMAND ${CMAKE_COMMAND} -E make_directory ${QUEST_SHADER_CACHE_DIRECTORY}
                COMMAND ${SLANGC_EXECUTABLE} ${source} -target spirv -fvk-use-entrypoint-name -fvk-use-scalar-layout -depfile ${depfile} -o ${output}
                DEPENDS ${source}
                DEPFILE ${depfile} # Also rebuild when an included file changes
                COMMENT "Compiling ${name}.slang"
                VERBATIM
        )
        list(APPEND sources ${source})
        list(APPEND outputs ${output})
    endforeach()

    add_custom_target(${TARGET}Shaders DEPENDS ${outputs} SOURCES ${sources})
    add_dependencies(${TARGET} ${TARGET}Shaders)

    # Tells the C++ code where to load the compiled shaders from
    target_compile_definitions(${TARGET} PRIVATE QUEST_SHADER_CACHE_DIRECTORY="${QUEST_SHADER_CACHE_DIRECTORY}")
endfunction()