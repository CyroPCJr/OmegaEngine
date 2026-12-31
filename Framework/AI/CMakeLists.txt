add_library(OmegaAI STATIC
	Src/AIWorld.cpp
	Src/AStar.cpp
	Src/Agent.cpp
	Src/AlignmentBehaviour.cpp
	Src/ArriveBehaviour.cpp
	Src/BFS.cpp
	Src/CohesionBehaviour.cpp
	Src/DFS.cpp
	Src/Dijkstra.cpp
	Src/Entity.cpp
	Src/EvadeBehaviour.cpp
	Src/FleeBehaviour.cpp
	Src/Graph.cpp
	Src/HideBehaviour.cpp
	Src/Interpose.cpp
	Src/MemoryRecord.cpp
	Src/ObstacleAvoidance.cpp
	Src/PathFollowing.cpp
	Src/PathFollowingBehaviour.cpp
	Src/PerceptionModule.cpp
	Src/PursuitBehaviour.cpp
	Src/SeekBehaviour.cpp
	Src/SeparationBehaviour.cpp
	Src/SteeringModule.cpp
	Src/VisualSensor.cpp
	Src/WallAvoidanceBehaviour.cpp
	Src/WanderBehaviour.cpp
)
add_library(Omega::AI ALIAS OmegaAI)

target_include_directories(OmegaAI PRIVATE Inc)
target_precompile_headers(OmegaAI PRIVATE Src/Precompiled.h)
target_link_libraries(OmegaAI PUBLIC Omega::GraphicsData)
