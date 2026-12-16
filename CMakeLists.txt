cmake_minimum_required(VERSION 4.3)
project(Proiect)

set(CMAKE_CXX_STANDARD 20)
link_directories(/usr/local/lib)


add_executable(Proiect main.cpp Camera.cpp Shader.cpp Mesh.cpp Model3D.cpp tiny_obj_loader.cpp stb_image.cpp)

target_link_libraries(Proiect glfw "-framework OpenGL")
target_sources(Proiect PRIVATE SkyBox.cpp)