#include "GameState.h"

int main()
{
	Omega::MainApp().AddState<GameState>("GameState");	
	Omega::MainApp().Run({ "VGP330 - Hello Earth", 1280, 720 });
	return 0;
}
