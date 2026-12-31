#include "GameState.h"

int main()
{
	Omega::App app;
	app.AddState<HelloPerception::GameState>("GameState");
	app.Run({ "VGP332 - Hello Perception", 1280, 720 });
	return 0;
}
