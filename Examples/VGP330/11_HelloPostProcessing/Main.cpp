#include "GameState.h"

int main()
{
	Omega::MainApp().AddState<GameState>("GameState");	
	Omega::MainApp().Run({ "VGP330 - Hello PostProcessing", 1280, 720 });
	return 0;
}
