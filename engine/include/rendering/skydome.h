#pragma once
#include "template.h"

namespace Tmpl8
{
	class Skydome
	{
	public:
		Skydome();
		~Skydome();

		void Load(const std::string& path);
		bool IsLoaded() const { return skyPixels != nullptr; }

		float3 Sample(const float3& dir) const;

	private:
		float* skyPixels = nullptr;
		int skyWidth = 0, skyHeight = 0;
	};
}