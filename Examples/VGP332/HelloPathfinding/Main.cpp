#include "GameState.h"

int main()
{
	Omega::App app;
	app.AddState<PathFinding::GameState>("GameState");
	app.Run({ "VGP332 - Hello Pathfinding", 1280, 720 });
	return 0;
}
