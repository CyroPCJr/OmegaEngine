#include <OmegaEngine/Inc/Omega.h>

#include "GameState.h"

int main()
{
	Omega::MainApp().AddState<GameState>("GameState");	
	Omega::MainApp().Run({ "Hello Triangle", 1280, 720 });
	return 0;
}
