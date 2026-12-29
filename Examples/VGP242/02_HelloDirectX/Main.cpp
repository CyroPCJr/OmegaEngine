#include <OmegaEngine/Inc/Omega.h>

#include "TestState.h"

int main()
{
	Omega::MainApp().AddState<BlueState>("BlueState");
	Omega::MainApp().AddState<RedState>("RedState");
	Omega::MainApp().Run({ "Hello Graphics", 1280, 720 });
	return 0;
}
