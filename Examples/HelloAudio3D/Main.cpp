#include "GameState.h"

int main()
{
	Omega::MainApp().AddState<GameState>("GameState");
	Omega::MainApp().Run({ "Hello Audio 3D", 1280, 720 });
	return 0;
}
