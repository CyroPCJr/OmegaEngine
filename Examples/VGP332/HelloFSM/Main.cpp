#include "GameState.h"

int main()
{
	Omega::MainApp().AddState<FSM::GameState>("GameState");
	Omega::MainApp().Run({ "VGP332 - Hello FSM", 1280, 720 });
	return 0;
}
