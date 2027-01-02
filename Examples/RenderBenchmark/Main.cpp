#include "GameState.h"

int main()
{
	Omega::AppConfig config{ "RenderBenchmark" };
	Omega::App& app = Omega::MainApp();
	app.AddState<GameState>(config.appName);
	app.Run(config);
	return 0;
}
