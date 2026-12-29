#include "GameState.h"

int main()
{
	Omega::App app;
	app.AddState<Steering::GameState>("GameState");
	app.Run({ "VGP332 - Hello Steering", 1280, 720 });
	return 0;
}
