#include "app.h"
#include "demo.h"

namespace Tmpl8 {

Application* CreateApplication()
{
	return new Demo::DemoProject();
}

} // namespace Tmpl8
