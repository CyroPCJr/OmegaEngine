#include "GameState.h"

int main()
{
	Omega::MainApp().AddState<NightDance::GameState>("GameState");
	Omega::MainApp().Run({ "Night Dance", 1280, 720 });
	return 0;
}
