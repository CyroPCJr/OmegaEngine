#include <OmegaEngine/Inc/Omega.h>

int main()
{
	Omega::MainApp().AddState<Omega::AppState>("DummyState");

	Omega::MainApp().Run({ "Hello Window", 1280, 720 });
	return 0;
}
