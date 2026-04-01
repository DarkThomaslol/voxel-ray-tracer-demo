#include "app.h"
#include "stochastic_renderer.h"

namespace Tmpl8 {

	Application* CreateApplication()
	{
		return new Stochastic::StochasticRenderer();
	}

} // namespace Tmpl8
