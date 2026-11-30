add_executable(Blake_GameEngine
    src/BillboardObject.cpp
    src/Camera.cpp
    src/cpuBVH.cpp
    src/DeferredRenderEngine.cpp
    src/Engine.cpp
    src/GameObject.cpp
    src/main.cpp
    src/Quaternion.cpp
    src/RenderEngine.cpp
    src/RenderEngineForward.cpp
    src/RotatingObject.cpp
    src/SceneGraph.cpp
    src/SceneGraphBVH_cpu.cpp
    src/SDL_Manager.cpp
    src/Shader.cpp
    src/Shape.cpp
    src/Texture.cpp
    src/Utility.cpp
    src/Volume.cpp
)

target_include_directories(Blake_GameEngine
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
        "${STB_IMAGE_INCLUDE_DIR}"
)

target_link_libraries(Blake_GameEngine
    PRIVATE
        SDL3::SDL3
        OpenGL::GL
        GLEW::GLEW
        glm::glm
        spdlog::spdlog
        Threads::Threads
        Python3::Python
)

set_target_properties(Blake_GameEngine PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:Blake_GameEngine>"
)

add_custom_target(copy_game_assets ALL
    COMMAND "${CMAKE_COMMAND}" -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:Blake_GameEngine>/assets"
    COMMAND "${CMAKE_COMMAND}" -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/shaders"
        "$<TARGET_FILE_DIR:Blake_GameEngine>/shaders"
    COMMAND "${CMAKE_COMMAND}" -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/python_scripts"
        "$<TARGET_FILE_DIR:Blake_GameEngine>/python_scripts"
    COMMENT "Copying assets, scripts, and shaders"
    VERBATIM
)

add_dependencies(Blake_GameEngine copy_game_assets)
