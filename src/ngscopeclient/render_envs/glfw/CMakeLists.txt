find_package(glfw3 3.2 REQUIRED)

add_library(glfw_render_env
        GLFWRenderingEnvironment.cpp
)


target_link_libraries(glfw_render_env PRIVATE glfw scopehal)
target_include_directories(glfw_render_env PRIVATE ${IMGUI_INCLUDE_DIR})
target_include_directories(glfw_render_env PRIVATE ../../..)
target_link_libraries(ngscopeclient glfw_render_env)
