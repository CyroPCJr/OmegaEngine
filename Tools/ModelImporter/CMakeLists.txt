add_executable(ModelImporter Main.cpp)
target_link_libraries(ModelImporter PRIVATE Omega::GraphicsData assimp::assimp)
