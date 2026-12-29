#include "GameState.h"

int main()
{
	Omega::MainApp().AddState<GameState>("GameState");
	Omega::MainApp().Run({ "VGP334 - Hello Animation", 1280, 720 });
	return 0;
}
